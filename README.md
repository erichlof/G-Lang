# G-Lang

**An easy-to-use, C/GLSL-style compiled programming language (with no raw pointers) built for cross-platform graphics and game development.**

G-Lang combines the clean, math-friendly syntax of **GLSL** with a zero-heap, compiler-managed **Data Stack** memory model inspired by the Goose programming language. Programs written in `.gl` files transpile directly to standard **C99** via `glangc.py` and compile into native executables (or WebAssembly via Emscripten) powered by **SDL3** and **OpenGL 3.3**.

---

## Key Features

* **Full GLSL Math & Operator Parity:** Uses C-style prefix declarations (`vec3 pos = vec3(0.0);`), first-class vector/matrix types (`vec2`–`vec4`, `ivec2`–`ivec4`, `uvec2`–`uvec4`, `bvec2`–`bvec4`, `mat2`, `mat3`, `mat4`), 1–4 component swizzling and swizzle write-backs (`color.rgb += tint`, `v.wzyx`), matrix column/element indexing (`m[i]`, `m[col][row]`), scalar-left and scalar-right operators, and GLSL built-in math functions (`dot`, `normalize`, `clamp`, `mix`, `perspective`, `lookAt`, `rotate`, `inverse`, `transpose`, etc.).
* **No Raw Pointers or Heap Fragmentation:** Eliminates `malloc`, `free`, garbage collection, and null-pointer crashes. Functions use GLSL-style parameter qualifiers (`in`, `out`, `inout`), while dynamic buffers live on a virtual **Data Stack** (`stack`) accessed via compile-time verified slices (`link`).
* **Inline GPU `shader` Blocks:** Write OpenGL `vertex` and `fragment` shaders directly inside your `.gl` source file. The compiler embeds shader strings into your binary and validates `uniform` types at compile time.
* **Zero-Heap Immediate-Mode GUI (`glang_gui.h`):** Built on bundled `microui` with a baked 32 px, 512x512 padded `ProggyForever-Regular.ttf` font atlas (`third_party/gui_font_atlas.h`) rendered with `GL_LINEAR` filtering. `glangc.py` automatically emits `#include "glang_gui.h"` when `gui_begin` is declared. Supports fractional scaling via `gui_set_font_scale` (default `0.5625f`) with dynamic padding, spacing, row, slider, and RGB label widths, value-returning widgets (`gui_label_int`, `gui_label_float`, `gui_label_vec3`, `gui_color_rgb`), `gui_wants_mouse`, `gui_window_set_open` (with root `id_stack` lookup), fixed or user-resizable `gui_window_begin` panels, and auto-scaling `gui_overlay_begin` overlays.
* **Cross-Platform Runtime (`SDL3`):** Built on top of SDL3 for unified windowing, keyboard/mouse/gamepad input, timers, audio streams, and OpenGL 3.3 context creation across Windows, macOS, Linux, and Web (`--web`). On Windows, `glangc.py` automatically copies `SDL3.dll` alongside the output executable, and `gl_win_open` resolves `examples/assets/` via `SDL_GetBasePath()` so compiled demos run identically from a terminal or by double-clicking in Windows Explorer. `glang_sdl.h` also undefines `L`, `C`, and `R` after including `stb_vorbis.c` to prevent macro collisions.

---

## Repository Structure

