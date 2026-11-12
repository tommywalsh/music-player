#include "frontend/dbus_server/server.h"

#include "main.h"

class ServerAppConfig : public AppConfiguration {

    virtual std::vector<Component*> create_frontends(std::shared_ptr<AudioApi> audioApi, std::shared_ptr<CollectionApi> collectionApi) {
        return {
            new DBusServer(audioApi, collectionApi)
        };
    }

};

ServerAppConfig serverConfig;

AppConfiguration* GLOBAL_CONFIG = &serverConfig;
