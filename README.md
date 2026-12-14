# G-Lang

**An easy-to-use, C/GLSL-style compiled programming language (with no raw pointers) built for cross-platform graphics and game development.**

G-Lang combines the clean, math-friendly syntax of **GLSL** with a zero-heap, compiler-managed **Data Stack** memory model inspired by the Goose programming language. Programs written in `.gl` files transpile directly to standard **C99** via `glangc.py` and compile into native executables powered by **SDL3** and **OpenGL 3.3**.

---

## Key Features

* **Familiar C & GLSL Prefix Syntax:** Uses C-style prefix declarations (`vec3 pos = vec3(0.0);`), first-class vector/matrix types (`vec2`, `vec3`, `vec4`, `uvec3`, `mat4`), component swizzling (`color.rgb`, `uv.xy`), and built-in math functions (`dot`, `normalize`, `clamp`, `mix`).
* **No Raw Pointers or Heap Fragmentation:** Eliminates `malloc`, `free`, garbage collection, and null-pointer crashes. Functions use GLSL-style parameter qualifiers (`in`, `out`, `inout`), while dynamic buffers live on a virtual **Data Stack** (`stack`) accessed via compile-time verified slices (`link`).
* **Inline GPU `shader` Blocks:** Write OpenGL `vertex` and `fragment` shaders directly inside your `.gl` source file. The compiler embeds shader strings into your binary and validates uniform types at compile time.
* **Cross-Platform Runtime (`SDL3`):** Built on top of SDL3 for unified windowing, input, timers, and OpenGL context creation across Windows, macOS, Linux, iOS, and Web.

---

## Repository Structure

```text
G-Lang/
├── glangc.py           # G-Lang lexer, parser, safety checker, and C99 transpiler
├── glang_runtime.h     # Virtual Data Stack arena allocator & GLSL vector/matrix math
├── glang_sdl.h         # Cross-platform SDL3 windowing, events, and OpenGL 3.3 loader
├── glang_opengl.h      # Standalone Win32 OpenGL 3.3 backend
├── glang_win32.h       # Standalone Win32 GDI software framebuffer backend
├── examples/
│   ├── sphere_tracer.gl    # CPU software raytracer
│   └── triangle_demo.gl    # Hardware-accelerated OpenGL 3.3 shader demo
├── .gitignore
├── LICENSE             # CC0 1.0 Universal (Public Domain)
└── README.md
```

---

## Language Overview

### 1. Memory Model (`stack` & `link`)

G-Lang splits memory into two zones—the CPU call stack for scalar values (`int`, `float`, `vec3`) and a linear **Virtual Data Stack** (`16 MB` default) for dynamic buffers—eliminating `malloc`, `free`, and garbage collection:

- **`stack` (Dynamic Stack Arrays & Scoped Frames):** Declares a contiguous, bounds-checked buffer on the Data Stack (`stack T arr[cap];`). Arrays grow in place at the top of the stack via `.push()`, shrink via `.pop()`, and track element count with `.len`. When any function, `{ ... }` block, `if`/`else` branch, or `while`/`for` loop exits (including early `return`, `break`, or `continue`), its stack frame resets in $O(1)$ time.
- **`link` (Borrowed References & Sub-Slices):** Creates a non-owning reference (`link T`) or slice view (`link T[]`) into a `stack` array. You can pass whole `stack` arrays into `link T[]` parameters or slice sub-ranges (`arr[start..end]`, `arr[..end]`, `arr[start..]`) with zero copying.
- **Compile-Time Safety Rules:** Before generating C99 code, `glangc.py` raises a `MemoryError` if you mutate (`.push()` / `.pop()`) a `stack` array while any `link` borrows from it, assign an inner-scope target to an outer-scope `link`, return a local stack `link`, or store a `link` field inside a `struct`.

