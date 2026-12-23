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
  - [Requirements](#requirements)
  - [Instructions](#instructions)


# Plugins

Plugin support is limited, you can run 32-bit plugin because we made a bridge, but you need **ExEdit for x86** for it to work.
so without 64-bit plugin, the performance will be the same as original AviUtl or worse.

> [!CAUTION]
> The bridge is deprecated as there is now ExEdit for x64, do not open issues about it.

Place `.auf` and `.auo` plugins in `plugins/` next to `reaviutl.exe` (or in the same folder as `reaviutl.exe`).

## Plugin development

TBA

## Porting Plugins

TBA

# Building

To build ReAviUtl, please see requirements down below.

## Requirements

1. Computer that's running Windows 10 or 11
2. [Git for Windows](https://git-scm.com/install/windows)
3. Visual Studio 2019 (or newer) with "Desktop development with C++" and MSVC Build Tools v142 (v14.29)

## Instructions

1. Open up **reaviutl.sln**
2. Select the Project you want to compile (**reaviutl**, **reaviutl_bridge32**)
3. Compile either for Debug if you want **Debug Console** or Release
