#include "frontend/dbus_server/server.h"
#include "frontend/turbo/turbo.h"
#include "main.h"

class DesktopAppConfig : public AppConfiguration {

    virtual std::vector<Component*> create_frontends(std::shared_ptr<AudioApi> audioApi, std::shared_ptr<CollectionApi> collectionApi) {
        return {
            new UIController(audioApi, collectionApi),
            new DBusServer(audioApi, collectionApi)
        };
    }
};

DesktopAppConfig desktopConfig;

AppConfiguration* GLOBAL_CONFIG = &desktopConfig;
