#pragma once

#include "utils.h"
#include <memory>
#include <string>
#include <optional>
#include <vector>
#include <filesystem>

struct AlbumSongInfo {
    UnicodeString albumName;
    int albumId;
    int trackNumber;
};

struct SongInfo {
    UnicodeString name;
    int id;
    std::optional<AlbumSongInfo> albumInfo;
    std::optional<UnicodeString> year;
    UnicodeString bandName;
    int bandId;
    UnicodeString uri;
};

class MusicDatabase;

class MusicCollection {
    std::shared_ptr<MusicDatabase> db = nullptr;

    public:
        MusicCollection(const std::filesystem::path& dbFile);

        SongInfo get_random_song();
        SongInfo get_random_song_for_band(int bandId);
        SongInfo get_random_song_for_album(int albumId);
        SongInfo get_random_song_for_year(int year);
        std::vector<SongInfo> get_ordered_songs_for_album(int albumId);
        std::vector<SongInfo> get_ordered_songs_for_band(int bandId);

        /*
         * These two initialization-related methods are NOT thread-safe. They are meant to be run before any other
         * threads have the opportunity to interact with the collection.  For example:
         *
         * if (!myCollection.is_initialized() {
         *   myCollection.initialize();
         *   assert(myCollection.is_initialized());
         * }
         * start_other_threads();
         *
         */
        bool is_initialized();
        void initialize();
};