```text
G-Lang/
├── glangc.py                 # G-Lang lexer, parser, AST #include (auto include-once), safety checker & C99 transpiler
├── common_externs.gl         # Shared SDL3, OpenGL 3.3, mesh, texture, model & audio extern declarations
├── gui_externs.gl            # Extern declarations for glang_gui.h immediate-mode GUI widgets
├── glang_runtime.h           # Virtual Data Stack arena allocator & core vector/matrix types
├── glang_math.h              # Full GLSL-style scalar, vector, relational, and mat2/mat3/mat4 math library
├── glang_sdl.h               # Cross-platform SDL3 windowing, input, audio, OpenGL 3.3 & model/texture loader
├── glang_gui.h               # Zero-heap microui backend & scaled font/widget helpers
├── glang_opengl.h            # Standalone Win32 OpenGL 3.3 backend
├── glang_win32.h             # Standalone Win32 GDI software framebuffer backend
├── third_party/              # Bundled single-header/single-file C libraries (zero extra DLLs)
│   ├── stb_image.h           # PNG, JPG, TGA, BMP, GIF, HDR image decoding
│   ├── stb_vorbis.c          # OGG Vorbis audio decoding
│   ├── dr_mp3.h              # MP3 audio decoding
│   ├── fast_obj.h            # Wavefront .obj + .mtl 3D mesh loading
│   ├── cgltf.h               # Khronos .glb / .gltf 2.0 3D scene loading
│   ├── microui.h             # Immediate-mode UI core header
│   ├── microui.c             # Immediate-mode UI core implementation
│   └── gui_font_atlas.h      # Baked 32 px 512x512 padded ProggyForever-Regular.ttf atlas
├── tools/
│   ├── ProggyForever-Regular.ttf # Source TrueType font for the baked GUI atlas
│   └── bake_proggy_atlas.py      # Generates third_party/gui_font_atlas.h from ProggyForever-Regular.ttf
├── examples/
│   ├── assets/               # Sample 3D models, textures, and audio effects for the demos
│   │   ├── models/           # Duck.glb, alien.obj
│   │   ├── images/           # uv-texture.png, uv_grid.jpg
│   │   └── audio/            # Electronic_Chime.mp3, phaseJump1.ogg, Pling.wav
│   ├── model_viewer.gl       # Interactive .glb/.obj viewer with AA fwidth grid, wireframe/hidden-line & floating GUI panels
│   ├── gui_demo.gl           # Immediate-mode GUI widgets, sliders, color & scaling demo
│   ├── textured_quad_demo.gl # Custom stack Mesh (VBO/EBO) & procedural RGBA Texture demo
│   ├── cube_demo.gl          # Interactive 3D spinning cube with WASD/mouse orbit & zoom camera
│   ├── audio_demo.gl         # Procedural Data Stack synthesizer & SDL3 AudioStream SFX demo
│   ├── triangle_demo.gl      # Hardware-accelerated OpenGL 3.3 shader demo
│   ├── sphere_tracer.gl      # Software raytracer running on SDL3 + OpenGL 3.3
│   ├── math_demo.gl          # GLSL reflect, refract, mix, smoothstep & mat4 inverse demo
│   └── math_test.gl          # Automated GLSL math, swizzle & matrix verification suite
├── .gitignore
├── LICENSE                   # CC0 1.0 Universal (Public Domain)
└── README.md
```

---

## Language Overview

### 1. Memory Model (`stack` & `link`)

G-Lang splits memory into two zones—the CPU call stack for scalar values (`int`, `float`, `vec3`) and a linear **Virtual Data Stack** (`1 GB` virtual reservation) for dynamic buffers—eliminating `malloc`, `free`, and garbage collection:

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

### 2. SDL3 Windowing, Input & Render State (`glang_sdl.h`)
Query frame-accurate keyboard, mouse, scroll wheel, and gamepad states—and toggle OpenGL 3.3 wireframe, color-mask, polygon-offset, and alpha-blending state—directly in G-Lang:

```glsl
float dt = gl_get_dt(win);
if (gl_key_down(win, GL_KEY_W)) target.y += 2.5 * dt;
if (gl_key_pressed(win, GL_KEY_SPACE)) paused = !paused;
if (gl_mouse_down(win, GL_MOUSE_LEFT)) {
    vec2 delta = gl_mouse_delta(win);
    yaw -= delta.x * 0.008;
}
vec2 scroll = gl_mouse_wheel(win);
```

### 2B. Shared Extern Declarations (`#include`)
Instead of repeating SDL3, OpenGL 3.3, mesh, texture, audio, or GUI `extern` declarations at the top of every program, include `common_externs.gl` (and `gui_externs.gl` when using `glang_gui.h`). `glangc.py` resolves `#include` directives at the AST level (relative to the current `.gl` file first, falling back to the repository root) with automatic include-once tracking:

```glsl
#include "common_externs.gl"
#include "gui_externs.gl"
extern int printf(string fmt, ...); // Optional per-file extern
```

### 3. Inline `shader` Blocks
Declare vertex and fragment shaders right alongside your host application logic. `glangc.py` reflects `uniform` declarations from your GLSL code so `prog.set(...)` calls are type-checked before compiling:

```glsl
shader CubeShader {
    vertex {
        #version 330 core
        layout(location = 0) in vec3 aPos;
        layout(location = 1) in vec3 aColor;
        uniform mat4 uMVP;
        out vec3 vColor;

        void main() {
            vColor = aColor;
            gl_Position = uMVP * vec4(aPos, 1.0);
        }
    }

    fragment {
        #version 330 core
        in vec3 vColor;
        out vec4 FragColor;

        void main() {
            FragColor = vec4(vColor, 1.0);
        }
    }
}
```

