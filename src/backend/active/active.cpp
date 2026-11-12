
#include "active.h"
#include "audio/audio.h"
#include "collection/collection.h"
#include <stdexcept>


class ActiveBackendImpl {
    public:
        std::shared_ptr<MusicCollection> musicCollection;
        AudioController audioController;

        ActiveBackendImpl(const std::filesystem::path& dbFile):
            musicCollection(std::make_shared<MusicCollection>(dbFile)),
            audioController(musicCollection)
            {}
};

ActiveBackend::ActiveBackend(const std::filesystem::path& dbFile) :
    impl(std::make_unique<ActiveBackendImpl>(dbFile))
{
    if(!impl->musicCollection->is_initialized()) {
        throw std::invalid_argument(dbFile.string() + " is not a valid SQLite3 database file of the correct version");
    }
}

ActiveBackend::~ActiveBackend() = default;

void ActiveBackend::run_main_loop() {
    // Note that the collection object does not require its own loop
    impl->audioController.main_loop();
}

void ActiveBackend::request_quit_main_loop() {
    impl->audioController.end_main_loop();
}


std::shared_ptr<AudioApi> ActiveBackend::audio_api() {
    return impl->audioController.get_api();
}

std::shared_ptr<CollectionApi> ActiveBackend::collection_api() {
    return impl->musicCollection;
}
