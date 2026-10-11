#include "AudioController.h"
#include "UIController.h"
#include "IPC.h"

#include <thread>

int main() {

    AudioController audioController;
    AudioControllerAPI& audioApi = audioController.get_api();

    UIController uiController(audioApi);

    IPCController ipcController(audioApi);
    IPCControllerAPI& ipcApi = ipcController.get_api();

    std::thread audioThread {[&] {audioController.main_loop();}};
    std::thread uiThread {[&] {uiController.main_loop();}};
    std::thread ipcThread {[&] {ipcController.main_loop();}};

    // Keep going until the UI thread decides to quit
    uiThread.join();

    // When the UI thread ends, we tell the other threads to end...
    audioApi.quit();
    ipcApi.request_quit();

    // ... and then wait for them to do so.
    ipcThread.join();
    audioThread.join();

}
