import re
import sys
import subprocess
import shutil
from dataclasses import dataclass, field
from typing import List, Dict, Optional, Tuple

# =========================================================================
# 1. LEXER
# =========================================================================

KEYWORDS = {
    "struct", "extern", "shader", "in", "out", "inout", "stack", "link",
    "if", "else", "while", "for", "return", "break", "continue",
    "true", "false"
}

TOKEN_SPEC = [
    ("COMMENT",  r"//[^\n]*|/\*[\s\S]*?\*/"),
    ("PREPROC",  r"#[^\n]*"),
    ("WS",       r"\s+"),
    ("FLOAT",    r"\d+\.\d+([eE][+-]?\d+)?"),
    ("INT",      r"0x[0-9a-fA-F]+|\d+"),
    ("STRING",   r'"([^"\\]|\\.)*"'),
    ("OP",       r"<<=|>>=|==|!=|<=|>=|&&|\|\||\+\+|--|\+=|-=|\*=|/=|<<|>>|\.\.\.|[+\-*/%<>=!&|^~?:.,;()\[\]{}]"),
    ("ID",       r"[A-Za-z_][A-Za-z0-9_]*"),
]

MASTER_RE = re.compile("|".join(f"(?P<{name}>{pat})" for name, pat in TOKEN_SPEC))

@dataclass
class Token:
    kind: str
    val: str
    line: int

def tokenize(code: str) -> List[Token]:
    tokens = []
    line = 1
    for m in MASTER_RE.finditer(code):
        kind = m.lastgroup
        val = m.group()
        if kind == "WS" or kind == "COMMENT":
            line += val.count("\n")
            continue
        if kind == "ID" and val in KEYWORDS:
            kind = "KW"
        tokens.append(Token(kind, val, line))
    tokens.append(Token("EOF", "", line))
    return tokens

# =========================================================================
# 2. AST NODES
# =========================================================================

@dataclass
class TypeRef:
    base: str
    is_array: bool = False
    array_size: Optional[object] = None
    storage: str = "val"  # "val", "stack", "link"

@dataclass
class Param:
    qual: str  # "in", "out", "inout", "link"
    ptype: TypeRef
    name: str

@dataclass
class FieldDecl:
    ftype: TypeRef
    name: str

@dataclass
class StructDecl:
    name: str
    fields: List[FieldDecl]

@dataclass
class ShaderDecl:
    name: str
    vertex_src: str
    fragment_src: str
    uniforms: Dict[str, str] = field(default_factory=dict)  # uniform_name -> glsl_type

@dataclass
class ExternDecl:
    ret_type: TypeRef
    name: str
    params: List[Param]
    variadic: bool = False

@dataclass
class FuncDecl:
    ret_type: TypeRef
    name: str
    params: List[Param]
    body: List[object]

@dataclass
class VarDecl:
    vtype: TypeRef
    name: str
    init: Optional[object] = None

@dataclass
class ReturnStmt:
    expr: Optional[object]

@dataclass
class IfStmt:
    cond: object
    then_body: List[object]
    else_body: Optional[List[object]] = None

@dataclass
class WhileStmt:
    cond: object
    body: List[object]

@dataclass
class ForStmt:
    init: Optional[object]
    cond: Optional[object]
    step: Optional[object]
    body: List[object]

@dataclass
class BreakStmt:
    pass

@dataclass
class ExprStmt:
    expr: object

@dataclass
class Literal:
    kind: str  # "int", "float", "string", "bool"
    val: str
    inferred_type: str = ""

@dataclass
class Ident:
    name: str
    inferred_type: str = ""

@dataclass
class BinaryOp:
    op: str
    left: object
    right: object
    inferred_type: str = ""

@dataclass
class UnaryOp:
    op: str
    expr: object
    postfix: bool = False
    inferred_type: str = ""

@dataclass
class CallExpr:
    callee: str
    args: List[object]
    inferred_type: str = ""

@dataclass
class MemberExpr:
    obj: object
    member: str
    inferred_type: str = ""

@dataclass
class IndexExpr:
    obj: object
    index: object
    inferred_type: str = ""

# =========================================================================
# 3. PARSER
# =========================================================================

