<div align="center">

# tinyasr (TZF7 · AR / FR / EN / DE / ES / IT / PT)

**Offline, on-device speech recognition for Android — no account, no network, nothing uploaded.**

Live captions while you speak · transcribe any audio file · be the phone's dictation engine

<a href="https://github.com/reutz-cmd/tinyasr/actions/workflows/build.yml"><img src="https://github.com/reutz-cmd/tinyasr/actions/workflows/build.yml/badge.svg" alt="build"></a>
<a href="https://github.com/reutz-cmd/tinyasr/releases"><img src="https://img.shields.io/github/v/release/reutz-cmd/tinyasr?label=release" alt="release"></a>
<img src="https://img.shields.io/badge/platform-Android%2023%2B%20arm64-3DDC84" alt="platform">
<img src="https://img.shields.io/badge/engine-tinyasr%20v10%20(TZF7)-E91E63" alt="engine">
<img src="https://img.shields.io/badge/network-none-E53935" alt="network">

</div>

> **About this fork:** Updated from [`ampl0/tinyasr`](https://github.com/ampl0/tinyasr) to the latest [`dkaraush/tinyasr`](https://github.com/dkaraush/tinyasr) engine (**API v10 / TZF7**), with **Live real-time streaming fixed** and **7 languages** bundled out of the box (**Arabic MSA + 11 dialects, French, German, English, Spanish, Italian, and Portuguese**) from [`TelegramMessenger/TinyASR`](https://huggingface.co/TelegramMessenger/TinyASR). All APKs are built publicly via GitHub Actions with **zero `INTERNET` permission**.

## Download

Grab an APK from [Releases](https://github.com/reutz-cmd/tinyasr/releases):

| Build | Size | Models | For |
|---|---|---|---|
| `app-core-debug.apk` | ~0.5 MB | import your own (`TZF7`) | a small install, or any of the 75 TinyASR languages |
| `app-full-debug.apk` | ~94 MB | `ar` + `fr-de` + `en-es-it-pt` + `silero_vad.onnx` | ready out of the box (AR, FR, DE, EN, ES, IT, PT) |

*Android 6.0+ (API 23), **arm64-v8a**. Install, grant microphone permission when asked, and either use the bundled packs (`full`) or tap **Import models** (`core`) and pick uncompressed `*.tzf` files (TZF7) plus `silero_vad.onnx`. If upgrading from `ampl0/tinyasr`, uninstall the previous build first (different debug signing key).*

## What it does

| Feature | |
|---|---|
| ⚡ **Live captions** | Real-time streaming mode: committed words stay, the in-progress tail updates live as you speak. |
| 🎙️ **Record** | Capture a voice note, then transcribe it with the full-context pass (best punctuation). |
| 🎧 **Audio file** | Any file the phone decodes — m4a, mp3, ogg, wav, flac, 3gp… |
| 📤 **Share to tinyasr** | *Share* or *Open with* an `audio/*` file from any app and it transcribes immediately. |
| 🗣️ **Phone speech engine** | Registers an `android.speech.RecognitionService`: select it once and every keyboard, search box and app dictates offline through it. |
| 🔒 **Private by construction** | No `INTERNET` permission. Audio and text never leave the device. |
| 💾 **Portable results** | Copy, save a `.txt`, or share through the system sheet. |

## Screenshots

<!-- Add files to docs/screenshots/ and uncomment:
<p align="center">
  <img src="docs/screenshots/main.png" width="30%" alt="main screen" />
  <img src="docs/screenshots/live.png" width="30%" alt="live captions" />
</p>
-->

## Documentation

| Document | What's in it |
|---|---|
| [`docs/IDEA.md`](docs/IDEA.md) | The idea, the architecture, and the design decisions behind it |
| [`docs/FORENSIC.md`](docs/FORENSIC.md) | How Telegram's on-device transcription was reverse-engineered, step by step |
| [`docs/MODELS.md`](docs/MODELS.md) | Engine and pack reference: sizes, SHA-256, TZF container, architecture |
| [`docs/AGENT_GUIDE.md`](docs/AGENT_GUIDE.md) | Checklist to reproduce all of this on a future Telegram version |
| [`docs/LIVE_VERIFICATION.md`](docs/LIVE_VERIFICATION.md) | Local verification of streaming mode, and how to tell silence from a language mismatch |
| [`docs/download_models.py`](docs/download_models.py) | Fetch the packs from Telegram over MTProto |

## How it works

The recognizer is [`dkaraush/tinyasr`](https://github.com/dkaraush/tinyasr) — a
streaming **Zipformer RNN-T / TDT** model with a **Silero VAD** front end and an
end-of-turn head — built from source for Android and wrapped by a small JNI
bridge (`app/src/main/cpp/tinyasr_jni.c`):
