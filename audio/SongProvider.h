#pragma once

#include "audio.h"
#include "collection/collection.h"

#include <memory>
#include <map>

class SongProvider {
    public:
        virtual SongInfo current_song() = 0;
        virtual void advance() = 0;
};

enum SongProviderType {
    DUMB,
    SHUFFLE
};

class ProviderRepository {
    private:
        std::map<SongProviderType, std::shared_ptr<SongProvider>> typeToProvider;
    public:
        ProviderRepository(MusicCollection& collection);
        std::shared_ptr<SongProvider> get_provider(SongProviderType type);
};

std::shared_ptr<SongProvider> lookup_song_provider(SongProviderType type);