class Parser:
    def __init__(self, tokens: List[Token]):
        self.tokens = tokens
        self.pos = 0

    def cur(self) -> Token:
        return self.tokens[self.pos]

    def peek(self, offset=1) -> Token:
        idx = min(self.pos + offset, len(self.tokens) - 1)
        return self.tokens[idx]

    def eat(self, kind: str = None, val: str = None) -> Token:
        t = self.cur()
        if kind and t.kind != kind:
            raise SyntaxError(f"Line {t.line}: Expected {kind}, got {t.kind} ('{t.val}')")
        if val and t.val != val:
            raise SyntaxError(f"Line {t.line}: Expected '{val}', got '{t.val}'")
        self.pos += 1
        return t

    def match(self, kind: str, val: str = None) -> bool:
        t = self.cur()
        if t.kind == kind and (val is None or t.val == val):
            self.pos += 1
            return True
        return False

    def parse_program(self) -> List[object]:
        items = []
        while self.cur().kind != "EOF":
            if self.cur().val == "struct":
                items.append(self.parse_struct())
            elif self.cur().val == "extern":
                items.append(self.parse_extern())
            elif self.cur().val == "shader":
                items.append(self.parse_shader())
            else:
                items.append(self.parse_func())
        return items

    # Add these two methods inside class Parser:
    def parse_shader(self) -> ShaderDecl:
        self.eat("KW", "shader")
        name = self.eat("ID").val
        self.eat("OP", "{")
        vert_src = ""
        frag_src = ""

        while not self.match("OP", "}"):
            stage = self.eat("ID").val
            if stage == "vertex":
                vert_src = self.capture_raw_glsl_block()
            elif stage == "fragment":
                frag_src = self.capture_raw_glsl_block()
            else:
                raise SyntaxError(f"Line {self.cur().line}: Unknown shader stage '{stage}'")

        self.match("OP", ";")

        # Reflect all 'uniform <type> <name>;' declarations for compile-time safety
        uniforms = {}
        combined = vert_src + "\n" + frag_src
        for m in re.finditer(r"\buniform\s+([A-Za-z0-9_]+)\s+([A-Za-z0-9_]+)\s*;", combined):
            u_type, u_name = m.group(1), m.group(2)
            uniforms[u_name] = u_type

        return ShaderDecl(name, vert_src, frag_src, uniforms)

    def capture_raw_glsl_block(self) -> str:
        self.eat("OP", "{")
        # Reconstruct raw GLSL source from tokens until matching '}'
        depth = 1
        lines: List[str] = []
        cur_line = self.cur().line
        line_tokens: List[str] = []

        while depth > 0 and self.cur().kind != "EOF":
            tok = self.eat()
            if tok.val == "{":
                depth += 1
            elif tok.val == "}":
                depth -= 1
                if depth == 0:
                    break

            if tok.line != cur_line:
                lines.append(" ".join(line_tokens))
                line_tokens = []
                cur_line = tok.line
            line_tokens.append(tok.val)

        if line_tokens:
            lines.append(" ".join(line_tokens))

        # Preserve preprocessor directives (#version) cleanly on their own lines
        raw = "\n".join(lines)
        return raw.strip()

    def parse_type(self) -> TypeRef:
        storage = "val"
        if self.cur().val in ("stack", "link"):
            storage = self.eat().val
        base = self.eat("ID").val
        is_array = False
        array_size = None
        if self.match("OP", "["):
            is_array = True
            if not self.match("OP", "]"):
                array_size = self.parse_expr()
                self.eat("OP", "]")
        return TypeRef(base, is_array, array_size, storage)

    def parse_struct(self) -> StructDecl:
        self.eat("KW", "struct")
        name = self.eat("ID").val
        self.eat("OP", "{")
        fields = []
        while not self.match("OP", "}"):
            ftype = self.parse_type()
            fname = self.eat("ID").val
            self.eat("OP", ";")
            fields.append(FieldDecl(ftype, fname))
        self.match("OP", ";")
        return StructDecl(name, fields)

    def parse_params(self) -> Tuple[List[Param], bool]:
        params = []
        variadic = False
        if not self.match("OP", ")"):
            while True:
                if self.match("OP", "..."):
                    variadic = True
                    self.eat("OP", ")")
                    break
                qual = "in"
                if self.cur().val in ("in", "out", "inout"):
                    qual = self.eat().val
                ptype = self.parse_type()
                if ptype.storage == "link":
                    qual = "link"
                pname = self.eat("ID").val
                params.append(Param(qual, ptype, pname))
                if not self.match("OP", ","):
                    self.eat("OP", ")")
                    break
        return params, variadic

    def parse_extern(self) -> ExternDecl:
        self.eat("KW", "extern")
        ret = self.parse_type()
        name = self.eat("ID").val
        self.eat("OP", "(")
        params, variadic = self.parse_params()
        self.eat("OP", ";")
        return ExternDecl(ret, name, params, variadic)

    def parse_func(self) -> FuncDecl:
        ret = self.parse_type()
        name = self.eat("ID").val
        self.eat("OP", "(")
        params, _ = self.parse_params()
        body = self.parse_block()
        return FuncDecl(ret, name, params, body)

    def parse_block(self) -> List[object]:
        self.eat("OP", "{")
        stmts = []
        while not self.match("OP", "}"):
            stmts.append(self.parse_stmt())
        return stmts

    def is_var_decl(self) -> bool:
        t0 = self.cur()
        if t0.val in ("stack", "link"):
            return True
        if t0.kind == "ID":
            t1 = self.peek(1)
            if t1.kind == "ID":
                return True
            if t1.val == "[":
                # Look past [...] to see if an identifier follows
                i = 2
                depth = 1
                while self.peek(i).kind != "EOF" and depth > 0:
                    if self.peek(i).val == "[": depth += 1
                    elif self.peek(i).val == "]": depth -= 1
                    i += 1
                return self.peek(i).kind == "ID"
        return False

    def parse_stmt(self) -> object:
        t = self.cur()
        if t.val == "return":
            self.eat()
            expr = None if self.cur().val == ";" else self.parse_expr()
            self.eat("OP", ";")
            return ReturnStmt(expr)
        if t.val == "break":
            self.eat()
            self.eat("OP", ";")
            return BreakStmt()
        if t.val == "if":
            self.eat()
            self.eat("OP", "(")
            cond = self.parse_expr()
            self.eat("OP", ")")
            then_b = self.parse_block() if self.cur().val == "{" else [self.parse_stmt()]
            else_b = None
            if self.match("KW", "else"):
                else_b = self.parse_block() if self.cur().val == "{" else [self.parse_stmt()]
            return IfStmt(cond, then_b, else_b)
        if t.val == "while":
            self.eat()
            self.eat("OP", "(")
            cond = self.parse_expr()
            self.eat("OP", ")")
            return WhileStmt(cond, self.parse_block())
        if t.val == "for":
            self.eat()
            self.eat("OP", "(")
            init = self.parse_var_decl(consume_semi=True) if self.is_var_decl() else ExprStmt(self.parse_expr())
            if isinstance(init, ExprStmt):
                self.eat("OP", ";")
            cond = self.parse_expr()
            self.eat("OP", ";")
            step = self.parse_expr()
            self.eat("OP", ")")
            return ForStmt(init, cond, step, self.parse_block())
        if self.is_var_decl():
            return self.parse_var_decl(consume_semi=True)
        expr = self.parse_expr()
        self.eat("OP", ";")
        return ExprStmt(expr)

    def parse_var_decl(self, consume_semi=True) -> VarDecl:
        vtype = self.parse_type()
        name = self.eat("ID").val
        init = None
        if self.match("OP", "="):
            init = self.parse_expr()
        if consume_semi:
            self.eat("OP", ";")
        return VarDecl(vtype, name, init)

    # Expression Precedence Climbing
    def parse_expr(self):
        return self.parse_assign()

    def parse_assign(self):
        left = self.parse_logic_or()
        if self.cur().val in ("=", "+=", "-=", "*=", "/="):
            op = self.eat().val
            right = self.parse_assign()
            return BinaryOp(op, left, right)
        return left

    def parse_logic_or(self):
        left = self.parse_logic_and()
        while self.cur().val == "||":
            op = self.eat().val
            left = BinaryOp(op, left, self.parse_logic_and())
        return left

    def parse_logic_and(self):
        left = self.parse_bit_or()
        while self.cur().val == "&&":
            op = self.eat().val
            left = BinaryOp(op, left, self.parse_bit_or())
        return left

    def parse_bit_or(self):
        left = self.parse_eq()
        while self.cur().val == "|":
            op = self.eat().val
            left = BinaryOp(op, left, self.parse_eq())
        return left

    def parse_eq(self):
        left = self.parse_rel()
        while self.cur().val in ("==", "!="):
            op = self.eat().val
            left = BinaryOp(op, left, self.parse_rel())
        return left

    def parse_rel(self):
        left = self.parse_shift()
        while self.cur().val in ("<", ">", "<=", ">="):
            op = self.eat().val
            left = BinaryOp(op, left, self.parse_shift())
        return left

    def parse_shift(self):
        left = self.parse_add()
        while self.cur().val in ("<<", ">>"):
            op = self.eat().val
            left = BinaryOp(op, left, self.parse_add())
        return left

    def parse_add(self):
        left = self.parse_mul()
        while self.cur().val in ("+", "-"):
            op = self.eat().val
            left = BinaryOp(op, left, self.parse_mul())
        return left

    def parse_mul(self):
        left = self.parse_unary()
        while self.cur().val in ("*", "/", "%"):
            op = self.eat().val
            left = BinaryOp(op, left, self.parse_unary())
        return left

    def parse_unary(self):
        if self.cur().val in ("-", "!", "~", "++", "--"):
            op = self.eat().val
            return UnaryOp(op, self.parse_unary(), postfix=False)
        return self.parse_postfix()

    def parse_postfix(self):
        expr = self.parse_primary()
        while True:
            if self.match("OP", "("):
                args = []
                if not self.match("OP", ")"):
                    while True:
                        args.append(self.parse_expr())
                        if not self.match("OP", ","):
                            self.eat("OP", ")")
                            break
                if isinstance(expr, Ident):
                    expr = CallExpr(expr.name, args)
                elif isinstance(expr, MemberExpr) and isinstance(expr.obj, Ident):
                    expr = CallExpr(f"{expr.obj.name}.{expr.member}", args)
                else:
                    raise SyntaxError("Only direct function or method calls supported")
            elif self.match("OP", "."):
                member = self.eat("ID").val
                expr = MemberExpr(expr, member)
            elif self.match("OP", "["):
                idx = self.parse_expr()
                self.eat("OP", "]")
                expr = IndexExpr(expr, idx)
            elif self.cur().val in ("++", "--"):
                op = self.eat().val
                expr = UnaryOp(op, expr, postfix=True)
            else:
                break
        return expr

    def parse_primary(self):
        t = self.cur()
        if t.kind == "INT":
            self.eat()
            return Literal("int", t.val, "int")
        if t.kind == "FLOAT":
            self.eat()
            return Literal("float", t.val, "float")
        if t.kind == "STRING":
            self.eat()
            return Literal("string", t.val, "string")
        if t.val in ("true", "false"):
            self.eat()
            return Literal("bool", t.val, "bool")
        if t.kind == "ID":
            self.eat()
            return Ident(t.val)
        if self.match("OP", "("):
            e = self.parse_expr()
            self.eat("OP", ")")
            return e
        raise SyntaxError(f"Line {t.line}: Unexpected token '{t.val}'")


