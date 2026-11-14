#include "backend/active/active.h"
#include "frontend/dbus_server/server.h"
#include "frontend/turbo/turbo.h"
#include "main.h"

#include <iostream>

namespace {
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

}

class DesktopAppConfig : public AppConfiguration {

    Backend* create_backend(int argc, char** argv) override {
        auto path = get_and_verify_db_file(argc, argv);
        return new ActiveBackend(path);
    }

    std::vector<Component*> create_frontends(std::shared_ptr<AudioApi> audioApi, std::shared_ptr<CollectionApi> collectionApi) override {
        return {
            new UIController(audioApi, collectionApi),
            new DBusServer(audioApi, collectionApi)
        };
    }
};

DesktopAppConfig desktopConfig;

AppConfiguration* GLOBAL_CONFIG = &desktopConfig;
