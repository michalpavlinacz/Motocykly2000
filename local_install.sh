git clone https://github.com/emscripten-core/emsdk.git ~/emsdk
cd ~/emsdk
./emsdk install latest
./emsdk activate latest
source ./emsdk_env.sh
git clone --depth 1 --branch 6.2 https://github.com/raysan5/raylib.git /tmp/raylib
make -C /tmp/raylib/src PLATFORM=PLATFORM_WEB -j"$(nproc)"

#(V každém novém terminálu pak stačí znovu spustit source ~/emsdk/emsdk_env.sh.)