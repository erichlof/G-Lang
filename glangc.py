import os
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
	("INT",      r"(?:0x[0-9a-fA-F]+|\d+)[uU]?"),
	("STRING",   r'"([^"\\]|\\.)*"'),
	("OP",       r"<<=|>>=|==|!=|<=|>=|&&|\|\||\+\+|--|\+=|-=|\*=|/=|<<|>>|\.\.\.|\.\.|[+\-*/%<>=!&|^~?:.,;()\[\]{}]"),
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
class ContinueStmt:
	pass

@dataclass
class BlockStmt:
	stmts: List[object]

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
class TernaryOp:
	cond: object
	then_expr: object
	else_expr: object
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

@dataclass
class SliceExpr:
	obj: object
	start: Optional[object]
	end: Optional[object]
	inferred_type: str = ""

# =========================================================================
# 3. PARSER
# =========================================================================

class Parser:
	def __init__(self, tokens: List[Token], current_file: str = "", included_files: Optional[set] = None):
		self.tokens = tokens
		self.pos = 0
		self.current_file = os.path.abspath(current_file) if current_file else ""
		self.included_files = included_files if included_files is not None else set()
		if self.current_file:
			self.included_files.add(self.current_file)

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
			if self.cur().kind == "PREPROC":
				items.extend(self.parse_include())
			elif self.cur().val == "struct":
				items.append(self.parse_struct())
			elif self.cur().val == "extern":
				items.append(self.parse_extern())
			elif self.cur().val == "shader":
				items.append(self.parse_shader())
			else:
				items.append(self.parse_func())
		return items

	def parse_include(self) -> List[object]:
		tok = self.eat("PREPROC")
		m = re.match(r'^#\s*include\s+"([^"]+)"\s*$', tok.val.strip())
		if not m:
			raise SyntaxError(f"Line {tok.line}: Unsupported preprocessor directive '{tok.val}'")

		rel_inc = m.group(1)
		candidates = []
		if self.current_file:
			candidates.append(os.path.join(os.path.dirname(self.current_file), rel_inc))
		repo_dir = os.path.dirname(os.path.abspath(__file__))
		candidates.append(os.path.join(repo_dir, rel_inc))
		candidates.append(rel_inc)

		resolved = None
		for cand in candidates:
			if os.path.isfile(cand):
				resolved = os.path.abspath(cand)
				break

		if resolved is None:
			raise FileNotFoundError(f"Line {tok.line}: Included file not found: '{rel_inc}'")

		if resolved in self.included_files:
			return []

		with open(resolved, "r", encoding="utf-8") as inc_f:
			inc_source = inc_f.read()

		inc_tokens = tokenize(inc_source)
		return Parser(inc_tokens, current_file=resolved, included_files=self.included_files).parse_program()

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
		if t.val == "{":
			return BlockStmt(self.parse_block())
		if t.val == "return":
			self.eat()
			expr = None if self.cur().val == ";" else self.parse_expr()
			self.eat("OP", ";")
			return ReturnStmt(expr)
		if t.val == "break":
			self.eat()
			self.eat("OP", ";")
			return BreakStmt()
		if t.val == "continue":
			self.eat()
			self.eat("OP", ";")
			return ContinueStmt()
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
		if not vtype.is_array and self.match("OP", "["):
			vtype.is_array = True
			if not self.match("OP", "]"):
				vtype.array_size = self.parse_expr()
				self.eat("OP", "]")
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
		left = self.parse_ternary()
		if self.cur().val in ("=", "+=", "-=", "*=", "/="):
			op = self.eat().val
			right = self.parse_assign()
			return BinaryOp(op, left, right)
		return left

	def parse_ternary(self):
		cond = self.parse_logic_or()
		if self.match("OP", "?"):
			then_expr = self.parse_expr()
			self.eat("OP", ":")
			else_expr = self.parse_ternary()
			return TernaryOp(cond, then_expr, else_expr)
		return cond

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
				start_expr = None
				if not self.cur().val == "..":
					start_expr = self.parse_expr()
				if self.match("OP", ".."):
					end_expr = None if self.cur().val == "]" else self.parse_expr()
					self.eat("OP", "]")
					expr = SliceExpr(expr, start_expr, end_expr)
				else:
					self.eat("OP", "]")
					expr = IndexExpr(expr, start_expr)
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
	"ivec4": "ivec4",
	"uvec2": "uvec2",
	"uvec3": "uvec3",
	"uvec4": "uvec4",
	"bvec2": "bvec2",
	"bvec3": "bvec3",
	"bvec4": "bvec4",
	"mat2": "mat2",
	"mat3": "mat3",
	"mat4": "mat4",
	"Shader": "gl_shader",
	"Mesh": "gl_mesh",
	"Texture": "gl_texture",
	"Sound": "gl_sound"
}

SWIZZLE_MAP = {
	"r": "x", "g": "y", "b": "z", "a": "w",
	"x": "x", "y": "y", "z": "z", "w": "w",
}

VEC_SCALAR_TYPE = {
	"vec2": "float", "vec3": "float", "vec4": "float",
	"ivec2": "int", "ivec3": "int", "ivec4": "int",
	"uvec2": "uint", "uvec3": "uint", "uvec4": "uint",
	"bvec2": "bool", "bvec3": "bool", "bvec4": "bool",
}

