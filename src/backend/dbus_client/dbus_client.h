#pragma once

#include "backend/backend.h"


class DBusClientImpl;

class DBusClient: public Backend {
    std::unique_ptr<DBusClientImpl> impl;
    public:
        DBusClient();
        ~DBusClient();

        std::shared_ptr<AudioApi> audio_api() override;
        std::shared_ptr<CollectionApi> collection_api() override;
        void run_main_loop() override;
        void request_quit_main_loop() override;
};
