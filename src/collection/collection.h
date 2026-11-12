#pragma once

#include "utils/utils.h"
#include <memory>
#include <optional>
#include <vector>
#include <filesystem>


const int FULL_COLLECTION_ID = 666;


// For Songs that are part of an album, this gives info about the album
struct AlbumSongInfo {
    PropValue album;
    std::optional<int> trackNumber;
    AlbumSongInfo(PropValue album, int trackNumber): album(album), trackNumber(trackNumber) {}
    AlbumSongInfo(int id, const UnicodeString& name, int trackNumber): album(PropValue(id, name)), trackNumber(trackNumber) {}
};

struct BandInfo {
    PropValue band;
    /*
     * Any band can have multiple locations (e.g. a band from Chicago is also a band from Illinois)
     * Those may all be looked up via a MusicCollection method.
     * For convenience, we choose one of these to serve as a "primary" location, to display by default.
     */
    std::optional<PropValue> primaryLocation;
};

struct SongInfo {
    PropValue song;
    BandInfo bandInfo;
    std::optional<AlbumSongInfo> albumInfo;
    std::optional<PropValue> year;

    // This URI can be used to get a handle to the actual audio file on disk
    UnicodeString uri;
};


class MusicCollectionImpl;
class MusicCollection {
    std::unique_ptr<MusicCollectionImpl> impl;
    public:
        MusicCollection(const std::filesystem::path& dbFile);
        ~MusicCollection();

        std::vector<UnicodeString> get_band_prefixes();
        std::vector<PropValue> get_bands_with_prefix(const UnicodeString& prefix);
        std::vector<PropValue> get_all_bands();
        std::vector<PropValue> get_bands_for_location(int locationId);
        PropValue get_random_band();

        SongInfo get_song(int songId);
        SongInfo get_random_song();
        SongInfo get_random_song_for_band(int bandId);
        SongInfo get_random_song_for_album(int albumId);
        SongInfo get_random_song_for_year(int year);
        SongInfo get_random_song_for_location(int locationId);
        std::vector<SongInfo> get_random_songs(int maxSongCount);
        std::vector<SongInfo> get_ordered_songs_for_album(int albumId);
        std::vector<SongInfo> get_ordered_songs_for_band(int bandId);
        std::vector<SongInfo> get_random_songs_for_band(int bandId, int maxSongCount);
        std::vector<SongInfo> get_loose_songs_for_band(int bandId);
        std::vector<PropValue> get_ordered_albums_for_band(int bandId);

        PropValue get_location_with_id(int locationId);
        std::vector<PropValue> get_locations_for_band(int bandId);
        std::vector<PropValue> get_root_locations();
        std::vector<PropValue> get_child_locations(int parentId);

        PropValue get_year(int yearId);
        std::vector<PropValue> get_all_years();
        std::vector<PropValue> get_years_for_band(int bandId);

        /*
         * The music collection will automatically initialize itself at construction.
         * This method can be used as a sanity check to make sure there were no problems.
         */
        bool is_initialized();
};
