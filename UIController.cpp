#include "UIController.h"

#include <thread>

void UIController::main_loop() {

    audioApi.register_announcer(&receiver);

    // TODO: Actually hook up to a UI framework and run its main loop
    audioApi.toggle_play_pause();
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    audioApi.change_mode("from UI");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    audioApi.unregister_announcer(&receiver);

}
