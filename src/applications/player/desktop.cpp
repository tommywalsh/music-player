#include "main.h"

class DesktopAppConfig : public AppConfiguration {
    UIController* createUI(std::shared_ptr<AudioController::API> api) override {
        return new UIController(api);
    }
};

DesktopAppConfig desktopConfig;

AppConfiguration* GLOBAL_CONFIG = &desktopConfig;