### 4. Custom Stack Meshes & Textures (`glang_sdl.h`)
G-Lang's `gl_tex_load()` supports PNG, JPG, TGA, BMP, GIF, and HDR out of the box via the bundled `third_party/stb_image.h` — or you can build vertex/index buffers and RGBA textures directly on the Data Stack (`stack float[]`, `stack uint[]`) and upload them to OpenGL 3.3 without manual pointer math:

```glsl
Mesh quad = gl_mesh_create(verts, 4, indices);
gl_mesh_layout(quad, 0, 2, 0); // aPos (vec2 at float offset 0)
gl_mesh_layout(quad, 1, 2, 2); // aUV  (vec2 at float offset 2)

Texture tex = gl_tex_create_rgba(pixels, 8, 8, false);
tex.bind(0);
prog.set("uTex", 0);
quad.draw();
```

### 5. SDL3 Audio Streams & Procedural Sound (`glang_sdl.h`)
G-Lang's `gl_sound_load()` supports WAV, MP3, and OGG out of the box via SDL3 and the bundled `third_party/dr_mp3.h` and `third_party/stb_vorbis.c` with zero extra DLLs — or you can synthesize normalized `[-1.0, 1.0]` PCM sound effects directly on the Data Stack (`stack float[]`) and play them back via SDL3's `SDL_AudioStream` with pitch, volume, and seamless looping controls:

```glsl
Sound sfx = gl_sound_create_pcm(samples, 44100, 1);
sfx.set_volume(0.8);
sfx.set_pitch(1.1);
sfx.play();
```

### 6. 3D Model & Material Loading (`.obj`, `.glb`, `.gltf`) (`glang_sdl.h`)
G-Lang's `gl_mesh_load()` loads Wavefront `.obj` and Khronos `.glb` / `.gltf` models out of the box via the bundled `third_party/fast_obj.h` and `third_party/cgltf.h` into a GPU `Mesh` with an 11-float interleaved vertex layout (`location = 0` `vec3 aPos`, `location = 1` `vec3 aNormal`, `location = 2` `vec2 aUV`, `location = 3` `vec3 aColor`). Companion function `gl_tex_load_model()` automatically extracts embedded glTF/GLB textures or Wavefront `.mtl` diffuse maps (`map_Kd`), falling back to a `1x1` white texture when untextured:

```glsl
extern Mesh    gl_mesh_load(string path);
extern Texture gl_tex_load_model(string path, bool filter_linear);

Mesh model     = gl_mesh_load("examples/assets/models/Duck.glb");
Texture matTex = gl_tex_load_model("examples/assets/models/Duck.glb", true);
matTex.bind(0);
model.draw();
model.destroy();
matTex.destroy();
```

### 7. Zero-Heap Immediate-Mode GUI (`glang_gui.h`)
Include `gui_externs.gl` to add zero-heap `microui` panels and HUD overlays backed by the baked 32 px, 512x512 padded `ProggyForever-Regular.ttf` atlas (`GL_LINEAR` filtering). Declaring `gui_begin` triggers `glangc.py` to emit `#include "glang_gui.h"` automatically. Windows opened with `gui_window_begin` stay fixed or user-resizable (no dynamic auto-resizing), while `gui_overlay_begin` auto-scales for compact corner overlays:

```glsl
#include "common_externs.gl"
#include "gui_externs.gl"

// Fractional font scaling (default is 0.5625f); updates padding, spacing, row, slider & RGB label widths
gui_set_font_scale(0.5625);

// Skip 3D camera drag/zoom when the pointer is interacting with UI widgets
bool uiCapturesMouse = gui_wants_mouse();

gui_begin(win);

if (showUI) {
    if (gui_window_begin("Controls", 16, 16, 260, 220)) {
        gui_label_int("FPS: ", fps);
        gui_label_float("Scale: ", modelScale, 2);
        gui_label_vec3("Target: ", target, 2);
        tint = gui_color_rgb("Tint", tint);
        gui_window_end();
    }
} else if (gui_overlay_begin("Open UI", 16, 16, 110, 32)) {
    // Re-open the window using root id_stack lookup
    gui_window_set_open("Controls", true);
    showUI = true;
    gui_window_end();
}

gui_end();
```


---
## Setup & Installation

### Prerequisites
1. **Python 3.10+** (to run `glangc.py`)
2. **C99 Compiler** in your system `PATH` (**GCC** via MinGW-w64, **Clang**, or **MSVC**)
3. **SDL3 Development Libraries**

