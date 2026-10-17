#include "audio/audio.h"
#include "collection/collection.h"
#include "ui/ui.h"
#include "ipc/ipc.h"
#include "utils/utils.h"

#include <thread>
#include <cassert>
int main() {

    // Our main thread objects
    AudioController audioController;
    std::shared_ptr<AudioController::API> audioApi = audioController.get_api();

    UIController uiController(audioApi);

    IPCController ipcController(audioApi);
    std::shared_ptr<IPCController::API> ipcApi = ipcController.get_api();

    // Before we begin, we should check to see if our database needs to be initialized
    // TODO: Maybe start UI thread with a "please wait for scan to complete" message?
    // Maybe even with a progress meter
    MusicCollection collection;
    if(!collection.is_initialized()) {
        log() << "Database is not initialized!\n";
        collection.initialize();
    }
    assert(collection.is_initialized());

    // Start each of our main threads
    std::thread audioThread {[&] {audioController.main_loop(collection);}};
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
