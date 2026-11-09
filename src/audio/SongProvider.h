#pragma once

#include "audio.h"
#include "collection/collection.h"

#include <optional>
#include <memory>

class SongProvider {
    protected:
        std::shared_ptr<MusicCollection> collection;
    public:
        SongProvider(std::shared_ptr<MusicCollection> collection): collection(collection) {}
        virtual SongInfo current_song() = 0;
        virtual bool advance() = 0;


        virtual void set_selection(SelectionStrategy mode) {
            // by default, strategy is not changeable
        }

        // Start from "the beginning", whatever that might mean
        virtual void restart() {
            // by default, we do nothing
        }
        virtual ProviderMode get_play_mode() = 0;
};


class ProviderRepository {
    private:
        std::shared_ptr<MusicCollection> collection;
    public:
        ProviderRepository(std::shared_ptr<MusicCollection> collection) : collection(collection) {};

        std::shared_ptr<SongProvider> get_shuffle_provider(std::optional<int> initialSongId = std::nullopt);
        std::shared_ptr<SongProvider> get_band_provider(int bandId, bool shuffle = true, std::optional<int> startSongId = std::nullopt);
        std::shared_ptr<SongProvider> get_album_provider(int albumId, std::optional<int> startSongId = std::nullopt);
        std::shared_ptr<SongProvider> get_year_provider(int year, std::optional<int> startSongId = std::nullopt);
        std::shared_ptr<SongProvider> get_location_provider(int locationId, std::optional<int> startSongId = std::nullopt);
        std::shared_ptr<SongProvider> get_single_song_provider(int songId);
        std::shared_ptr<SongProvider> get_double_shot_provider(int previousSongId);
        std::shared_ptr<SongProvider> get_block_party_provider(int previousSongId);
};
