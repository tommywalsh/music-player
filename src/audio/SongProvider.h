#pragma once

#include "audio.h"
#include "collection.h"

#include <optional>
#include <memory>
#include <map>

class SongProvider {
    protected:
        std::shared_ptr<MusicCollection> collection;
    public:
        SongProvider(std::shared_ptr<MusicCollection> collection): collection(collection) {}
        virtual SongInfo current_song() = 0;
        virtual bool advance() = 0;
        virtual void set_minor_mode(MinorMode mode) {
            // by default, minor mode is not changeable
        }
        virtual ProviderMode get_play_mode() = 0;
};


class ProviderRepository {
    private:
        std::shared_ptr<MusicCollection> collection;
    public:
        ProviderRepository(std::shared_ptr<MusicCollection> collection) : collection(collection) {};

        std::shared_ptr<SongProvider> get_shuffle_provider(std::optional<int> initialSongId = std::nullopt);
        std::shared_ptr<SongProvider> get_band_provider(int bandId);
        std::shared_ptr<SongProvider> get_band_provider(int bandId, bool shuffle, std::optional<int> startSongId = std::nullopt);
        std::shared_ptr<SongProvider> get_album_provider(int albumId);
        std::shared_ptr<SongProvider> get_album_provider(int albumId, int startSongId);
        std::shared_ptr<SongProvider> get_album_provider(int albumId, int currentSongId, std::optional<int> requestedSongId);
        std::shared_ptr<SongProvider> get_year_provider(int year, std::optional<int> startSongId = std::nullopt);
        std::shared_ptr<SongProvider> get_location_provider(int locationId, std::optional<int> startSongId = std::nullopt);
        std::shared_ptr<SongProvider> get_single_song_provider(int songId);
};
