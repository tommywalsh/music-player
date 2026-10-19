#pragma once

#include <memory>
#include <string>
#include <optional>

struct AlbumSongInfo {
    std::string albumName;
    int trackNumber;
};

struct SongInfo {
    std::string name;
    std::optional<AlbumSongInfo> albumInfo;
    std::optional<std::string> year;
    std::string bandName;
    std::string uri;
};

class MusicDatabase;

class MusicCollection {
    std::shared_ptr<MusicDatabase> db = nullptr;

    public:
        MusicCollection();

        // TODO: Maybe get random songS (plural) instead?
        SongInfo get_random_song();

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
