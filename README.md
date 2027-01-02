<img width="8348" height="2168" alt="github readme thing" src="https://github.com/user-attachments/assets/455407fb-4e24-4171-8398-b11145c66db3" />

# ReAviUtl <!-- omit in toc -->

[Need a Japanese version of the README? Click here!](README_JP.md)

ReAviUtl is a decompilation of AviUtl (**AviUtl version 1.10 by KENくん**, the japanese ytpmv software).

The current progress is around 98% complete. 

> [!CAUTION]
> This is not stable yet, so please make backups of your projects and Aviutl folder.

## Table of Contents <!-- omit in toc -->
- [Plugins](#plugins)
  - [Plugin development](#plugin-development)
  - [Porting Plugins](#porting-plugins)
- [Building](#building)
  - [Windows](#windows)
  - [Linux (Native)](#linux-native)
  - [Dark mode (Linux)](#dark-mode-linux)


# Plugins

Plugin support is limited, you can run 32-bit plugin because we made a bridge, but you need **ExEdit for x86** for it to work.
so without 64-bit plugin, the performance will be the same as original AviUtl or worse.

> [!CAUTION]
> The bridge is deprecated as there is now ExEdit for x64, do not open issues about it.

Place `.auf` and `.auo` plugins in `plugins/` next to `reaviutl.exe` (or in the same folder as `reaviutl.exe`).

## Plugin development

TBA

## Porting Plugins

Windows plugin binaries can't be loaded by the native Linux build, so you need the plugin's source code. Plugins are rebuilt as x86_64 ELF shared objects against [pawin32](https://github.com/aviutl-translation-project/pawin32), keeping the `.auf` / `.aui` / `.auo` / `.auc` extension.

### Build setup

Compile the plugin with the same ABI flags as ReAviUtl. This `CMakeLists.txt` builds a filter called `myfilter.auf`:

```cmake
cmake_minimum_required(VERSION 3.16)
project(myfilter C)

set(PAWIN32_DIR "" CACHE PATH "Path to pawin32")
set(REAVIUTL_DIR "" CACHE PATH "Path to ReAviUtl")

add_library(myfilter MODULE myfilter.c)
set_target_properties(myfilter PROPERTIES PREFIX "" SUFFIX ".auf")
target_include_directories(myfilter PRIVATE "${PAWIN32_DIR}/include" "${REAVIUTL_DIR}/include")
target_compile_definitions(myfilter PRIVATE _WIN32=1 _WIN64=1 REAVIUTL_X64=1)
target_compile_options(myfilter PRIVATE -fshort-wchar -mavx2 -mfma -include windows.h)
target_link_libraries(myfilter PRIVATE "${PAWIN32_DIR}/build/libpawin32.so")
```

A minimal filter that halves the brightness:

```c
#include <windows.h>
#include "filter.h"

static BOOL func_proc(FILTER *fp, FILTER_PROC_INFO *fpip)
{
    for (int y = 0; y < fpip->h; y++) {
        PIXEL_YC *row = fpip->ycp_edit + y * fpip->max_w; // stride is max_w, not w
        for (int x = 0; x < fpip->w; x++)
            row[x].y /= 2;
    }
    return TRUE;
}

static FILTER filter = {
    .flag = FILTER_FLAG_EX_INFORMATION,
    .name = "Half brightness",
    .func_proc = func_proc,
};

__declspec(dllexport) FILTER *__stdcall GetFilterTable(void)
{
    return &filter;
}
```

### Entry points

| Plugin | Export |
| --- | --- |
| Filter (`.auf`) | `GetFilterTable` or `GetFilterTableList` (optional `YUY2` variants) |
| Input (`.aui`) | `GetInputPluginTable` |
| Output (`.auo`) | `GetOutputPluginTable` |
| Color (`.auc`) | `GetColorPluginTable` or `GetColorPluginTableYUY2` |

In C++, wrap exports in `extern "C"`. Don't hide them with `-fvisibility=hidden` unless they are marked `__declspec(dllexport)`.

### Things that commonly break

- **`long` is 64-bit** on x86_64 Linux (32-bit on Windows). Use `LONG`, `DWORD` or `<stdint.h>` types for file formats and shared structs.
- **Pointers don't fit in `int` or `DWORD`.** Use `INT_PTR`, `DWORD_PTR` or `LONG_PTR`.
- **Don't hardcode x86 struct offsets or sizes.** The 64-bit layouts differ; use the headers in `include/`.
- **Inline assembly:** MSVC `__asm` blocks must be rewritten, preferably as intrinsics.
- **SEH does nothing.** pawin32 turns `__try` / `__except` into a plain branch, so a crash in a plugin takes down ReAviUtl.
- **Wide strings:** `-fshort-wchar` makes `wchar_t` 16-bit, but glibc's `wcs*` functions expect 32-bit. Don't pass wide strings to them.
- **Filenames are case-sensitive**, including `#include` paths.
- **Missing Win32 functions:** pawin32 only implements part of the API. Unresolved symbols make the plugin fail to load; check with `ldd -r myfilter.auf`.
- **Resources:** `.rc` files are converted to C with `python3 pawin32/tools/rc2c.py <name> input.rc output.c`; add the output to your sources.

Copy the built plugin into `plugins/` next to `reaviutl64`.

# Building

To build ReAviUtl, please see the platform instructions down below.

## Windows

### Requirements

1. Computer that's running Windows 10 or 11
2. [Git for Windows](https://git-scm.com/install/windows)
3. Visual Studio 2019 (or newer) with "Desktop development with C++" and MSVC Build Tools v142 (v14.29)

### Instructions

1. Open up **reaviutl.sln**
2. Select the Project you want to compile (**reaviutl**, **reaviutl_bridge32**)
3. Compile either for Debug if you want **Debug Console** or Release

Or build via CMake:

```powershell
cmake -B build64 -A x64
cmake --build build64 --config Release
```

## Linux (Native)

ReAviUtl can be built natively on x86_64 Linux (no Wine) using `pawin32`.

### Requirements

1. x86_64 Linux with an AVX2-capable CPU
2. GCC or Clang, CMake 3.16+, Ninja (or Make), and Python 3
3. Built `pawin32` (GTK3, Vulkan, PulseAudio, and `libpawin32.so`)

### Instructions

```bash
cmake -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DPAWIN32_DIR=/path/to/pawin32
cmake --build build-linux
```

To bake an `.aul` language pack (such as `EnMod1_5.aul`) into the native Linux resources, pass `-DREAVIUTL_AUL_FILE`:

```bash
cmake -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DPAWIN32_DIR=/path/to/pawin32 \
  -DREAVIUTL_AUL_FILE=/path/to/EnMod1_5.aul
cmake --build build-linux
```

Copy `libpawin32.so` next to `build-linux/reaviutl64` and place native Linux x86_64 `.auf`/`.aui`/`.auo` plugins in `plugins/`.

## Dark mode (Linux)

[DarkenWindow](https://github.com/hebiiro/AviUtl-Plugin-DarkenWindow) does not work on the native Linux build, because it depends on Windows theme and drawing hooks. As an alternative for Linux users, [pawin32-reaviutl](https://github.com/aviutl-translation-project/pawin32-reaviutl) provides a basic dark mode. It does not load DarkenWindow skins.

Build ReAviUtl with `-DPAWIN32_DIR` pointing to `pawin32-reaviutl`, copy its `libpawin32.so` next to `reaviutl64`, and create `theme.conf` in the same folder:

```
theme=Adwaita:dark
dark=1
```

Some icons and controls are still hard to see. See the [pawin32-reaviutl README](https://github.com/aviutl-translation-project/pawin32-reaviutl#themes) for all options.
