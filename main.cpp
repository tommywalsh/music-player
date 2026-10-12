#include "audio/audio.h"
#include "ui/ui.h"
#include "ipc/ipc.h"
#include "utils/utils.h"

#include <thread>

int main() {

    // Our main thread objects
    AudioController audioController;
    std::shared_ptr<AudioController::API> audioApi = audioController.get_api();

    UIController uiController(audioApi);

    IPCController ipcController(audioApi);
    std::shared_ptr<IPCController::API> ipcApi = ipcController.get_api();

    // Start each of our main threads
    std::thread audioThread {[&] {audioController.main_loop();}};
    std::thread uiThread {[&] {uiController.main_loop();}};
    std::thread ipcThread {[&] {ipcController.main_loop();}};

    // Wait until some thread decides to quit the app
    wait_for_global_quit();

    // Tell all of the threads to exit...
    audioApi->end_main_loop();
    ipcApi->end_main_loop();
    uiController.end_main_loop();

    // ...and then wait for them to do so.
    ipcThread.join();
    audioThread.join();
    uiThread.join();
}