### Setting Up SDL3 (Windows 11)
1. Download the latest **`SDL3-devel-3.x.x-mingw.tar.gz`** archive from the [official SDL3 Releases page](https://github.com).
2. Extract the archive and copy the contents of `x86_64-w64-mingw32/` into your repository root as follows:
   * Copy `include/` → `G-Lang/sdl3/include/`
   * Copy `lib/` → `G-Lang/sdl3/lib/`
   * Copy `bin/SDL3.dll` → `G-Lang/SDL3.dll` (next to `glangc.py`; automatically copied beside built `.exe` files)

### Setting Up SDL3 (macOS & Linux)
* **macOS (Homebrew):** `brew install sdl3`
* **Linux:** Install your distro's `libsdl3-dev` / `sdl3-devel` package (auto-detected via `pkg-config`).

---
## Building & Running Examples

`glangc.py` automatically detects Windows, macOS, and Linux, and supports `--web` (Emscripten) and `--c-only` flags. Built executables can be launched from the repo root terminal or directly from Windows Explorer:

```powershell
python glangc.py <source.gl> [--web] [--c-only]
```

### Interactive 3D Model Viewer (`SDL3` + `OpenGL 3.3`)
Switch between `Duck.glb` and `alien.obj` (`1`/`2`), cycle default material and UV test textures (`T`), toggle normal debug shading (`N`), cycle solid / wireframe overlay / hidden-line wireframe (`F`), pause turntable spin (`Space`), reset the camera (`R`), toggle floating **Controls** and **Camera / Telemetry** panels (`Tab`, fixed or user-resizable via `gui_window_begin`, plus a titleless auto-scaling corner **Open UI** overlay via `gui_overlay_begin`), and orbit/zoom/pan over an anti-aliased `fwidth` procedural ground grid:

```powershell
python glangc.py examples\model_viewer.gl
.\examples\model_viewer.exe
```

### Immediate-Mode GUI Demo (`SDL3` + `OpenGL 3.3` + `microui`)
```powershell
python glangc.py examples\gui_demo.gl
.\examples\gui_demo.exe
```

### Textured Stack Mesh & Procedural RGBA Texture (`SDL3` + `OpenGL 3.3`)
```powershell
python glangc.py examples\textured_quad_demo.gl
.\examples\textured_quad_demo.exe
```

### Interactive 3D Spinning Cube (`SDL3` + `OpenGL 3.3`)
```powershell
python glangc.py examples\cube_demo.gl
.\examples\cube_demo.exe
```

### Procedural Audio Synthesizer & Sound Effects (`SDL3 AudioStream`)
```powershell
python glangc.py examples\audio_demo.gl
.\examples\audio_demo.exe
```

### Hardware-Accelerated OpenGL Triangle (`SDL3`)
```powershell
python glangc.py examples\triangle_demo.gl
.\examples\triangle_demo.exe
```

### Software Sphere Raytracer (`SDL3` + `OpenGL 3.3`)
```powershell
python glangc.py examples\sphere_tracer.gl
.\examples\sphere_tracer.exe
```

### GLSL Vector & Matrix Math Demo
```powershell
python glangc.py examples\math_demo.gl
.\examples\math_demo.exe
```

### GLSL Math & Operator Parity Test Suite
```powershell
python glangc.py examples\math_test.gl
.\examples\math_test.exe
```

### Regenerating the GUI Font Atlas
```powershell
python tools\bake_proggy_atlas.py
```

---

## Roadmap

- [x] Dynamic stack arrays, range sub-slicing, scoped frame reclaiming, and compile-time `link` safety checks
- [x] Full GLSL math & operator parity (`glang_math.h` + `glangc.py`) with `vec`/`ivec`/`uvec`/`bvec`, `mat2`/`mat3`/`mat4`, swizzles, and scalar-left/right operators
- [x] SDL3 keyboard, mouse, wheel, and gamepad input bindings (`glang_sdl.h`)
- [x] Cross-platform build driver in `glangc.py` for Windows, macOS, Linux, and Web (`--web` via Emscripten)
- [x] Custom `stack` vertex/index buffer mesh & texture upload helpers (`glang_sdl.h` + `third_party/stb_image.h`)
- [x] SDL3 audio stream & sound effect playback helpers (`glang_sdl.h` + `.wav`, `third_party/dr_mp3.h`, `third_party/stb_vorbis.c`)
- [x] 3D model loading (`glang_sdl.h` + `third_party/fast_obj.h` for `.obj` and `third_party/cgltf.h` for `.glb`/`.gltf`)
- [x] Zero-heap immediate-mode GUI (`glang_gui.h` + `third_party/microui.h` / `microui.c` + baked 32 px 512x512 padded font atlas)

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
