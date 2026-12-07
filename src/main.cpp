#include "screens.hpp"
#include <filesystem>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

#ifdef __EMSCRIPTEN__
static void MainLoopCallback(void* arg) {
    static_cast<AppContext*>(arg)->UpdateAndDraw();
}
#endif

int main(int argc, char* argv[]) {
#ifndef __EMSCRIPTEN__
    // Nastavíme pracovní složku na adresář se spustitelným souborem, aby se vždy našla složka data/.
    if (argc > 0 && argv[0]) {
        std::error_code ec;
        auto exeDir = std::filesystem::path(argv[0]).parent_path();
        if (!exeDir.empty()) std::filesystem::current_path(exeDir, ec);
    }
#else
    (void)argc;
    (void)argv;
#endif

    AppContext app;
    app.Init();

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(MainLoopCallback, &app, 0, 1);
#else
    while (!WindowShouldClose() && !app.shouldExit) {
        app.UpdateAndDraw();
    }
    app.Shutdown();
#endif

    return 0;
}
