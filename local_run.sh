#!/usr/bin/env bash
set -euo pipefail

# Aktivace Emscriptenu
if [ -f "$HOME/emsdk/emsdk_env.sh" ]; then
  # shellcheck disable=SC1091
  source "$HOME/emsdk/emsdk_env.sh"
fi

# Pokud chybí webová knihovna Raylib (např. po vyčištění /tmp), stáhne se a přeloží.
if [ ! -f /tmp/raylib/src/libraylib.web.a ]; then
  echo "Raylib pro web nenalezen v /tmp/raylib — stahuji a překládám..."
  if [ ! -d /tmp/raylib ]; then
    git clone --depth 1 --branch 6.2 https://github.com/raysan5/raylib.git /tmp/raylib
  fi
  make -C /tmp/raylib/src PLATFORM=PLATFORM_WEB -j"$(nproc)"
fi

# Vždy čistý překlad do dist/web (aby se nikdy nespouštěl starý build)
rm -rf dist/web
mkdir -p dist/web

echo "Překládám Motocykly 2000 (WebAssembly)..."
em++ src/*.cpp \
  -o dist/web/index.html \
  -std=c++17 -O2 -Wall \
  -DPLATFORM_WEB \
  -I/tmp/raylib/src \
  /tmp/raylib/src/libraylib.web.a \
  -s USE_GLFW=3 \
  -s ALLOW_MEMORY_GROWTH=1 \
  --preload-file data@data \
  --shell-file web/shell.html

echo "Spouštím server na http://localhost:8000 ..."
python3 -m http.server 8000 -d dist/web
