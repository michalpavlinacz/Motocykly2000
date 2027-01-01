# build
source ~/emsdk/emsdk_env.sh
mkdir -p dist/web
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

  # run
  python3 -m http.server 8000 -d dist/web
