#pragma once

#include <memory>

class SongProvider {
    public:
        virtual std::string current_song() = 0;
        virtual void advance() = 0;
};

enum SongProviderType {
    DUMB,
    SHUFFLE
};

std::shared_ptr<SongProvider> lookup_song_provider(SongProviderType type);
