#pragma once

#include "../backend.h"

#include <filesystem>

class ActiveBackendImpl;

class ActiveBackend: public Backend {
        std::unique_ptr<ActiveBackendImpl> impl;

    public:
        ActiveBackend(const std::filesystem::path& dbFile);
        ~ActiveBackend();

        std::shared_ptr<AudioApi> audio_api() override;
        std::shared_ptr<CollectionApi> collection_api() override;

        void run_main_loop() override;
        void request_quit_main_loop() override;
};
