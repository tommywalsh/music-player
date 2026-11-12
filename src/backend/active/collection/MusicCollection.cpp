#include "database/database.h"
#include "collection.h"

#include <memory>
#include <cassert>
#include <random>
#include <set>
#include <map>
#include <algorithm>
#include <stack>


PropValue yearPV(int yearId) {
    return PropValue(yearId, UnicodeString::from_utf8_string(std::to_string(yearId)));
}

std::optional<PropValue> yearPV(const std::optional<int>& yearId) {
    if (yearId) {
        return yearPV(*yearId);
    } else {
        return std::nullopt;
    }
}

std::vector<PropValue> yearPV(const std::vector<int>& yearIds) {
    std::vector<PropValue> pvs;
    for (auto yearId: yearIds) {
        pvs.push_back(yearPV(yearId));
    }
    return pvs;
}



class MusicCollectionImpl {
    public:
        std::shared_ptr<MusicDatabase> db;

        // Caches of query global query results that we only need to do once
        std::set<int> lonelyLocations;
        std::vector<PropValue> years;

        MusicCollectionImpl(const std::filesystem::path& dbFile) : db(std::make_shared<MusicDatabase>(dbFile)) {
            for (auto loc: db->get_lonely_locations(1)) {
                lonelyLocations.insert(loc.id);
            }

            for (auto yearId: db->get_all_years()) {
                years.push_back(yearPV(yearId));
            }
        }

        std::vector<DBLocation> filter_lonelies(const std::vector<DBLocation>& allLocations) {
            std::vector<DBLocation> populated;
            for (auto loc: allLocations) {
                if (!lonelyLocations.contains(loc.id)) {
                    populated.push_back(loc);
                }
            }
            return populated;
        }
};

MusicCollection::MusicCollection(const std::filesystem::path& dbFile) : impl(std::make_unique<MusicCollectionImpl>(dbFile)) {
}

MusicCollection::~MusicCollection() {}

bool MusicCollection::is_initialized() {
    return impl->db->is_connected() && impl->db->is_valid();
}

namespace {
    std::random_device rd;  // a seed source for the random number engine
    std::mt19937 gen(rd());
}

int random_integer(int smallest, int largest) {
    std::uniform_int_distribution<int> dist{0, largest+1};
    return smallest + dist(gen);
}

template<typename T>
std::set<T> set_diff(const std::set<T>& bigSet, const std::set<T>& littleSet) {
    std::set<T> diffSet;
    std::set_difference(bigSet.begin(), bigSet.end(),
        littleSet.begin(), littleSet.end(),
        std::inserter(diffSet, diffSet.begin()));
    return diffSet;
}



std::vector<std::vector<PropValue>> get_location_trails_for_band(std::shared_ptr<MusicDatabase> db, int bandId, const std::set<int>& lonelyLocations) {

    // First, get all of the raw locations from the database
    auto locs = db->get_locations_for_band(bandId);

    // We want to filter out "lonely" locations (places with only one band).
    std::map<int, DBLocation> populatedLocations;
    std::set<int> populatedLocationIds;
    for (auto loc: locs) {
        if (!lonelyLocations.contains(loc.id)) {
            populatedLocations.insert({loc.id, loc});
            populatedLocationIds.insert(loc.id);
        }
    }

    // We want to find the smallest geographical unit, which will be the end of our trail.
    // That means finding a location that is NOT a parent of another location,
    // which means first finding all locations that ARE parents...
    std::set<int> parentIds;
    for (auto locId : populatedLocationIds) {
        auto loc = populatedLocations.find(locId)->second;
        if (loc.parentId) {
            parentIds.insert(*(loc.parentId));
        }
    }

    // The non-parents are, of course, the locations that are not in the parent list
    auto nonParentIds = set_diff(populatedLocationIds, parentIds);


    // We have to work backwards from non-parents, so we use a stack...
    std::vector<std::stack<int>> trailIdStacks;
    for (auto leafId: nonParentIds) {
        std::stack<int> thisTrailIds;
        std::optional<int> id(leafId);
        while (id) {
            thisTrailIds.push(*id);
            id = populatedLocations.find(*id)->second.parentId;
        }
        trailIdStacks.push_back(thisTrailIds);
    }

    // ... which lets us work forwards again as we construct locations to put into trails
    std::vector<std::vector<PropValue>> locationTrails;
    for (auto idStack: trailIdStacks) {
        std::vector<PropValue> trail;
        while (!idStack.empty()) {
            auto id = idStack.top();
            idStack.pop();
            auto loc = populatedLocations.find(id)->second;
            trail.push_back(PropValue(loc.id, loc.name));
        }
        locationTrails.push_back(trail);
    }

    return locationTrails;
}

