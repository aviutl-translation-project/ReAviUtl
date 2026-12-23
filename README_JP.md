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
  - [必要環境](#必要環境)
  - [手順](#手順)


# プラグイン

プラグインの対応は限定的です。ブリッジを用意しているため 32 ビットプラグインを実行できますが、動作させるには **x86 版の拡張編集（ExEdit）** が必要です。
そのため、64 ビットプラグインを使わない場合、パフォーマンスはオリジナルの AviUtl と同等か、それ以下になります。

> [!CAUTION]
> x64 版の ExEdit が登場したため、ブリッジは非推奨です。ブリッジに関する Issue は作成しないでください。

`.auf` および `.auo` プラグインは、`reaviutl.exe` と同じ場所にある `plugins/` フォルダー（または `reaviutl.exe` と同じフォルダー）に配置してください。

## プラグイン開発

準備中

## プラグインの移植

準備中

# ビルド

ReAviUtl をビルドするには、以下の必要環境を確認してください。

## 必要環境

1. Windows 10 または 11 を搭載したコンピューター
2. [Git for Windows](https://git-scm.com/install/windows)
3. Visual Studio 2019（以降）、「C++ によるデスクトップ開発」ワークロードと MSVC Build Tools v142 (v14.29)

## 手順

1. **reaviutl.sln** を開きます
2. コンパイルするプロジェクト（**reaviutl**、**reaviutl_bridge32**）を選択します
3. **デバッグコンソール**が必要な場合は Debug、それ以外は Release でコンパイルします
