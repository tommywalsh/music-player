#include "IPC.h"

#include <thread>

void IPCController::main_loop() {

    audioApi.register_announcer(&receiver);

    // TODO: Actually hook up to a UI framework and run its main loop
    audioApi.change_mode("from IPC");
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    audioApi.toggle_play_pause();
    std::this_thread::sleep_for(std::chrono::milliseconds(700));

    audioApi.unregister_announcer(&receiver);

}
