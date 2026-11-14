#include "backend/dbus_client/dbus_client.h"
#include "frontend/turbo/turbo.h"
#include "main.h"

class ClientAppConfig : public AppConfiguration {

    Backend* create_backend(int argc, char** argv) override {
        return new DBusClient();
    }


    std::vector<Component*> create_frontends(std::shared_ptr<AudioApi> audioApi, std::shared_ptr<CollectionApi> collectionApi) override {
        return {
            new UIController(audioApi, collectionApi)
        };
    }
};

ClientAppConfig clientConfig;

AppConfiguration* GLOBAL_CONFIG = &clientConfig;
