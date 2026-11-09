#include "main.h"

class ServerAppConfig : public AppConfiguration {
    UIController* createUI(std::shared_ptr<AudioController::API> api) override {
        return nullptr;
    }
};

ServerAppConfig serverConfig;

AppConfiguration* GLOBAL_CONFIG = &serverConfig;