```glsl
int sum_range(link int[] view) {
    int total = 0;
    for (uint64 i = 0; i < view.len; i++) {
        total += view[i];
    }
    return total;
}

int main(string[] args) {
    stack int scores[4];
    scores.push(10);
    scores.push(20);
    scores.push(30);

    {
        link int[] mid = scores[1..3]; // Zero-copy sub-slice [20, 30]
        int s = sum_range(mid);        // 50
        // scores.push(40);            // Compile-time MemoryError while 'mid' is active!
    } // 'mid' goes out of scope here, unlocking 'scores'

    scores.push(40);
    int last = scores.pop();           // 40
    return 0;
}
```


### 2. C Interop (`extern`)
Bind directly to C libraries without header boilerplate using `extern`:

```glsl
extern uint64 gl_win_open(string title, int width, int height);
extern bool gl_win_poll(uint64 win);
extern void gl_win_swap(uint64 win);
```

### 3. Inline `shader` Blocks
Declare vertex and fragment shaders right alongside your host application logic. `glangc.py` reflects `uniform` declarations from your GLSL code so `prog.set(...)` calls are type-checked before compiling:

```glsl
shader GradientTriangle {
    vertex {
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aColor;
        out vec3 vColor;

        void main() {
            vColor = aColor;
            gl_Position = vec4(aPos, 1.0);
        }
    }

    fragment {
        #version 330 core
        in vec3 vColor;
        out vec4 FragColor;
        uniform float uTime;

        void main() {
            vec3 wave = 0.5 + 0.5 * cos(uTime * 2.5 + vColor.rgb * 6.2831);
            FragColor = vec4(mix(vColor, wave, 0.65), 1.0);
        }
    }
}
```

---

## Setup & Installation (Windows 11)

### Prerequisites
1. **Python 3.10+** (to run `glangc.py`)
2. **C99 Compiler** in your system `PATH` (**GCC** via MinGW-w64, **Clang**, or **MSVC**)
3. **SDL3 Development Libraries** (MinGW build)

