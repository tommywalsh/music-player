#pragma once


#include "backend/backend.h"
#include "common/common.h"

class AppConfiguration {
    public:
        virtual Backend* create_backend(int argc, char** argv) = 0;
        virtual std::vector<Component*> create_frontends(std::shared_ptr<AudioApi> audioApi, std::shared_ptr<CollectionApi> collectionApi) = 0;
};


extern AppConfiguration* GLOBAL_CONFIG;
