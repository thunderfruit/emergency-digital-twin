#!/usr/bin/env bash
# Downloads and builds the local voice tools into external/ (not in git). Safe to run again.
# Needs: git, cmake, a C++ compiler, curl, python3 (3.14 or older), ollama.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p external/models

fetch() {  # url, destination: download to a temporary name so a cut download is not taken as done
    [ -s "$2" ] || { curl -fL --retry 5 -C - -o "$2.part" "$1" && mv "$2.part" "$2"; }
}

echo "== whisper.cpp (speech to text)"
[ -d external/whisper.cpp ] || git clone --depth 1 --branch v1.8.3 https://github.com/ggml-org/whisper.cpp external/whisper.cpp
cmake -S external/whisper.cpp -B external/whisper.cpp/build -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -DWHISPER_BUILD_TESTS=OFF >/dev/null
cmake --build external/whisper.cpp/build --target whisper-cli -j >/dev/null
fetch https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-small.bin external/models/ggml-small.bin

echo "== Piper (text to speech)"
python=$(command -v python3.14 || command -v python3)
[ -x external/venv/bin/piper ] || { "$python" -m venv external/venv && external/venv/bin/pip install -q piper-tts; }
voice=https://huggingface.co/rhasspy/piper-voices/resolve/main/es/es_MX/claude/high/es_MX-claude-high.onnx
fetch "$voice" external/models/voice_es.onnx
fetch "$voice.json" external/models/voice_es.onnx.json

echo "== Ollama model"
if ! curl -fs --max-time 2 http://127.0.0.1:11434/api/version >/dev/null; then
    # Vulkan off: on Intel Arc (Ollama 0.24) it produced garbage output.
    (OLLAMA_VULKAN=0 GGML_VK_VISIBLE_DEVICES=-1 nohup ollama serve >external/ollama.log 2>&1 &)
    sleep 3
fi
ollama pull qwen2.5:1.5b
echo "== done"