# =========================================================================
# 4. TYPE CHECKER & C99 CODE GENERATOR
# =========================================================================

TYPE_MAP = {
    "void": "void",
    "bool": "bool",
    "int": "int32_t",
    "uint": "uint32_t",
    "uint64": "uint64_t",
    "float": "float",
    "string": "const char*",
    "vec2": "vec2",
    "vec3": "vec3",
    "vec4": "vec4",
    "ivec2": "ivec2",
    "ivec3": "ivec3",
    "uvec3": "uvec3",
    "mat4": "mat4",
    "Shader": "gl_shader"
}

SWIZZLE_MAP = {
    "r": "x", "g": "y", "b": "z", "a": "w",
    "x": "x", "y": "y", "z": "z", "w": "w",
}


class C99CodeGen:
    def __init__(self):
        self.structs: Dict[str, Dict[str, str]] = {}
        self.funcs: Dict[str, Tuple[str, List[Param]]] = {}
        self.scopes: List[Dict[str, Tuple[str, str]]] = []
        self.ref_params: set = set()
        self.indent = 0
        self.out: List[str] = []
        self.shaders: Dict[str, ShaderDecl] = {}

    def emit(self, line: str = ""):
        self.out.append(("    " * self.indent) + line)

    def push_scope(self):
        self.scopes.append({})

    def pop_scope(self):
        self.scopes.pop()

    def declare_var(self, name: str, vtype: str, storage: str):
        self.scopes[-1][name] = (vtype, storage)

    def lookup_var(self, name: str) -> Tuple[str, str]:
        for s in reversed(self.scopes):
            if name in s:
                return s[name]
        raise NameError(f"Undefined variable '{name}'")

    def c_type(self, tr: TypeRef) -> str:
        if tr.is_array and tr.storage == "link":
            return f"gl_slice_{tr.base}"
        return TYPE_MAP.get(tr.base, tr.base)

    def generate(self, program: List[object]) -> str:
        self.emit("/* Generated by G-Lang Compiler (glangc) */")
        self.emit('#include "glang_runtime.h"')
        self.emit('#include "glang_win32.h"')
        #self.emit('#include "glang_opengl.h"')
        self.emit('#include "glang_sdl.h"')
        self.emit("")

        # Pass 1: Register structs and function signatures
        for node in program:
            if isinstance(node, StructDecl):
                self.structs[node.name] = {f.name: f.ftype.base for f in node.fields}
            elif isinstance(node, (ExternDecl, FuncDecl)):
                self.funcs[node.name] = (node.ret_type.base, node.params)
            elif isinstance(node, ShaderDecl):            
                self.shaders[node.name] = node

        # Pass 2: Emit declarations
        for node in program:
            if isinstance(node, StructDecl):
                self.emit_struct(node)
            elif isinstance(node, ExternDecl):
                self.emit(f"// extern {node.name} resolved via runtime/OS headers")
            elif isinstance(node, FuncDecl):
                self.emit_func(node)
            elif isinstance(node, ShaderDecl):
                self.emit_shader(node)

        # Emit C entry point wrapping G-Lang's main
        self.emit("int main(int argc, char** argv) {")
        self.indent += 1
        self.emit("gl_stack_init(1024ULL * 1024ULL * 1024ULL); // 1 GB Virtual Data Stack")
        self.emit("gl_slice_string args = { (const char**)argv, (size_t)argc };")
        self.emit("int32_t code = gl_user_main(args);")
        self.emit("gl_stack_shutdown();")
        self.emit("return (int)code;")
        self.indent -= 1
        self.emit("}")

        return "\n".join(self.out)

    def emit_shader(self, node: ShaderDecl):
        def to_c_multiline(src: str) -> str:
            escaped_lines = []
            for line in src.splitlines():
                esc = line.replace("\\", "\\\\").replace('"', '\\"')
                escaped_lines.append(f'    "{esc}\\n"')
            return "\n".join(escaped_lines) if escaped_lines else '    ""'

        self.emit(f"static const char {node.name}_vert_src[] =")
        self.emit(f"{to_c_multiline(node.vertex_src)};")
        self.emit("")
        self.emit(f"static const char {node.name}_frag_src[] =")
        self.emit(f"{to_c_multiline(node.fragment_src)};")
        self.emit("")
        self.emit(f"static const gl_shader_source {node.name} = {{")
        self.emit(f"    {node.name}_vert_src, {node.name}_frag_src")
        self.emit("};")
        self.emit("")

    def emit_struct(self, node: StructDecl):
        self.emit("typedef struct {")
        self.indent += 1
        for f in node.fields:
            self.emit(f"{self.c_type(f.ftype)} {f.name};")
        self.indent -= 1
        self.emit(f"}} {node.name};")
        self.emit("")

    def format_param(self, p: Param) -> str:
        ct = self.c_type(p.ptype)
        if p.ptype.is_array and p.ptype.storage == "link":
            return f"gl_slice_{p.ptype.base} {p.name}"
        if p.qual == "in":
            # Pass small structs/scalars by value; pass large structs (>16B) by const pointer
            if p.ptype.base in ("mat4",):
                self.ref_params.add(p.name)
                return f"const {ct}* restrict {p.name}"
            return f"{ct} {p.name}"
        if p.qual in ("out", "inout"):
            self.ref_params.add(p.name)
            return f"{ct}* restrict {p.name}"
        return f"{ct} {p.name}"

    def emit_func(self, node: FuncDecl):
        # Rule 1 Check: Ensure no function returns a 'link' pointing to local stack memory
        if node.ret_type.storage == "link":
            has_input_link = any(p.ptype.storage == "link" for p in node.params)
            if not has_input_link:
                raise MemoryError(
                    f"G-Lang Safety Error in '{node.name}': "
                    f"Cannot return a 'link' without an input 'link' parameter."
                )

        self.ref_params.clear()
        self.push_scope()

        fname = "gl_user_main" if node.name == "main" else node.name
        ret_c = self.c_type(node.ret_type)

        if node.name == "main":
            param_str = "gl_slice_string args"
            self.declare_var("args", "string[]", "link")
        else:
            param_str = ", ".join(self.format_param(p) for p in node.params) or "void"
            for p in node.params:
                tname = f"{p.ptype.base}[]" if p.ptype.is_array else p.ptype.base
                self.declare_var(p.name, tname, p.ptype.storage)

        self.emit(f"{ret_c} {fname}({param_str}) {{")
        self.indent += 1

        has_stack_alloc = self.block_has_stack(node.body)
        if has_stack_alloc:
            self.emit("size_t _gl_sp = gl_stack_save();")

        for stmt in node.body:
            self.emit_stmt(stmt, restore_sp=has_stack_alloc)

        if has_stack_alloc and node.ret_type.base == "void":
            self.emit("gl_stack_restore(_gl_sp);")

        self.indent -= 1
        self.emit("}")
        self.emit("")
        self.pop_scope()

    def block_has_stack(self, stmts: List[object]) -> bool:
        return any(isinstance(s, VarDecl) and s.vtype.storage == "stack" for s in stmts)

    def emit_stmt(self, stmt: object, restore_sp: bool = False):
        if isinstance(stmt, VarDecl):
            if stmt.vtype.storage == "stack" and stmt.vtype.is_array:
                ct = self.c_type(stmt.vtype)
                sz_code = self.emit_expr(stmt.vtype.array_size)
                self.declare_var(stmt.name, f"{stmt.vtype.base}[]", "stack")
                self.emit(f"size_t _{stmt.name}_len = (size_t)({sz_code});")
                self.emit(f"{ct}* {stmt.name} = ({ct}*)gl_stack_alloc(_{stmt.name}_len * sizeof({ct}));")
            else:
                ct = self.c_type(stmt.vtype)
                self.declare_var(stmt.name, stmt.vtype.base, stmt.vtype.storage)
                if stmt.init is not None:
                    init_code = self.emit_expr(stmt.init)
                    self.emit(f"{ct} {stmt.name} = {init_code};")
                else:
                    self.emit(f"{ct} {stmt.name} = {{0}};")
        elif isinstance(stmt, ReturnStmt):
            if stmt.expr is not None:
                val_code = self.emit_expr(stmt.expr)
                if restore_sp:
                    self.emit("gl_stack_restore(_gl_sp);")
                self.emit(f"return {val_code};")
            else:
                if restore_sp:
                    self.emit("gl_stack_restore(_gl_sp);")
                self.emit("return;")
        elif isinstance(stmt, BreakStmt):
            self.emit("break;")
        elif isinstance(stmt, ExprStmt):
            self.emit(f"{self.emit_expr(stmt.expr)};")
        elif isinstance(stmt, IfStmt):
            cond = self.emit_expr(stmt.cond)
            self.emit(f"if ({cond}) {{")
            self.indent += 1
            for s in stmt.then_body:
                self.emit_stmt(s, restore_sp)
            self.indent -= 1
            if stmt.else_body:
                self.emit("} else {")
                self.indent += 1
                for s in stmt.else_body:
                    self.emit_stmt(s, restore_sp)
                self.indent -= 1
            self.emit("}")
        elif isinstance(stmt, WhileStmt):
            cond = self.emit_expr(stmt.cond)
            self.emit(f"while ({cond}) {{")
            self.indent += 1
            for s in stmt.body:
                self.emit_stmt(s, restore_sp)
            self.indent -= 1
            self.emit("}")
        elif isinstance(stmt, ForStmt):
            self.push_scope()
            init_str = ""
            if isinstance(stmt.init, VarDecl):
                ct = self.c_type(stmt.init.vtype)
                self.declare_var(stmt.init.name, stmt.init.vtype.base, "val")
                init_str = f"{ct} {stmt.init.name} = {self.emit_expr(stmt.init.init)}"
            elif isinstance(stmt.init, ExprStmt):
                init_str = self.emit_expr(stmt.init.expr)
            cond_str = self.emit_expr(stmt.cond)
            step_str = self.emit_expr(stmt.step)
            self.emit(f"for ({init_str}; {cond_str}; {step_str}) {{")
            self.indent += 1
            for s in stmt.body:
                self.emit_stmt(s, restore_sp)
            self.indent -= 1
            self.emit("}")
            self.pop_scope()

    def emit_expr(self, expr: object) -> str:
        if isinstance(expr, Literal):
            if expr.kind == "float":
                expr.inferred_type = "float"
                return f"{expr.val}f"
            expr.inferred_type = expr.kind
            return expr.val

        if isinstance(expr, Ident):
            vtype, storage = self.lookup_var(expr.name)
            expr.inferred_type = vtype
            if expr.name in self.ref_params:
                return f"(*{expr.name})"
            return expr.name

        if isinstance(expr, UnaryOp):
            inner = self.emit_expr(expr.expr)
            expr.inferred_type = expr.expr.inferred_type
            if expr.op == "-" and expr.inferred_type == "vec3":
                return f"vec3_mul_f({inner}, -1.0f)"
            return f"{inner}{expr.op}" if expr.postfix else f"({expr.op}{inner})"

        if isinstance(expr, MemberExpr):
            obj_code = self.emit_expr(expr.obj)
            ot = expr.obj.inferred_type
            if ot in ("vec2", "vec3", "vec4", "uvec3", "ivec2", "ivec3"):
                mapped = "".join(SWIZZLE_MAP.get(ch, ch) for ch in expr.member)
                if len(mapped) == 1:
                    expr.inferred_type = (
                        "uint" if ot.startswith("u")
                        else ("int" if ot.startswith("i") else "float")
                    )
                    return f"{obj_code}.{mapped}"
                if len(mapped) == 2:
                    expr.inferred_type = "vec2"
                    return f"vec2_make({obj_code}.{mapped[0]}, {obj_code}.{mapped[1]})"
            if ot in self.structs:
                expr.inferred_type = self.structs[ot][expr.member]
            return f"{obj_code}.{expr.member}"

        if isinstance(expr, IndexExpr):
            obj_code = self.emit_expr(expr.obj)
            idx_code = self.emit_expr(expr.index)
            ot = expr.obj.inferred_type
            expr.inferred_type = ot[:-2] if ot.endswith("[]") else ot
            return f"{obj_code}[{idx_code}]"

        if isinstance(expr, BinaryOp):
            l_code = self.emit_expr(expr.left)
            r_code = self.emit_expr(expr.right)
            lt, rt = expr.left.inferred_type, expr.right.inferred_type

            if lt == "vec3" and rt == "vec3":
                expr.inferred_type = "vec3"
                ops = {"+": "vec3_add", "-": "vec3_sub", "*": "vec3_mul"}
                if expr.op in ops:
                    return f"{ops[expr.op]}({l_code}, {r_code})"
            if lt == "vec3" and rt == "float" and expr.op == "*":
                expr.inferred_type = "vec3"
                return f"vec3_mul_f({l_code}, {r_code})"
            if lt == "vec2" and rt == "float":
                expr.inferred_type = "vec2"
                if expr.op == "*":
                    return f"vec2_mul_f({l_code}, {r_code})"
                if expr.op == "-":
                    return f"vec2_sub_f({l_code}, {r_code})"
            if lt == "vec2" and rt == "vec2" and expr.op == "-":
                expr.inferred_type = "vec2"
                return f"vec2_sub({l_code}, {r_code})"

            if expr.op in ("==", "!=", "<", ">", "<=", ">=", "&&", "||"):
                expr.inferred_type = "bool"
            else:
                expr.inferred_type = lt
            return f"({l_code} {expr.op} {r_code})"

        if isinstance(expr, CallExpr):
            fn = expr.callee
            # Handle gl_shader_compile(ShaderName) before evaluating args as local variables
            if fn == "gl_shader_compile":
                expr.inferred_type = "Shader"
                return f"gl_shader_compile({expr.args[0].name})"

            arg_codes = [self.emit_expr(a) for a in expr.args]
            arg_types = [a.inferred_type for a in expr.args]
            
            if "." in fn:
                obj_name, method = fn.split(".", 1)
                obj_type, _ = self.lookup_var(obj_name)
                if obj_type == "Shader":
                    if method == "use":
                        expr.inferred_type = "void"
                        return f"gl_shader_use({obj_name})"
                    if method == "set":
                        expr.inferred_type = "void"
                        u_name_lit = expr.args[0].val.strip('"')
                        val_code = arg_codes[1]
                        val_type = arg_types[1]

                        # Validate uniform exists in at least one declared shader
                        known_type = None
                        for sh in self.shaders.values():
                            if u_name_lit in sh.uniforms:
                                known_type = sh.uniforms[u_name_lit]
                                break
                        if known_type and known_type != val_type:
                            raise TypeError(
                                f"Shader uniform '{u_name_lit}' expects '{known_type}', got '{val_type}'"
                            )

                        setter = f"gl_shader_set_{val_type}"
                        if val_type == "mat4":
                            return f"{setter}({obj_name}, {arg_codes[0]}, &({val_code}))"
                        return f"{setter}({obj_name}, {arg_codes[0]}, {val_code})"

            if fn in ("float", "int", "uint"):
                expr.inferred_type = fn
                return f"({TYPE_MAP[fn]})({arg_codes[0]})"

            if fn == "vec2":
                expr.inferred_type = "vec2"
                if len(arg_codes) == 1:
                    return f"vec2_splat({arg_codes[0]})"
                return f"vec2_make({', '.join(arg_codes)})"
            if fn == "vec3":
                expr.inferred_type = "vec3"
                if len(arg_codes) == 1:
                    return f"vec3_splat({arg_codes[0]})"
                if len(arg_codes) == 2 and arg_types[0] == "vec2":
                    return f"vec3_from_v2({arg_codes[0]}, {arg_codes[1]})"
                return f"vec3_make({', '.join(arg_codes)})"
            if fn == "uvec3":
                expr.inferred_type = "uvec3"
                return f"uvec3_from_v3({arg_codes[0]})"

            if fn == "dot":
                expr.inferred_type = "float"
                return f"gl_dot_v3({arg_codes[0]}, {arg_codes[1]})"
            if fn == "normalize":
                expr.inferred_type = "vec3"
                return f"gl_normalize_v3({arg_codes[0]})"
            if fn == "clamp":
                expr.inferred_type = arg_types[0]
                helper = "gl_clamp_v3" if arg_types[0] == "vec3" else "gl_clamp_f"
                return f"{helper}({', '.join(arg_codes)})"

            if fn in self.structs:
                expr.inferred_type = fn
                return f"({fn}){{{', '.join(arg_codes)}}}"

            if fn in self.funcs:
                ret_t, params = self.funcs[fn]
                expr.inferred_type = ret_t
                lowered_args = []
                for idx, ac in enumerate(arg_codes):
                    if idx < len(params):
                        p = params[idx]
                        if p.ptype.storage == "link" and p.ptype.is_array:
                            raw_name = expr.args[idx].name
                            lowered_args.append(
                                f"(gl_slice_{p.ptype.base}){{ {raw_name}, _{raw_name}_len }}"
                            )
                        elif p.qual in ("out", "inout") or p.ptype.base == "mat4":
                            lowered_args.append(f"&({ac})")
                        else:
                            lowered_args.append(ac)
                    else:
                        lowered_args.append(ac)
                return f"{fn}({', '.join(lowered_args)})"

        raise ValueError(f"Unsupported expression: {expr}")