PropValue MusicCollection::get_location_with_id(int locationId) {
    auto dbLoc = impl->db->get_location(locationId);
    return PropValue(dbLoc.id, dbLoc.name);
}

SongInfo dbToInfo(std::shared_ptr<MusicDatabase> db, const DBSong& dbSong, const std::set<int>& lonelyLocations) {
    SongInfo songInfo;

    songInfo.song = PropValue(dbSong.id, dbSong.name);
    songInfo.uri = "file://"_us + dbSong.path;
    songInfo.year = yearPV(dbSong.year);

    // Band-specific info
    auto dbBand = db->get_band(dbSong.bandId);
    songInfo.bandInfo.band = PropValue(dbSong.bandId, dbBand.name);

    // Figure out the band's "primary" location
    auto trails = get_location_trails_for_band(db, dbSong.bandId, lonelyLocations);
    for (auto trail: trails) {
        if (!trail.empty()) {
            songInfo.bandInfo.primaryLocation = trail.back();
            break;
        }
    }

    // Album-specific info
    if (dbSong.albumId) {
        auto dbAlbum = db->get_album(*dbSong.albumId);
        songInfo.albumInfo = AlbumSongInfo(dbAlbum.id, dbAlbum.name, *dbSong.trackIndex);
    }
    return songInfo;
}


SongInfo MusicCollection::get_song(int songId) {
    return dbToInfo(impl->db, impl->db->get_song(songId), impl->lonelyLocations);
}

SongInfo MusicCollection::get_random_song() {
    DBSong dbSong;
    switch (random_integer(0,3)) {
        case 1:
            // 25% chance of choosing by album
            dbSong = impl->db->get_random_song_for_album(impl->db->get_random_album().id);
            break;
        case 2:
            // 25% chance of choosing by band
            dbSong = impl->db->get_random_song_for_band(impl->db->get_random_band().id);
            break;
        default:
            // 50% chance of choosing from entire collection
            dbSong = impl->db->get_random_song_from_entire_database();
    }

    return dbToInfo(impl->db, dbSong, impl->lonelyLocations);
}

std::vector<SongInfo> MusicCollection::get_random_songs(int maxSongCount) {
    std::vector<SongInfo> songs;
    for (auto s: impl->db->get_random_songs_from_entire_database(maxSongCount)) {
        songs.push_back(dbToInfo(impl->db, s, impl->lonelyLocations));
    }
    return songs;
}


SongInfo MusicCollection::get_random_song_for_band(int bandId) {
    return dbToInfo(impl->db, impl->db->get_random_song_for_band(bandId), impl->lonelyLocations);
}

SongInfo MusicCollection::get_random_song_for_album(int albumId) {
    return dbToInfo(impl->db, impl->db->get_random_song_for_album(albumId), impl->lonelyLocations);
}

SongInfo MusicCollection::get_random_song_for_year(int year) {
    return dbToInfo(impl->db, impl->db->get_random_song_for_year(year), impl->lonelyLocations);
}

SongInfo MusicCollection::get_random_song_for_location(int locationId) {
    return dbToInfo(impl->db, impl->db->get_random_song_for_location(locationId), impl->lonelyLocations);
}

