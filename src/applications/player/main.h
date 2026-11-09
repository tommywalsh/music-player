#pragma once

#include "audio/audio.h"
#include "ui/ui.h"

class AppConfiguration {
    public:
        virtual UIController* createUI(std::shared_ptr<AudioController::API> api) = 0;
};


extern AppConfiguration* GLOBAL_CONFIG;