# =========================================================================
# 5. CLI DRIVER & NATIVE WINDOWS COMPILER INVOCATION
# =========================================================================

def main():
    if len(sys.argv) < 2:
        print("Usage: python glangc.py <source.gl>")
        sys.exit(1)

    src_path = sys.argv[1]
    c_path = src_path.rsplit(".", 1)[0] + ".c"
    exe_path = src_path.rsplit(".", 1)[0] + ".exe"

    with open(src_path, "r", encoding="utf-8") as f:
        source = f.read()

    tokens = tokenize(source)
    ast = Parser(tokens).parse_program()
    c_code = C99CodeGen().generate(ast)

    with open(c_path, "w", encoding="utf-8") as f:
        f.write(c_code)

    print(f"[glangc] Generated C99 source: {c_path}")

    if shutil.which("gcc"):
        cmd = [
            "gcc", "-O3", "-std=c99", c_path, "-o", exe_path,
            "-Isdl3/include", "-Lsdl3/lib",
            "-lSDL3", "-lopengl32", "-lgdi32", "-luser32", "-lm"
        ]
    elif shutil.which("clang"):
        cmd = ["clang", "-O3", "-std=c99", c_path, "-o", exe_path, "-lopengl32", "-lgdi32", "-luser32"]
    elif shutil.which("cl"):
        cmd = ["cl", "/O2", "/std:c11", c_path, f"/Fe:{exe_path}"]
    else:
        print("[glangc] No C compiler found in PATH. Generated C file is ready to compile manually.")
        return

    print(f"[glangc] Compiling native binary: {' '.join(cmd)}")
    subprocess.run(cmd, check=True)
    print(f"[glangc] Success! Run .\\{exe_path}")


if __name__ == "__main__":
    main()