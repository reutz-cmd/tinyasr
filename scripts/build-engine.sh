#!/usr/bin/env bash
# Builds tinyasr (https://github.com/dkaraush/tinyasr) for Android arm64
# from latest main (API v10 / TZF7) and stages libtinyasr.a + FR/AR/EN models.
set -euo pipefail

REF="main"

root="$(cd "$(dirname "$0")/.." && pwd)"
src="$root/third_party/tinyasr"
out="$root/app/src/main/cpp/prebuilt/arm64-v8a"

if [ ! -d "$src/.git" ]; then
    mkdir -p "$src"
    git -C "$src" init -q
    git -C "$src" remote add origin https://github.com/dkaraush/tinyasr.git
fi
git -C "$src" fetch -q --depth 1 origin "$REF"
git -C "$src" checkout -q --detach FETCH_HEAD

rustup target add aarch64-linux-android
cargo build --manifest-path "$src/Cargo.toml" --release --features c-api --target aarch64-linux-android

mkdir -p "$out"
cp "$src/target/aarch64-linux-android/release/libtinyasr.a" "$out/libtinyasr.a"

# Model packs (uncompressed TZF7 + Silero VAD) for the "full" flavor (AR + FR + EN).
assets="$root/app/src/full/assets/models"
rm -rf "$assets"
mkdir -p "$assets"
gzip -dc "$src/models/ar.tzf.gz" > "$assets/ar.tzf"
gzip -dc "$src/models/fr-de.tzf.gz" > "$assets/fr-de.tzf"
gzip -dc "$src/models/en-es-it-pt.tzf.gz" > "$assets/en-es-it-pt.tzf"
gzip -dc "$src/models/silero_vad.onnx.gz" > "$assets/silero_vad.onnx"

echo "tinyasr $(git -C "$src" rev-parse --short HEAD) ready: $out/libtinyasr.a"
echo "models ready: $assets"
