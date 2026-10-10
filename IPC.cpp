#include "IPC.h"

#include <thread>

void IPCController::main_loop() {

    audioApi.register_announcer(&receiver);

    // TODO: Actually hook up to a UI framework and run its main loop
    audioApi.change_mode("mode 1");
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    audioApi.toggle_play_pause();
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    audioApi.change_mode("mode 2");
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    audioApi.change_mode("mode 3");
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    audioApi.change_mode("mode 4");
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    audioApi.change_mode("final mode");

    audioApi.unregister_announcer(&receiver);

}