std::vector<SongInfo> MusicCollection::get_random_songs_for_band(int bandId, int maxSongCount) {
    std::vector<SongInfo> songs;
    for (auto s: impl->db->get_random_songs_for_band(bandId, maxSongCount)) {
        songs.push_back(dbToInfo(impl->db, s, impl->lonelyLocations));
    }
    return songs;
}

std::vector<SongInfo> MusicCollection::get_ordered_songs_for_album(int albumId) {
    std::vector<SongInfo> songs;
    for (auto s: impl->db->get_ordered_songs_for_album(albumId)) {
        songs.push_back(dbToInfo(impl->db, s, impl->lonelyLocations));
    }
    return songs;
}

std::vector<SongInfo> MusicCollection::get_ordered_songs_for_band(int bandId) {
    std::vector<SongInfo> songs;
    for (auto s: impl->db->get_ordered_songs_for_band(bandId)) {
        songs.push_back(dbToInfo(impl->db, s, impl->lonelyLocations));
    }
    return songs;
}

std::vector<SongInfo> MusicCollection::get_loose_songs_for_band(int bandId) {
    std::vector<SongInfo> songs;
    for (auto s: impl->db->get_loose_songs_for_band(bandId)) {
        songs.push_back(dbToInfo(impl->db, s, impl->lonelyLocations));
    }
    return songs;
}

std::vector<PropValue> MusicCollection::get_ordered_albums_for_band(int bandId) {
    std::vector<PropValue> albums;
    for (auto dbAlbum : impl->db->get_albums_for_band(bandId)) {
        albums.push_back(PropValue(dbAlbum.id, dbAlbum.name));
    }
    return albums;
}

std::vector<PropValue> MusicCollection::get_locations_for_band(int bandId) {
    std::vector<PropValue> locations;
    for (auto dbLoc: impl->filter_lonelies(impl->db->get_locations_for_band(bandId))) {
        locations.push_back(PropValue(dbLoc.id, dbLoc.name));
    }
    return locations;
}

std::vector<PropValue> MusicCollection::get_root_locations() {
    std::vector<PropValue> locations;
    for (auto dbLoc: impl->filter_lonelies(impl->db->get_root_locations())) {
        locations.push_back(PropValue(dbLoc.id, dbLoc.name));
    }
    return locations;
}

std::vector<PropValue> MusicCollection::get_child_locations(int parentId) {
    std::vector<PropValue> locations;
    for (auto dbLoc: impl->filter_lonelies(impl->db->get_child_locations(parentId))) {
        locations.push_back(PropValue(dbLoc.id, dbLoc.name));
    }
    return locations;
}


PropValue MusicCollection::get_year(int yearId) {
    return yearPV(yearId);
}

std::vector<PropValue> MusicCollection::get_all_years() {
    return impl->years;
}

std::vector<PropValue> MusicCollection::get_years_for_band(int bandId) {
    return yearPV(impl->db->get_years_for_band(bandId));
}



std::vector<UnicodeString> MusicCollection::get_band_prefixes() {
    return impl->db->get_band_prefixes();
}

std::vector<PropValue> MusicCollection::get_all_bands() {
    std::vector<PropValue> bands;
    for (auto b: impl->db->get_all_bands()) {
        bands.push_back({b.id, b.name});
    }
    return bands;
}

std::vector<PropValue> MusicCollection::get_bands_for_location(int locationId) {
    std::vector<PropValue> bands;
    for (auto b: impl->db->get_bands_for_location(locationId)) {
        bands.push_back({b.id, b.name});
    }
    return bands;
}

std::vector<PropValue> MusicCollection::get_bands_with_prefix(const UnicodeString& prefix) {
    std::vector<PropValue> bands;
    for (auto b: impl->db->get_bands_with_prefix(prefix)) {
        bands.push_back({b.id, b.name});
    }
    return bands;
}

PropValue MusicCollection::get_random_band() {
    auto dbBand = impl->db->get_random_band();
    return PropValue(dbBand.id, dbBand.name);
}
