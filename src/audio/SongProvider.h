#pragma once

#include "audio.h"
#include "collection.h"

#include <memory>
#include <map>

class SongProvider {
    public:
        virtual SongInfo current_song() = 0;
        virtual bool advance() = 0;
        virtual void set_minor_mode(MinorMode mode) {
            // by default, minor mode is not changable
        }
        virtual PlayMode get_play_mode() = 0;
};


class ProviderRepository {
    private:
        MusicCollection& collection;
    public:
        ProviderRepository(MusicCollection& collection) : collection(collection) {};

        std::shared_ptr<SongProvider> get_shuffle_provider();
        std::shared_ptr<SongProvider> get_band_provider(int bandId);
        std::shared_ptr<SongProvider> get_album_provider(int albumId, int initialSongId);
        std::shared_ptr<SongProvider> get_year_provider(int year);
        std::shared_ptr<SongProvider> get_location_provider(int locationId);
        std::shared_ptr<SongProvider> get_single_song_provider(int songId);
};
