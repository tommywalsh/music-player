#include "main.h"
#include "audio/audio.h"
#include "collection/collection.h"
#include "ui/ui.h"
#include "ipc/ipc.h"
#include "utils/utils.h"

#include <thread>
#include <cassert>
#include <filesystem>
#include <iostream>

std::filesystem::path get_and_verify_db_file(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Error: no music database supplied\n";
        std::cerr << "Usage:\n";
        std::cerr << "    " << argv[0] << " <db filename>\n";
        std::exit(-1);
    }

    std::filesystem::path dbFile{argv[1]};
    if (! std::filesystem::is_regular_file(dbFile)) {
        std::cerr << "Error: " << argv[1] << " does not exist, or is not a regular file\n";
        std::exit(-2);
    }
    return dbFile;
}


int main(int argc, char** argv) {
    auto dbFile = get_and_verify_db_file(argc, argv);

    std::shared_ptr<MusicCollection> collection = std::make_shared<MusicCollection>(dbFile);
    if(!collection->is_initialized()) {
        std::cerr << "Error: " << dbFile << " is not a valid SQLite3 database file of the correct version\n";
    }

    // Our main thread objects
    AudioController audioController;
    std::shared_ptr<AudioController::API> audioApi = audioController.get_api();

    UIController* uiController = GLOBAL_CONFIG->createUI(audioApi);

    IPCController ipcController(audioApi);
    std::shared_ptr<IPCController::API> ipcApi = ipcController.get_api();


    // Start each of our main threads
    std::thread audioThread {[&] {audioController.main_loop(collection);}};

    std::thread* uiThread = nullptr;
    if (uiController) {
        uiThread = new std::thread([&] {uiController->main_loop(collection);});
    }
    std::thread ipcThread {[&] {ipcController.main_loop();}};

    // Wait until some thread decides to quit the app
    wait_for_global_quit();

    // Tell all of the threads to exit...
    audioApi->end_main_loop();
    ipcApi->end_main_loop();
    if (uiController) {
        uiController->end_main_loop();
    }

    // ...and then wait for them to do so.
    ipcThread.join();
    audioThread.join();
    if (uiThread) {
        uiThread->join();
    }
}
