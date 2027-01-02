<img width="8348" height="2168" alt="github readme thing" src="https://github.com/user-attachments/assets/455407fb-4e24-4171-8398-b11145c66db3" />

# ReAviUtl <!-- omit in toc -->

[英語版の README はこちら](README.md)

ReAviUtl は AviUtl（日本の YTPMV ソフト、**KENくん氏による AviUtl version 1.10**）のデコンパイルプロジェクトです。

現在の進捗は約 98% です。

> [!CAUTION]
> まだ安定版ではないため、プロジェクトと AviUtl フォルダーのバックアップを取ってください。

## 目次 <!-- omit in toc -->
- [プラグイン](#プラグイン)
  - [プラグイン開発](#プラグイン開発)
  - [プラグインの移植](#プラグインの移植)
- [ビルド](#ビルド)
  - [Windows](#windows)
  - [Linux（ネイティブ）](#linuxネイティブ)
  - [ダークモード（Linux）](#ダークモードlinux)


# プラグイン

プラグインの対応は限定的です。ブリッジを用意しているため 32 ビットプラグインを実行できますが、動作させるには **x86 版の拡張編集（ExEdit）** が必要です。
そのため、64 ビットプラグインを使わない場合、パフォーマンスはオリジナルの AviUtl と同等か、それ以下になります。

> [!CAUTION]
> x64 版の ExEdit が登場したため、ブリッジは非推奨です。ブリッジに関する Issue は作成しないでください。

`.auf` および `.auo` プラグインは、`reaviutl.exe` と同じ場所にある `plugins/` フォルダー（または `reaviutl.exe` と同じフォルダー）に配置してください。

## プラグイン開発

準備中

## プラグインの移植

Windows 用のプラグインバイナリはネイティブ Linux 版では読み込めないため、プラグインのソースコードが必要です。[pawin32](https://github.com/aviutl-translation-project/pawin32) を使って x86_64 の ELF 共有オブジェクトとして再ビルドします。拡張子は `.auf` / `.aui` / `.auo` / `.auc` のままです。

### ビルド設定

ReAviUtl と同じ ABI フラグでコンパイルしてください。次の `CMakeLists.txt` は `myfilter.auf` というフィルタをビルドします。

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

輝度を半分にする最小のフィルタ：

```c
#include <windows.h>
#include "filter.h"

static BOOL func_proc(FILTER *fp, FILTER_PROC_INFO *fpip)
{
    for (int y = 0; y < fpip->h; y++) {
        PIXEL_YC *row = fpip->ycp_edit + y * fpip->max_w; // 行の幅は w ではなく max_w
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

### エントリーポイント

| プラグイン | エクスポート |
| --- | --- |
| フィルタ (`.auf`) | `GetFilterTable` または `GetFilterTableList`（任意で `YUY2` 版） |
| 入力 (`.aui`) | `GetInputPluginTable` |
| 出力 (`.auo`) | `GetOutputPluginTable` |
| 色変換 (`.auc`) | `GetColorPluginTable` または `GetColorPluginTableYUY2` |

C++ ではエクスポート関数を `extern "C"` で囲んでください。`-fvisibility=hidden` を使う場合は、`__declspec(dllexport)` を付けてください。

### よくある問題

- x86_64 Linux では **`long` は 64 ビット**です（Windows では 32 ビット）。ファイル形式や共有する構造体には `LONG`、`DWORD`、`<stdint.h>` の型を使ってください。
- **ポインタは `int` や `DWORD` に収まりません。** `INT_PTR`、`DWORD_PTR`、`LONG_PTR` を使ってください。
- **x86 の構造体オフセットやサイズを直接書かないでください。** 64 ビットではレイアウトが異なるため、`include/` のヘッダーを使ってください。
- **インラインアセンブリ：** MSVC の `__asm` ブロックは書き直しが必要です（組み込み関数を推奨）。
- **SEH は機能しません。** pawin32 では `__try` / `__except` は単なる分岐になるため、プラグインがクラッシュすると ReAviUtl も終了します。
- **ワイド文字列：** `-fshort-wchar` により `wchar_t` は 16 ビットになりますが、glibc の `wcs*` 関数は 32 ビットを想定しています。ワイド文字列を渡さないでください。
- `#include` のパスを含め、**ファイル名は大文字と小文字が区別されます。**
- **未実装の Win32 関数：** pawin32 は API の一部のみを実装しています。未解決のシンボルがあるとプラグインは読み込まれません。`ldd -r myfilter.auf` で確認してください。
- **リソース：** `.rc` ファイルは `python3 pawin32/tools/rc2c.py <名前> input.rc output.c` で C に変換し、出力をソースに追加してください。

ビルドしたプラグインは `reaviutl64` と同じ場所の `plugins/` にコピーしてください。

# ビルド

ReAviUtl をビルドするには、使用しているプラットフォームの手順を確認してください。

## Windows

### 必要環境

1. Windows 10 または 11 を搭載したコンピューター
2. [Git for Windows](https://git-scm.com/install/windows)
3. Visual Studio 2019（以降）、「C++ によるデスクトップ開発」ワークロードと MSVC Build Tools v142 (v14.29)

### 手順

1. **reaviutl.sln** を開きます
2. コンパイルするプロジェクト（**reaviutl**、**reaviutl_bridge32**）を選択します
3. **デバッグコンソール**が必要な場合は Debug、それ以外は Release でコンパイルします

CMake を使用してビルドする場合：

```powershell
cmake -B build64 -A x64
cmake --build build64 --config Release
```

## Linux（ネイティブ）

ReAviUtl は `pawin32` を使用して、x86_64 Linux 上で Wine なしのネイティブビルドが可能です。

### 必要環境

1. AVX2 対応 CPU を搭載した x86_64 Linux
2. GCC または Clang、CMake 3.16 以降、Ninja（または Make）、Python 3
3. ビルド済みの `pawin32`（GTK3、Vulkan、PulseAudio、`libpawin32.so`）

### 手順

```bash
cmake -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DPAWIN32_DIR=/path/to/pawin32
cmake --build build-linux
```

`.aul` 言語パック（`EnMod1_5.aul` など）をリソースに組み込む場合は `-DREAVIUTL_AUL_FILE` を指定してください：

```bash
cmake -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DPAWIN32_DIR=/path/to/pawin32 \
  -DREAVIUTL_AUL_FILE=/path/to/EnMod1_5.aul
cmake --build build-linux
```

`build-linux/reaviutl64` と同じフォルダーに `libpawin32.so` を配置し、ネイティブ Linux x86_64 版の `.auf` / `.aui` / `.auo` プラグインを `plugins/` フォルダーに配置してください。

## ダークモード（Linux）

[DarkenWindow（黒窓）](https://github.com/hebiiro/AviUtl-Plugin-DarkenWindow)は Windows のテーマ機能と描画フックに依存しているため、ネイティブ Linux 版では動作しません。Linux ユーザー向けの代替として、[pawin32-reaviutl](https://github.com/aviutl-translation-project/pawin32-reaviutl) が簡易的なダークモードを提供しています。DarkenWindow のスキンは読み込めません。

`-DPAWIN32_DIR` に `pawin32-reaviutl` を指定して ReAviUtl をビルドし、その `libpawin32.so` を `reaviutl64` と同じ場所にコピーして、同じフォルダーに `theme.conf` を作成してください。

```
theme=Adwaita:dark
dark=1
```

一部のアイコンやコントロールはまだ見づらい場合があります。すべての設定項目は [pawin32-reaviutl の README](https://github.com/aviutl-translation-project/pawin32-reaviutl#themes) を参照してください。