VEC_PREFIX = {
	"float": "vec", "int": "ivec", "uint": "uvec", "bool": "bvec"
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
		self.link_borrows: List[Dict[str, str]] = []
		self.slice_types: set = set()
		self.sp_counter: int = 0
		self.sp_stack: List[str] = []
		self.loop_sp_depths: List[int] = []

	def emit(self, line: str = ""):
		self.out.append(("    " * self.indent) + line)

	def push_scope(self):
		self.scopes.append({})
		self.link_borrows.append({})

	def pop_scope(self):
		self.scopes.pop()
		self.link_borrows.pop()

	def check_link_borrow(self, arr_name: str, method: str):
		for scope_links in self.link_borrows:
			for lk, target in scope_links.items():
				if target == arr_name:
					raise MemoryError(f"Cannot mutate '{arr_name}.{method}()' while link '{lk}' is active.")
					
	def resolve_borrow_root(self, expr: object) -> Optional[str]:
		cur = expr
		while isinstance(cur, (IndexExpr, SliceExpr, MemberExpr)):
			cur = cur.obj
		if isinstance(cur, Ident):
			for scope_links in reversed(self.link_borrows):
				if cur.name in scope_links:
					return scope_links[cur.name]
			return cur.name
		return None

	def get_var_scope_depth(self, name: str) -> int:
		for idx in range(len(self.scopes) - 1, -1, -1):
			if name in self.scopes[idx]:
				return idx
		return -1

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
		self.emit('#include "glang_math.h"')
		self.emit('#ifdef _WIN32')
		self.emit('#include "glang_win32.h"')
		self.emit('#endif')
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

		if "gui_begin" in self.funcs:
			self.emit('#include "glang_gui.h"')
			self.emit("")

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
		self.emit("glang_stack_init(1024ULL * 1024ULL * 1024ULL);")
		self.emit("gl_slice_string args = { (const char**)argv, (size_t)argc };")
		self.emit("int32_t code = gl_user_main(args);")
		self.emit("glang_stack_shutdown();")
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
			if f.ftype.storage == "link":
				raise MemoryError(
					f"G-Lang Safety Error in struct '{node.name}': "
					f"Field '{f.name}' cannot use 'link' storage (links cannot escape into structs)."
				)
			self.emit(f"{self.c_type(f.ftype)} {f.name};")
		self.indent -= 1
		self.emit(f"}} {node.name};")
		self.emit(f"GLANG_DEFINE_SLICE({node.name}, {node.name});")
		self.emit("")

	def format_param(self, p: Param) -> str:
		ct = self.c_type(p.ptype)
		if p.ptype.is_array and p.ptype.storage == "link":
			return f"gl_slice_{p.ptype.base} {p.name}"
		if p.qual == "in":
			if p.ptype.base in ("mat2", "mat3", "mat4"):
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
		self.sp_counter = 0
		self.sp_stack.clear()
		self.loop_sp_depths.clear()

		self.emit_scoped_body(node.body, is_loop=False, is_func_void=(node.ret_type.base == "void"))

		self.indent -= 1
		self.emit("}")
		self.emit("")
		self.pop_scope()


	def block_has_stack(self, stmts: List[object]) -> bool:
		return any(isinstance(s, VarDecl) and s.vtype.storage == "stack" for s in stmts)

	def emit_scoped_body(self, stmts: List[object], is_loop: bool = False, is_func_void: bool = False):
		has_stack = self.block_has_stack(stmts)
		sp_var = None
		if has_stack:
			sp_var = f"_gl_sp_{self.sp_counter}"
			self.sp_counter += 1
			self.sp_stack.append(sp_var)
			self.emit(f"size_t {sp_var} = glang_stack_save();")

		if is_loop:
			self.loop_sp_depths.append(len(self.sp_stack) - (1 if has_stack else 0))

		for s in stmts:
			self.emit_stmt(s)

		if is_loop:
			self.loop_sp_depths.pop()

		if has_stack:
			if not is_func_void:
				self.emit(f"glang_stack_restore({sp_var});")
			else:
				self.emit(f"glang_stack_restore({sp_var});")
			self.sp_stack.pop()

	def emit_stmt(self, stmt: object, restore_sp: bool = False):
		if isinstance(stmt, VarDecl):
			if stmt.vtype.storage == "stack" and stmt.vtype.is_array:
				ct = self.c_type(stmt.vtype)
				cap = self.emit_expr(stmt.vtype.array_size) if stmt.vtype.array_size else "8"
				self.declare_var(stmt.name, f"{stmt.vtype.base}[]", "stack")
				self.emit(f"GlangStackArray {stmt.name} = GLANG_SARRAY_NEW({ct}, {cap});")
			elif stmt.vtype.storage == "link":
				ct = self.c_type(stmt.vtype)
				root_owner = self.resolve_borrow_root(stmt.init) if stmt.init is not None else None
				if root_owner is not None:
					self.link_borrows[-1][stmt.name] = root_owner

				if stmt.vtype.is_array:
					self.declare_var(stmt.name, f"{stmt.vtype.base}[]", "link")
					if stmt.init is None:
						self.emit(f"{ct} {stmt.name} = {{ NULL, 0 }};")
					elif isinstance(stmt.init, Ident):
						_, init_storage = self.lookup_var(stmt.init.name)
						if init_storage == "stack":
							elem_ct = TYPE_MAP.get(stmt.vtype.base, stmt.vtype.base)
							self.emit(
								f"{ct} {stmt.name} = (gl_slice_{stmt.vtype.base})"
								f"{{ ({elem_ct}*){stmt.init.name}.data, {stmt.init.name}.len }};"
							)
						else:
							self.emit(f"{ct} {stmt.name} = {self.emit_expr(stmt.init)};")
					else:
						self.emit(f"{ct} {stmt.name} = {self.emit_expr(stmt.init)};")
				else:
					self.declare_var(stmt.name, stmt.vtype.base, "link")
					if isinstance(stmt.init, IndexExpr):
						idx_c = self.emit_expr(stmt.init.index)
						if isinstance(stmt.init.obj, Ident) and self.lookup_var(stmt.init.obj.name)[1] == "stack":
							self.emit(f"{ct}* {stmt.name} = GLANG_SARRAY_PTR({stmt.init.obj.name}, {ct}, {idx_c});")
						else:
							obj_c = self.emit_expr(stmt.init.obj)
							self.emit(f"{ct}* {stmt.name} = &({obj_c}.data[{idx_c}]);")
					elif isinstance(stmt.init, Ident) and self.lookup_var(stmt.init.name)[1] == "link":
						self.emit(f"{ct}* {stmt.name} = {stmt.init.name};")
					else:
						self.emit(f"{ct}* {stmt.name} = NULL;")
			else:
				ct = self.c_type(stmt.vtype)
				self.declare_var(stmt.name, stmt.vtype.base, "val")
				if stmt.init is not None:
					self.emit(f"{ct} {stmt.name} = {self.emit_expr(stmt.init)};")
				else:
					self.emit(f"{ct} {stmt.name};")
		elif isinstance(stmt, ReturnStmt):
			if stmt.expr is not None:
				val_code = self.emit_expr(stmt.expr)
				if self.sp_stack:
					self.emit(f"glang_stack_restore({self.sp_stack[0]});")
				self.emit(f"return {val_code};")
			else:
				if self.sp_stack:
					self.emit(f"glang_stack_restore({self.sp_stack[0]});")
				self.emit("return;")
		elif isinstance(stmt, BreakStmt):
			if self.loop_sp_depths:
				target_depth = self.loop_sp_depths[-1]
				if len(self.sp_stack) > target_depth:
					self.emit(f"glang_stack_restore({self.sp_stack[target_depth]});")
			self.emit("break;")
		elif isinstance(stmt, ContinueStmt):
			if self.loop_sp_depths:
				target_depth = self.loop_sp_depths[-1]
				if len(self.sp_stack) > target_depth:
					self.emit(f"glang_stack_restore({self.sp_stack[target_depth]});")
			self.emit("continue;")
		elif isinstance(stmt, BlockStmt):
			self.push_scope()
			self.emit("{")
			self.indent += 1
			self.emit_scoped_body(stmt.stmts)
			self.indent -= 1
			self.emit("}")
			self.pop_scope()
		elif isinstance(stmt, IfStmt):
			cond = self.emit_expr(stmt.cond)
			self.emit(f"if ({cond}) {{")
			self.indent += 1
			self.emit_scoped_body(stmt.then_body)
			self.indent -= 1
			if stmt.else_body:
				self.emit("} else {")
				self.indent += 1
				self.emit_scoped_body(stmt.else_body)
				self.indent -= 1
			self.emit("}")
		elif isinstance(stmt, WhileStmt):
			cond = self.emit_expr(stmt.cond)
			self.emit(f"while ({cond}) {{")
			self.indent += 1
			self.emit_scoped_body(stmt.body, is_loop=True)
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
			self.emit_scoped_body(stmt.body, is_loop=True)
			self.indent -= 1
			self.emit("}")
			self.pop_scope()
		elif isinstance(stmt, ExprStmt):
			if isinstance(stmt.expr, CallExpr) and stmt.expr.callee.endswith(".pop"):
				arr_name = stmt.expr.callee.split(".", 1)[0]
				_, st = self.lookup_var(arr_name)
				if st == "stack":
					self.check_link_borrow(arr_name, "pop")
					self.emit(f"GLANG_SARRAY_POP_VOID({arr_name});")
					return
			self.emit(f"{self.emit_expr(stmt.expr)};")

	def infer_binop_type(self, op: str, lt: str, rt: str) -> str:
		if op == "*" and lt in ("mat2", "mat3", "mat4"):
			if rt == lt:
				return lt
			return {"mat2": "vec2", "mat3": "vec3", "mat4": "vec4"}.get(lt, lt)
		if op == "*" and rt in ("mat2", "mat3", "mat4"):
			if lt == rt:
				return rt
			return {"mat2": "vec2", "mat3": "vec3", "mat4": "vec4"}.get(rt, rt)
		if lt in VEC_SCALAR_TYPE or lt in ("mat2", "mat3", "mat4"):
			return lt
		return rt

	def emit_vec_mat_binop(self, op: str, l_code: str, r_code: str, lt: str, rt: str) -> Optional[str]:
		if op not in ("+", "-", "*", "/"):
			return None

		# Float, signed int, and unsigned int vectors
		all_vecs = ("vec2", "vec3", "vec4", "ivec2", "ivec3", "ivec4", "uvec2", "uvec3", "uvec4")
		scalar_suffix = {"float": "f", "int": "i", "uint": "u"}

		if lt in all_vecs and rt == lt:
			fn_map = {"+": "add", "-": "sub", "*": "mul_v", "/": "div_v"}
			return f"{lt}_{fn_map[op]}({l_code}, {r_code})"

		if lt in all_vecs and rt in scalar_suffix:
			suf = scalar_suffix[rt]
			fn_map = {"+": f"add_{suf}", "-": f"sub_{suf}", "*": f"mul_{suf}", "/": f"div_{suf}"}
			return f"{lt}_{fn_map[op]}({l_code}, {r_code})"

		if rt in all_vecs and lt in scalar_suffix:
			suf = scalar_suffix[lt]
			fn_map = {"+": f"{suf}_add_{rt}", "-": f"{suf}_sub_{rt}", "*": f"{suf}_mul_{rt}", "/": f"{suf}_div_{rt}"}
			return f"{fn_map[op]}({l_code}, {r_code})"

		# Matrices (mat2, mat3, mat4)
		mats = ("mat2", "mat3", "mat4")
		mat_vec = {"mat2": "vec2", "mat3": "vec3", "mat4": "vec4"}
		vec_prefix = {"vec2": "v2", "vec3": "v3", "vec4": "v4"}

		if lt in mats and rt == lt and op in ("+", "-", "*"):
			fn_map = {"+": "add", "-": "sub", "*": "mul"}
			return f"{lt}_{fn_map[op]}({l_code}, {r_code})"

		if lt in mats and rt == "float" and op in ("*", "/"):
			fn_map = {"*": "mul_f", "/": "div_f"}
			return f"{lt}_{fn_map[op]}({l_code}, {r_code})"

		if rt in mats and lt == "float" and op == "*":
			return f"f_mul_{rt}({l_code}, {r_code})"

		if op == "*" and lt in mats and rt == mat_vec[lt]:
			vp = vec_prefix[rt]
			if lt == "mat4":
				return f"mat4_mul_v4(&({l_code}), {r_code})"
			return f"{lt}_mul_{vp}({l_code}, {r_code})"

		if op == "*" and rt in mats and lt == mat_vec[rt]:
			vp = vec_prefix[lt]
			if rt == "mat4":
				return f"v4_mul_mat4({l_code}, &({r_code}))"
			return f"{vp}_mul_{rt}({l_code}, {r_code})"

		return None

	def emit_expr(self, expr: object) -> str:
		if isinstance(expr, Literal):
			if expr.kind == "float":
				expr.inferred_type = "float"
				return f"{expr.val}f"
			if expr.kind == "int" and expr.val.lower().endswith("u"):
				expr.inferred_type = "uint"
				return expr.val
			expr.inferred_type = expr.kind
			return expr.val

		if isinstance(expr, Ident):
			if expr.name.startswith(("GL_KEY_", "GL_MOUSE_")):
				expr.inferred_type = "int"
				return expr.name
			vtype, storage = self.lookup_var(expr.name)
			expr.inferred_type = vtype
			if expr.name in self.ref_params or (storage == "link" and not vtype.endswith("[]")):
				return f"(*{expr.name})"
			return expr.name

		if isinstance(expr, UnaryOp):
			inner = self.emit_expr(expr.expr)
			it = expr.expr.inferred_type
			expr.inferred_type = it
			if expr.op == "-" and it in ("vec2", "vec3", "vec4", "ivec2", "ivec3", "ivec4"):
				return f"{it}_neg({inner})"
			if expr.op == "-" and it in ("mat2", "mat3", "mat4"):
				return f"{it}_mul_f({inner}, -1.0f)"
			return f"{inner}{expr.op}" if expr.postfix else f"({expr.op}{inner})"
		
		if isinstance(expr, TernaryOp):
			c_code = self.emit_expr(expr.cond)
			t_code = self.emit_expr(expr.then_expr)
			e_code = self.emit_expr(expr.else_expr)
			expr.inferred_type = expr.then_expr.inferred_type
			return f"({c_code} ? {t_code} : {e_code})"

		if isinstance(expr, MemberExpr):
			obj_code = self.emit_expr(expr.obj)
			ot = expr.obj.inferred_type
			if isinstance(expr.obj, Ident) and ot.endswith("[]") and expr.member == "len":
				_, obj_storage = self.lookup_var(expr.obj.name)
				if obj_storage == "stack":
					expr.inferred_type = "uint64"
					return f"GLANG_SARRAY_LEN({obj_code})"
				if obj_storage == "link":
					expr.inferred_type = "uint64"
					return f"{obj_code}.len"

			if ot in VEC_SCALAR_TYPE:
				mapped = "".join(SWIZZLE_MAP.get(ch, ch) for ch in expr.member)
				st = VEC_SCALAR_TYPE[ot]
				if len(mapped) == 1:
					expr.inferred_type = st
					return f"{obj_code}.{mapped}"
				if 2 <= len(mapped) <= 4:
					res_t = f"{VEC_PREFIX[st]}{len(mapped)}"
					expr.inferred_type = res_t
					comps = ", ".join(f"{obj_code}.{c}" for c in mapped)
					return f"{res_t}_new({comps})"

			if ot in self.structs:
				expr.inferred_type = self.structs[ot][expr.member]
				if isinstance(expr.obj, Ident) and self.lookup_var(expr.obj.name)[1] == "link":
					return f"{expr.obj.name}->{expr.member}"
				return f"{obj_code}.{expr.member}"

		if isinstance(expr, IndexExpr):
			obj_code = self.emit_expr(expr.obj)
			idx_code = self.emit_expr(expr.index)
			ot = expr.obj.inferred_type
			if ot in ("mat2", "mat3", "mat4"):
				col_t = {"mat2": "vec2", "mat3": "vec3", "mat4": "vec4"}[ot]
				expr.inferred_type = col_t
				return f"{ot}_get_col({obj_code}, {idx_code})"

			if ot in VEC_SCALAR_TYPE:
				st = VEC_SCALAR_TYPE[ot]
				ct = TYPE_MAP[st]
				dim = int(ot[-1])
				expr.inferred_type = st
				if isinstance(expr.index, Literal) and expr.index.val in ("0", "1", "2", "3"):
					comp = ("x", "y", "z", "w")[int(expr.index.val)]
					return f"{obj_code}.{comp}"
				z_val = f"{obj_code}.z" if dim >= 3 else "0"
				w_val = f"{obj_code}.w" if dim >= 4 else "0"
				return f"(({ct}[4]){{ {obj_code}.x, {obj_code}.y, {z_val}, {w_val} }})[{idx_code}]"

			elem_t = ot[:-2] if ot.endswith("[]") else ot
			expr.inferred_type = elem_t

			if isinstance(expr.obj, Ident) and ot.endswith("[]"):
				_, obj_storage = self.lookup_var(expr.obj.name)
				if obj_storage == "stack":
					ct = TYPE_MAP.get(elem_t, elem_t)
					return f"GLANG_SARRAY_GET({obj_code}, {ct}, {idx_code})"
				if obj_storage == "link":
					return f"{obj_code}.data[{idx_code}]"

			return f"{obj_code}[{idx_code}]"

		if isinstance(expr, SliceExpr):
			obj_code = self.emit_expr(expr.obj)
			ot = expr.obj.inferred_type
			if not ot.endswith("[]"):
				raise TypeError(f"Cannot slice non-array type '{ot}'")
			elem_t = ot[:-2]
			ct = TYPE_MAP.get(elem_t, elem_t)
			expr.inferred_type = ot
			start_c = self.emit_expr(expr.start) if expr.start is not None else "0"
			if isinstance(expr.obj, Ident):
				_, obj_storage = self.lookup_var(expr.obj.name)
				if obj_storage in ("stack", "link"):
					end_c = self.emit_expr(expr.end) if expr.end is not None else f"{obj_code}.len"
					cast_prefix = f"({ct}*)" if obj_storage == "stack" else ""
					return (
						f"({{ size_t _s = (size_t)({start_c}), _e = (size_t)({end_c}); "
						f"glang_check_slice_bounds(_s, _e, {obj_code}.len); "
						f"(gl_slice_{elem_t}){{ {cast_prefix}{obj_code}.data + _s, _e - _s }}; }})"
					)

					
		if isinstance(expr, BinaryOp):
			# 1. Link escape check on assignment
			if expr.op == "=" and isinstance(expr.left, Ident):
				lhs_name = expr.left.name
				lhs_type, lhs_storage = self.lookup_var(lhs_name)
				if lhs_storage == "link":
					lhs_depth = self.get_var_scope_depth(lhs_name)
					rhs_root = self.resolve_borrow_root(expr.right)
					if rhs_root is not None:
						rhs_depth = self.get_var_scope_depth(rhs_root)
						if rhs_depth > lhs_depth:
							raise MemoryError(
								f"G-Lang Escape Error: Cannot assign inner-scope target '{rhs_root}' "
								f"to outer-scope link '{lhs_name}'."
							)
						self.link_borrows[lhs_depth][lhs_name] = rhs_root
			
			# 2A. Matrix element / column-swizzle write-backs: m[col][row] = val or m[col].xy += vec2(...)
			if expr.op in ("=", "+=", "-=", "*=", "/=") and isinstance(expr.left, (IndexExpr, MemberExpr)):
				inner_idx = expr.left.obj
				if isinstance(inner_idx, IndexExpr):
					mat_code = self.emit_expr(inner_idx.obj)
					ot = inner_idx.obj.inferred_type
					if ot in ("mat2", "mat3", "mat4"):
						dim = int(ot[3])
						col_code = self.emit_expr(inner_idx.index)
						r_code = self.emit_expr(expr.right)
						rt = expr.right.inferred_type
						expr.inferred_type = rt
						if isinstance(expr.left, IndexExpr):
							row_code = self.emit_expr(expr.left.index)
							return f"(({mat_code}).m[({col_code}) * {dim} + ({row_code})] {expr.op} {r_code})"
						if isinstance(expr.left, MemberExpr):
							mapped = "".join(SWIZZLE_MAP.get(ch, ch) for ch in expr.left.member)
							if len(set(mapped)) != len(mapped):
								raise SyntaxError(f"Duplicate swizzle component in l-value '.{expr.left.member}'")
							comp_idx = {"x": 0, "y": 1, "z": 2, "w": 3}
							if len(mapped) == 1:
								r_off = comp_idx[mapped[0]]
								return f"(({mat_code}).m[({col_code}) * {dim} + {r_off}] {expr.op} {r_code})"
							tmp_t = TYPE_MAP.get(rt, rt)
							base_op = expr.op[:-1] if expr.op != "=" else "="
							assigns = []
							for i, ch in enumerate(mapped):
								r_off = comp_idx[ch]
								rhs_part = f"_sw.{'xyzw'[i]}" if rt in VEC_SCALAR_TYPE else "_sw"
								elem_lval = f"({mat_code}).m[_col * {dim} + {r_off}]"
								if base_op == "=":
									assigns.append(f"{elem_lval} = {rhs_part};")
								else:
									assigns.append(f"{elem_lval} {expr.op} {rhs_part};")
							return f"({{ int32_t _col = ({col_code}); {tmp_t} _sw = {r_code}; {' '.join(assigns)} _sw; }})"
							
			# 2B. Swizzle write-backs: e.g. v.xy = vec2(1.0, 2.0) or v.rgb += color
			if expr.op in ("=", "+=", "-=", "*=", "/=") and isinstance(expr.left, MemberExpr):
				base_code = self.emit_expr(expr.left.obj)
				ot = expr.left.obj.inferred_type
				if ot in VEC_SCALAR_TYPE and len(expr.left.member) > 1:
					mapped = "".join(SWIZZLE_MAP.get(ch, ch) for ch in expr.left.member)
					if len(set(mapped)) != len(mapped):
						raise SyntaxError(f"Duplicate swizzle component in l-value '.{expr.left.member}'")
					r_code = self.emit_expr(expr.right)
					rt = expr.right.inferred_type
					st = VEC_SCALAR_TYPE[ot]
					expr.inferred_type = rt
					base_op = expr.op[:-1] if expr.op != "=" else "="
					if len(mapped) == 1:
						return f"({base_code}.{mapped} {expr.op} {r_code})"
					tmp_t = TYPE_MAP.get(rt, rt)
					assigns = []
					for i, ch in enumerate(mapped):
						comp = "xyzw"[i]
						rhs_part = f"_sw.{comp}" if rt in VEC_SCALAR_TYPE else "_sw"
						if base_op == "=":
							assigns.append(f"{base_code}.{ch} = {rhs_part};")
						else:
							assigns.append(f"{base_code}.{ch} {expr.op} {rhs_part};")
					return f"({{ {tmp_t} _sw = {r_code}; {' '.join(assigns)} _sw; }})"
					
			# 3. Matrix column write-backs: e.g. m[0] = vec4(...) or m[1] += col
			if expr.op in ("=", "+=", "-=", "*=", "/=") and isinstance(expr.left, IndexExpr):
				mat_code = self.emit_expr(expr.left.obj)
				ot = expr.left.obj.inferred_type
				if ot in ("mat2", "mat3", "mat4"):
					idx_code = self.emit_expr(expr.left.index)
					r_code = self.emit_expr(expr.right)
					col_t = {"mat2": "vec2", "mat3": "vec3", "mat4": "vec4"}[ot]
					expr.inferred_type = col_t
					if expr.op == "=":
						return f"({{ {col_t} _c = {r_code}; {ot}_set_col(&({mat_code}), {idx_code}, _c); _c; }})"
					op_fn = {"+=": "add", "-=": "sub", "*=": "mul_v", "/=": "div_v"}[expr.op]
					return (
						f"({{ {col_t} _c = {col_t}_{op_fn}({ot}_get_col({mat_code}, {idx_code}), {r_code}); "
						f"{ot}_set_col(&({mat_code}), {idx_code}, _c); _c; }})"
					)

			# 4. General binary expressions (including compound +=, -=, *=, /=)
			is_compound = expr.op in ("+=", "-=", "*=", "/=")
			op = expr.op[:-1] if is_compound else expr.op
			l_code = self.emit_expr(expr.left)
			r_code = self.emit_expr(expr.right)
			lt, rt = expr.left.inferred_type, expr.right.inferred_type

			res_code = self.emit_vec_mat_binop(op, l_code, r_code, lt, rt)
			if res_code is not None:
				expr.inferred_type = self.infer_binop_type(op, lt, rt)
				if is_compound:
					return f"({l_code} = {res_code})"
				return res_code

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
				obj_type, storage = self.lookup_var(obj_name)
				if storage == "stack" and obj_type.endswith("[]") and method in ("push", "pop", "resize"):
					self.check_link_borrow(obj_name, method)
					ct = TYPE_MAP.get(obj_type[:-2], obj_type[:-2])
					if method == "resize":
						expr.inferred_type = "void"
						return (
							f"({{ size_t _n = (size_t)({arg_codes[0]}); "
							f"while ({obj_name}.len < _n) {{ {ct} _z = {{0}}; GLANG_SARRAY_PUSH({obj_name}, {ct}, _z); }} "
							f"while ({obj_name}.len > _n) {{ GLANG_SARRAY_POP_VOID({obj_name}); }} }})"
						)
					expr.inferred_type = "void" if method == "push" else obj_type[:-2]
					return f"GLANG_SARRAY_PUSH({obj_name}, {ct}, {arg_codes[0]})" if method == "push" else f"GLANG_SARRAY_POP({obj_name}, {ct})"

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
						is_sampler = known_type and "sampler" in known_type
						if known_type and known_type != val_type and not (is_sampler and val_type == "int"):
							raise TypeError(
								f"Shader uniform '{u_name_lit}' expects '{known_type}', got '{val_type}'"
							)

						setter = f"gl_shader_set_{val_type}"
						if val_type == "mat4":
							return f"{setter}({obj_name}, {arg_codes[0]}, &({val_code}))"
						return f"{setter}({obj_name}, {arg_codes[0]}, {val_code})"

				if obj_type == "Mesh":
					if method == "draw":
						expr.inferred_type = "void"
						return f"gl_mesh_draw({obj_name})"
					if method == "update":
						expr.inferred_type = "void"
						raw_name = expr.args[0].name
						_, arg_storage = self.lookup_var(raw_name)
						slice_arg = f"(gl_slice_float){{ (float*){raw_name}.data, {raw_name}.len }}" if arg_storage == "stack" else arg_codes[0]
						return f"gl_mesh_update(&({obj_name}), {slice_arg})"
					if method == "destroy":
						expr.inferred_type = "void"
						return f"gl_mesh_destroy(&({obj_name}))"

				if obj_type == "Texture":
					if method == "bind":
						expr.inferred_type = "void"
						unit = arg_codes[0] if arg_codes else "0"
						return f"gl_tex_bind({obj_name}, {unit})"
					if method == "destroy":
						expr.inferred_type = "void"
						return f"gl_tex_destroy(&({obj_name}))"
				
				if obj_type == "Sound":
					if method in ("play", "loop", "update", "stop", "pause", "resume", "destroy"):
						expr.inferred_type = "void"
						return f"gl_sound_{method}(&({obj_name}))"
					if method == "set_volume":
						expr.inferred_type = "void"
						return f"gl_sound_set_volume({obj_name}, {arg_codes[0]})"
					if method == "set_pitch":
						expr.inferred_type = "void"
						return f"gl_sound_set_pitch({obj_name}, {arg_codes[0]})"

			if fn in ("float", "int", "uint", "bool"):
				expr.inferred_type = fn
				return f"({TYPE_MAP[fn]})({arg_codes[0]})"

			# Vector constructors: vec2..4, ivec2..4, uvec2..4, bvec2..4
			if fn in VEC_SCALAR_TYPE:
				expr.inferred_type = fn
				if len(arg_codes) == 1:
					if arg_types[0] == fn:
						return arg_codes[0]
					if fn == "uvec3" and arg_types[0] == "vec3":
						return f"uvec3_from_v3({arg_codes[0]})"
					return f"{fn}_splat({arg_codes[0]})"
				if fn == "vec3" and len(arg_codes) == 2:
					if arg_types[0] == "vec2":
						return f"vec3_from_v2({arg_codes[0]}, {arg_codes[1]})"
					if arg_types[1] == "vec2":
						return f"vec3_from_f_v2({arg_codes[0]}, {arg_codes[1]})"
				if fn == "vec4" and len(arg_codes) == 2:
					if arg_types[0] == "vec3":
						return f"vec4_from_v3({arg_codes[0]}, {arg_codes[1]})"
					if arg_types[1] == "vec3":
						return f"vec4_from_f_v3({arg_codes[0]}, {arg_codes[1]})"
					if arg_types[0] == "vec2" and arg_types[1] == "vec2":
						return f"vec4_from_v2_v2({arg_codes[0]}, {arg_codes[1]})"
				if fn == "vec4" and len(arg_codes) == 3 and arg_types[0] == "vec2":
					return f"vec4_from_v2_f_f({arg_codes[0]}, {arg_codes[1]}, {arg_codes[2]})"
				if fn == "ivec3" and len(arg_codes) == 2 and arg_types[0] == "ivec2":
					return f"ivec3_from_iv2({arg_codes[0]}, {arg_codes[1]})"
				if fn == "ivec4" and len(arg_codes) == 2 and arg_types[0] == "ivec3":
					return f"ivec4_from_iv3({arg_codes[0]}, {arg_codes[1]})"
				if fn == "uvec3" and len(arg_codes) == 2 and arg_types[0] == "uvec2":
					return f"uvec3_from_uv2({arg_codes[0]}, {arg_codes[1]})"
				if fn == "uvec4" and len(arg_codes) == 2 and arg_types[0] == "uvec3":
					return f"uvec4_from_uv3({arg_codes[0]}, {arg_codes[1]})"
				return f"{fn}_new({', '.join(arg_codes)})"

			# Matrix constructors: mat2, mat3, mat4
			if fn in ("mat2", "mat3", "mat4"):
				expr.inferred_type = fn
				if len(arg_codes) == 0:
					return f"{fn}_identity()"
				if len(arg_codes) == 1:
					if arg_types[0] == fn:
						return arg_codes[0]
					if fn == "mat3" and arg_types[0] == "mat4":
						return f"mat3_from_mat4({arg_codes[0]})"
					if fn == "mat4" and arg_types[0] == "mat3":
						return f"mat4_from_mat3({arg_codes[0]})"
					return f"{fn}_diag({arg_codes[0]})"
				dim = int(fn[3])
				if len(arg_codes) == dim:
					return f"{fn}_cols({', '.join(arg_codes)})"
				return f"(({fn}){{{{ {', '.join(arg_codes)} }}}})"
				
			vec_sfx = {
				"float": "_f", "int": "_i",
				"vec2": "_v2", "vec3": "_v3", "vec4": "_v4",
				"ivec2": "_iv2", "ivec3": "_iv3", "ivec4": "_iv4",
				"uvec2": "_uv2", "uvec3": "_uv3", "uvec4": "_uv4",
				"bvec2": "_bv2", "bvec3": "_bv3", "bvec4": "_bv4",
			}

			# Unary GLSL math functions (scalar + vec2..4)
			unary_fns = (
				"radians", "degrees", "abs", "sign", "floor", "ceil", "round",
				"trunc", "fract", "sqrt", "inversesqrt", "exp", "exp2",
				"log", "log2", "sin", "cos", "tan", "asin", "acos"
			)
			if fn in unary_fns:
				t0 = arg_types[0]
				expr.inferred_type = t0
				if fn in ("radians", "degrees") and t0 == "float":
					return f"gl_{fn}({arg_codes[0]})"
				return f"gl_{fn}{vec_sfx[t0]}({arg_codes[0]})"

			if fn == "atan":
				t0 = arg_types[0]
				expr.inferred_type = t0
				if len(arg_codes) == 2:
					return f"gl_atan2{vec_sfx[t0]}({arg_codes[0]}, {arg_codes[1]})"
				return f"gl_atan{vec_sfx[t0]}({arg_codes[0]})"

			if fn == "pow":
				t0 = arg_types[0]
				expr.inferred_type = t0
				return f"gl_pow{vec_sfx[t0]}({arg_codes[0]}, {arg_codes[1]})"

			if fn == "mod":
				t0, t1 = arg_types[0], arg_types[1]
				expr.inferred_type = t0
				if t0 != "float" and t1 == "float":
					return f"gl_mod{vec_sfx[t0]}_f({arg_codes[0]}, {arg_codes[1]})"
				return f"gl_mod{vec_sfx[t0]}({arg_codes[0]}, {arg_codes[1]})"

			if fn in ("min", "max"):
				t0, t1 = arg_types[0], arg_types[1]
				expr.inferred_type = t0
				if t0 in ("vec2", "vec3", "vec4") and t1 == "float":
					return f"gl_{fn}{vec_sfx[t0]}_f({arg_codes[0]}, {arg_codes[1]})"
				return f"gl_{fn}{vec_sfx[t0]}({arg_codes[0]}, {arg_codes[1]})"

			if fn == "clamp":
				t0, t1 = arg_types[0], arg_types[1]
				expr.inferred_type = t0
				if t0 in ("vec2", "vec3", "vec4") and t1 == t0:
					return f"gl_clamp{vec_sfx[t0]}_v({', '.join(arg_codes)})"
				return f"gl_clamp{vec_sfx[t0]}({', '.join(arg_codes)})"

			if fn == "mix":
				t0, t2 = arg_types[0], arg_types[2]
				expr.inferred_type = t0
				if t0 in ("vec2", "vec3", "vec4") and t2 == t0:
					return f"gl_mix{vec_sfx[t0]}_v({', '.join(arg_codes)})"
				return f"gl_mix{vec_sfx[t0]}({', '.join(arg_codes)})"

			if fn == "step":
				t0, t1 = arg_types[0], arg_types[1]
				expr.inferred_type = t1
				if t0 == "float" and t1 in ("vec2", "vec3", "vec4"):
					return f"gl_step_f{vec_sfx[t1]}({arg_codes[0]}, {arg_codes[1]})"
				return f"gl_step{vec_sfx[t1]}({arg_codes[0]}, {arg_codes[1]})"

			if fn == "smoothstep":
				t0, t2 = arg_types[0], arg_types[2]
				expr.inferred_type = t2
				if t0 == "float" and t2 in ("vec2", "vec3", "vec4"):
					return f"gl_smoothstep_f{vec_sfx[t2]}({', '.join(arg_codes)})"
				return f"gl_smoothstep{vec_sfx[t2]}({', '.join(arg_codes)})"

			# Geometric vector functions
			if fn == "dot":
				expr.inferred_type = "float"
				return f"gl_dot{vec_sfx[arg_types[0]]}({arg_codes[0]}, {arg_codes[1]})"
			if fn == "cross":
				expr.inferred_type = "vec3"
				return f"gl_cross_v3({arg_codes[0]}, {arg_codes[1]})"
			if fn == "length":
				expr.inferred_type = "float"
				return f"gl_length{vec_sfx[arg_types[0]]}({arg_codes[0]})"
			if fn == "distance":
				expr.inferred_type = "float"
				return f"gl_distance{vec_sfx[arg_types[0]]}({arg_codes[0]}, {arg_codes[1]})"
			if fn == "normalize":
				expr.inferred_type = arg_types[0]
				return f"gl_normalize{vec_sfx[arg_types[0]]}({arg_codes[0]})"
			if fn == "faceforward":
				expr.inferred_type = arg_types[0]
				return f"gl_faceforward{vec_sfx[arg_types[0]]}({', '.join(arg_codes)})"
			if fn == "reflect":
				expr.inferred_type = arg_types[0]
				return f"gl_reflect{vec_sfx[arg_types[0]]}({arg_codes[0]}, {arg_codes[1]})"
			if fn == "refract":
				expr.inferred_type = arg_types[0]
				return f"gl_refract{vec_sfx[arg_types[0]]}({', '.join(arg_codes)})"

			# Boolean & relational vector functions
			if fn in ("all", "any"):
				expr.inferred_type = "bool"
				return f"gl_{fn}{vec_sfx[arg_types[0]]}({arg_codes[0]})"
			if fn == "not":
				expr.inferred_type = arg_types[0]
				return f"gl_not{vec_sfx[arg_types[0]]}({arg_codes[0]})"
			if fn in ("lessThan", "lessThanEqual", "greaterThan", "greaterThanEqual", "equal", "notEqual"):
				dim = arg_types[0][-1]
				expr.inferred_type = f"bvec{dim}"
				return f"gl_{fn}{vec_sfx[arg_types[0]]}({arg_codes[0]}, {arg_codes[1]})"

			# Matrix transforms & linear algebra
			if fn in ("translate", "rotate", "scale", "perspective", "ortho", "lookAt"):
				expr.inferred_type = "mat4"
				return f"mat4_{fn}({', '.join(arg_codes)})"
			if fn in ("transpose", "inverse"):
				mt = arg_types[0]
				expr.inferred_type = mt
				arg_ref = f"&({arg_codes[0]})" if mt == "mat4" else arg_codes[0]
				return f"{mt}_{fn}({arg_ref})"
			if fn == "determinant":
				mt = arg_types[0]
				expr.inferred_type = "float"
				arg_ref = f"&({arg_codes[0]})" if mt == "mat4" else arg_codes[0]
				return f"{mt}_determinant({arg_ref})"
			if fn == "matrixCompMult":
				mt = arg_types[0]
				expr.inferred_type = mt
				return f"{mt}_matrixCompMult({arg_codes[0]}, {arg_codes[1]})"
			if fn == "outerProduct":
				dim_c, dim_r = arg_types[0][-1], arg_types[1][-1]
				mt = f"mat{dim_c}"
				expr.inferred_type = mt
				return f"{mt}_outerProduct({arg_codes[0]}, {arg_codes[1]})"


			if fn in self.structs:
				expr.inferred_type = fn
				return f"(({fn}){{{', '.join(arg_codes)}}})"

			if fn in self.funcs:
				ret_t, params = self.funcs[fn]
				expr.inferred_type = ret_t
				lowered_args = []
				for idx, ac in enumerate(arg_codes):
					if idx < len(params):
						p = params[idx]
						if p.ptype.storage == "link" and p.ptype.is_array:
							if isinstance(expr.args[idx], SliceExpr):
								lowered_args.append(ac)
							else:
								raw_name = expr.args[idx].name
								_, arg_storage = self.lookup_var(raw_name)
								ct = TYPE_MAP.get(p.ptype.base, p.ptype.base)
								if arg_storage == "stack":
									lowered_args.append(
										f"(gl_slice_{p.ptype.base}){{ ({ct}*){raw_name}.data, {raw_name}.len }}"
									)
								elif arg_storage == "link":
									lowered_args.append(raw_name)
								else:
									lowered_args.append(
										f"(gl_slice_{p.ptype.base}){{ {raw_name}, _{raw_name}_len }}"
									)
						elif p.qual in ("out", "inout"):
							lowered_args.append(f"&({ac})")
						elif p.ptype.base in ("mat2", "mat3", "mat4"):
							ct = TYPE_MAP[p.ptype.base]
							lowered_args.append(f"(&(({ct}[1]){{ {ac} }}[0]))")
						else:
							lowered_args.append(ac)
					else:
						lowered_args.append(ac)
				return f"{fn}({', '.join(lowered_args)})"

		raise ValueError(f"Unsupported expression: {expr}")


# =========================================================================
# 5. CLI DRIVER & CROSS-PLATFORM COMPILER INVOCATION
# =========================================================================

def pkg_config_flags(pkg: str) -> List[str]:
	if not shutil.which("pkg-config"):
		return []
	try:
		out = subprocess.check_output(
			["pkg-config", "--cflags", "--libs", pkg],
			stderr=subprocess.DEVNULL,
			text=True
		).strip()
		return out.split() if out else []
	except subprocess.CalledProcessError:
		return []

def build_compile_cmd(c_path: str, base_name: str, web: bool) -> Tuple[Optional[List[str]], str]:
	if web:
		out_path = base_name + ".html"
		if not shutil.which("emcc"):
			return None, out_path
		return [
			"emcc", "-O3", "-std=c99", "-I.", c_path, "-o", out_path,
			"-sUSE_SDL=3", "-sFULL_ES3=1", "-sALLOW_MEMORY_GROWTH=1",
			"-sINITIAL_MEMORY=134217728"
		], out_path

	plat = sys.platform
	out_path = base_name + (".exe" if plat == "win32" else "")
	cc = shutil.which("gcc") or shutil.which("clang")

	if plat == "win32":
		if cc:
			return [
				cc, "-O3", "-std=c99", "-I.", c_path, "-o", out_path,
				"-Isdl3/include", "-Lsdl3/lib",
				"-lSDL3", "-lopengl32", "-lgdi32", "-luser32", "-lm"
			], out_path
		if shutil.which("cl"):
			return ["cl", "/O2", "/std:c11", "/I.", c_path, f"/Fe:{out_path}"], out_path
		return None, out_path

	if not cc:
		return None, out_path

	sdl_flags = pkg_config_flags("sdl3")
	if plat == "darwin":
		if not sdl_flags:
			sdl_flags = ["-I/opt/homebrew/include", "-L/opt/homebrew/lib", "-lSDL3"]
		return [
			cc, "-O3", "-std=c99", "-I.", c_path, "-o", out_path,
			*sdl_flags, "-framework", "OpenGL", "-framework", "Cocoa",
			"-framework", "IOKit", "-framework", "CoreVideo", "-lm"
		], out_path

	# Linux / BSD
	if not sdl_flags:
		sdl_flags = ["-Isdl3/include", "-Lsdl3/lib", "-lSDL3"]
	return [
		cc, "-O3", "-std=c99", "-I.", c_path, "-o", out_path,
		*sdl_flags, "-lGL", "-lm", "-ldl", "-lpthread"
	], out_path

def main():
	args = [a for a in sys.argv[1:] if not a.startswith("--")]
	flags = {a for a in sys.argv[1:] if a.startswith("--")}

	if not args:
		print("Usage: python glangc.py <source.gl> [--web] [--c-only]")
		sys.exit(1)

	src_path = args[0]
	base_name = src_path.rsplit(".", 1)[0]
	c_path = base_name + ".c"

	with open(src_path, "r", encoding="utf-8") as f:
		source = f.read()

	tokens = tokenize(source)
	ast = Parser(tokens, current_file=src_path).parse_program()
	c_code = C99CodeGen().generate(ast)

	with open(c_path, "w", encoding="utf-8") as f:
		f.write(c_code)

	print(f"[glangc] Generated C99 source: {c_path}")
	if "--c-only" in flags:
		return

	is_web = "--web" in flags
	cmd, out_path = build_compile_cmd(c_path, base_name, is_web)
	if not cmd:
		target_hint = "emcc (Emscripten)" if is_web else "a C99 compiler"
		print(f"[glangc] {target_hint} not found in PATH. Generated C file is ready to compile manually.")
		return

	print(f"[glangc] Compiling target ({sys.platform if not is_web else 'web'}): {' '.join(cmd)}")
	subprocess.run(cmd, check=True)
	if os.name == "nt" and "-o" in cmd:
		repo_dir = os.path.dirname(os.path.abspath(__file__))
		src_dll = os.path.join(repo_dir, "SDL3.dll")
		out_path = cmd[cmd.index("-o") + 1]
		out_dir = os.path.dirname(os.path.abspath(out_path))
		dst_dll = os.path.join(out_dir, "SDL3.dll")
		if os.path.isfile(src_dll) and os.path.abspath(src_dll) != os.path.abspath(dst_dll):
			shutil.copy2(src_dll, dst_dll)

	norm_out = os.path.normpath(out_path)
	run_hint = f"emrun {norm_out}" if is_web else (f".\\{norm_out}" if sys.platform == "win32" else f"./{norm_out}")
	print(f"[glangc] Success! Run {run_hint}")


if __name__ == "__main__":
	main()
