#include "main.h"
#include "backend/active/active.h"
#include "common/utils/utils.h"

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

    ActiveBackend backend(dbFile);
    std::shared_ptr<AudioApi> audioApi = backend.audio_api();
    std::shared_ptr<CollectionApi> collectionApi = backend.collection_api();

    auto frontends = GLOBAL_CONFIG->create_frontends(audioApi, collectionApi);


    // Start each of our main threads
    std::vector<std::thread> threads;
    threads.push_back(std::thread{[&] {backend.run_main_loop();}});
    for (auto frontend: frontends) {
        threads.push_back(std::thread{[&] {frontend->run_main_loop();}});
    }

    // Wait until some thread decides to quit the app
    wait_for_global_quit();

    // Tell all of the threads to exit...
    backend.request_quit_main_loop();
    for (auto frontend: frontends) {
        frontend->request_quit_main_loop();
    }

    // ...and then wait for them to do so.
    for (auto ti = threads.begin(); ti != threads.end(); ++ti) {
        ti->join();
    }
}
