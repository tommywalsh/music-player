#pragma once

#include "utils.h"
#include <memory>
#include <string>
#include <optional>
#include <vector>
#include <filesystem>


struct AlbumSongInfo {
    PropValue album;
    std::optional<int> trackNumber;
    AlbumSongInfo(PropValue album, int trackNumber): album(album), trackNumber(trackNumber) {}
    AlbumSongInfo(int id, const UnicodeString& name, int trackNumber): album(PropValue(id, name)), trackNumber(trackNumber) {}
};

/*
 * The MCotP database will has nested locations. For example, consider The Motels, who hail from Berkely, California
 * The database will have separate location entries for USA, California, the Bay Area, and Berkeley.
 * Each of those locations is connected via parent links. (so Bay Area's parent is California, etc.)
 *
 * The Motels will be linked with ALL of those locations, because maybe you want to shuffle on "all California
 * bands" or "all Berkeley bands". Either way, you want The Motels to be included.
 *
 * Some of the complexity of the database entries is hidden from the rest of the app.  Instead, each SongInfo will
 * have a "location trail", which is just an ordered vector of locations (from largest to smallest geographically).
 */

struct SongInfo {
    PropValue song;
    std::optional<AlbumSongInfo> albumInfo;
    std::optional<PropValue> year;
    PropValue band;
    UnicodeString uri;
    std::optional<PropValue> primaryLocation;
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

        std::vector<PropValue> get_albums_for_band(int bandId);

        PropValue get_location_with_id(int locationId);
        std::vector<PropValue> get_locations_for_band(int bandId);
        std::vector<UnicodeString> get_all_years();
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
