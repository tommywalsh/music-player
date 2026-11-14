#include "main.h"
#include "common/utils/utils.h"

#include <thread>
#include <cassert>

int main(int argc, char** argv) {

    auto backend = GLOBAL_CONFIG->create_backend(argc, argv);
    std::shared_ptr<AudioApi> audioApi = backend->audio_api();
    std::shared_ptr<CollectionApi> collectionApi = backend->collection_api();
    auto frontends = GLOBAL_CONFIG->create_frontends(audioApi, collectionApi);


    // Start each of our main threads
    std::vector<std::thread> threads;
    threads.push_back(std::thread{[&] {backend->run_main_loop();}});
    for (auto frontend: frontends) {
        threads.push_back(std::thread{[&] {frontend->run_main_loop();}});
    }

    // Wait until some thread decides to quit the app
    wait_for_global_quit();

    // Tell all of the threads to exit...
    backend->request_quit_main_loop();
    for (auto frontend: frontends) {
        frontend->request_quit_main_loop();
    }

    // ...and then wait for them to do so.
    for (auto ti = threads.begin(); ti != threads.end(); ++ti) {
        ti->join();
    }
}