### Setting Up SDL3
1. Download the latest **`SDL3-devel-3.x.x-mingw.tar.gz`** archive from the [official SDL3 Releases page](https://github.com).
2. Extract the archive and copy the contents of `x86_64-w64-mingw32/` into your repository root as follows:
   * Copy `include/` → `G-Lang/sdl3/include/`
   * Copy `lib/` → `G-Lang/sdl3/lib/`
   * Copy `bin/SDL3.dll` → `G-Lang/SDL3.dll` (next to `glangc.py`)

---

## Building & Running Examples

Run `glangc.py` from the root `G-Lang/` directory to transpile a `.gl` file to C99 and compile it into a native executable:

### Hardware-Accelerated OpenGL Triangle (`SDL3`)
```powershell
python glangc.py examples\(\triangle_demo.gl .\examples\triangle_demo.\)exe
```

### CPU Software Sphere Raytracer
```powershell
python glangc.py examples\sphere_tracer.gl
.\examples\sphere_tracer.exe
```

---

## Roadmap

- [x] Dynamic stack array resizing (`.push()`, `.pop()`, `.len`), range sub-slicing (`arr[start..end]`), per-scope/loop stack frame reclaiming, and compile-time `link` alias/escape checks
- [ ] Full GLSL standard math header (`glang_math.h`) covering all vector/matrix overloads
- [ ] SDL3 keyboard, mouse, and touch input bindings
- [ ] Cross-platform build scripts for macOS, Linux, Web (Emscripten), and iOS (Metal)

---

## License

This project is dedicated to the public domain under the **CC0 1.0 Universal** license. See [LICENSE](LICENSE) for details.

---

## About / Note from Author on AI use

I have always enjoyed coding shaders in GLSL, which has a visually clean syntax and follows simple, traditional C-style language conventions (like prefix variable declarations), but without the headaches of pointers and manual memory management.  You can tell that GLSL was built for graphics/game programmers, with its math-friendly syntax and functionality (dedicated vector and matrix types, component swizzling, and built-in helper functions like dot(), normalize(), mix(), inverse(), reflect(), refract(), etc.).  I am a firm believer in removing friction for the programmer, and the authors of GLSL did this so well, it is inspiring.  The problem was, when I had to leave the comfort of my GLSL file and go back to the host language (C/C++ for Windows development, or JavaScript for WebGL browser-platform development), I found myself having difficulty 'getting back into' the other host language that didn't have the same rules, syntax, memory-model, or just plain ease-of-use.  The closest thing to GLSL is C I guess (because GLSL was based on C), but again, you get friction when having to work with C's pointers and manual memory management, and the overall look of the language gets cluttered with '*'s and '**'s and '&'s littered all over, which makes the code more noisy to look at and harder to reason about at a glance. <br>
<br>
While I was happily coding in GLSL one day, and dreading having to eventually go back into the host language environment, I had a crazy thought:  What if I could program the whole game/graphics project with a GLSL-style language?  Everything could be handled: window creation and management, shader compilation and uniforms management, multicore CPU-usage (for game logic and physics), optional integration with SDL3 under the hood (input, audio, assets, and true cross-platform development/deployment) - all of it in one unifying language.  The only thing that I didn't have a clear picture of was memory management.  Garbage collection was out of the question because this language is for low-level game/graphics programming with high performance applications in mind.  But at the same time, I didn't want to have to deal with the heap, malloc(), free(), and all the pointer baggage that comes along with manual memory management.  I couldn't solve this in my mind, so I let my new language idea go for years. <br>
<br>
Then I recently stumbled onto a YouTube video about Goose - a modern, compiled, high-performance programming language with a data stack-based memory model - so no heap, no garbage collector, with all the benefits of manual memory management and most importantly, no pointers!  The Goose programming language, created by Wouter van Oortmerssen, inspired me for 2 main reasons: The first is the author's unconventional approach to handling manual memory management that is memory-safe, and at the same time, performant and easy to use and reason about from the user's perspective.  And the second reason was surprising as it was inspiring: the Goose compiler and infrastructure was coded by Claude Fable - an AI model!  I had been following the increasing coding capability of all the various frontier models, but this was the first time I had seen someone use it to help create their dream programming language.  Wouter van Oortmerssen, the human creator, designed the complete language spec and then steered the Claude AI while it wrote the compiler and other backend pieces to make his language actually work. Discovering the Goose language and the story behind it was what inspired me to create G-Lang.  I have a Google Pro AI plan that comes with access to Gemini (at the time of writing this, the exact model is Gemini 4 Hydrogen), so I decided to let Gemini help me bring G-Lang to life.  I would create the complete spec, syntax, and functionality/feel of G-Lang, while Gemini would do the heavy lifting behind the scenes and create the transpiler, lexer/parser, Goose-style data-stack runtime, and SDL3/OpenGL bindings.  Although I have a lot of game and graphics programming experience, I had never tried to create my own programming language, and all the backend requirements that come along with it.  Gemini was awesome at this infrastructure coding part, and I couldn't have done it without this capable AI's help. This was my first time working alongside an AI model to create software.  I was skeptical going into it, because I had always hand-coded every line of every project that I had ever done for over 30 years.  But I must say, as soon as I asked the AI for an infrastructure file to make G-Lang work, and it took literally 2 seconds for Gemini to give me back a complete, working transpiler/lexer/parser, I became a believer in AI-assisted coding!  And with that, I will leave you with the following note, which discloses my use of AI on the G-Lang project:  <br>
<br>
Note on AI use: While the language design, syntax choices, and architectural direction of G-Lang are my own, the lexer/parser (glangc.py), C99 Data Stack runtime (glang_runtime.h), and SDL3/OpenGL bindings (glang_sdl.h) were co-developed with Google Gemini 4 Hydrogen.
