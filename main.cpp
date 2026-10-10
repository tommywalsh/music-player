#include "AudioController.h"
#include "UIController.h"
#include "IPC.h"

#include <thread>

int main() {

    AudioController audioController;
    AudioControllerAPI& audioApi = audioController.get_api();

    UIController uiController(audioApi);

    IPCController ipcController(audioApi);

    std::thread audioThread {[&] {audioController.main_loop();}};
    std::thread uiThread {[&] {uiController.main_loop();}};
    std::thread ipcThread {[&] {ipcController.main_loop();}};

    // Keep going until the UI thread decides to quit
    uiThread.join();

    // When the UI thread ends, we tell the other threads to end...
    audioApi.quit();
    // TODO: tell IPC to quit

    // ... and then wait for them to do so.
    ipcThread.join();
    audioThread.join();


}
