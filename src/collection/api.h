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

/*
 * The MCotP database will has nested locations. For example, consider The Motels, who hail from Berkely, California
 * The database will have separate location entries for USA, California, the Bay Area, and Berkeley.
 * Each of those locations is connect via parent links. (so Bay Area's parent is California, etc.)
 *
 * The Motels will be linked with ALL of those locations, because maybe you want to shuffle on "all California
 * bands" or "all Berkeley bands". Either way, you want The Motels to be included.
 *
 * Some of the complexity of the database entries is hidden from the rest of the app.  Instead, each SongInfo will
 * have a "location trail", which is just an ordered vector of LocationInfo (from largest to smallest geographically).
 * Each LocationInfo just has a name and an ID, which is all the rest of the app needs to know about.
 */
struct LocationInfo {
    int id;
    UnicodeString name;
    LocationInfo(int id, const UnicodeString& name): id(id), name(name) {}
    LocationInfo() = default;
};

struct SongInfo {
    UnicodeString name;
    int id;
    std::optional<AlbumSongInfo> albumInfo;
    std::optional<UnicodeString> year;
    UnicodeString bandName;
    int bandId;
    UnicodeString uri;
    std::vector<std::vector<LocationInfo>> locationTrails;
};


class MusicCollectionImpl;
class MusicCollection {
    std::unique_ptr<MusicCollectionImpl> impl;
    public:
        MusicCollection(const std::filesystem::path& dbFile);
        ~MusicCollection();

        SongInfo get_song(int songId);
        SongInfo get_random_song();
        SongInfo get_random_song_for_band(int bandId);
        SongInfo get_random_song_for_album(int albumId);
        SongInfo get_random_song_for_year(int year);
        SongInfo get_random_song_for_location(int locationId);
        std::vector<SongInfo> get_ordered_songs_for_album(int albumId);
        std::vector<SongInfo> get_ordered_songs_for_band(int bandId);

        LocationInfo get_location_with_id(int locationId);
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
