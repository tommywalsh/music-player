#include "database.h"
#include "collection.h"

#include <memory>
#include <cassert>
#include <random>
#include <set>
#include <map>
#include <algorithm>
#include <stack>

class MusicCollectionImpl {
    public:
        std::shared_ptr<MusicDatabase> db;
        std::set<int> lonelyLocations;
        MusicCollectionImpl(const std::filesystem::path& dbFile) : db(std::make_shared<MusicDatabase>(dbFile)) {
            lonelyLocations = db->get_lonely_location_ids();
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

std::vector<LocationInfo> get_location_trail_for_band(std::shared_ptr<MusicDatabase> db, int bandId, const std::set<int>& lonelyLocations) {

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


    // The MCotP database supports bands with more than one smallest location
    // (For example, "supergroups" where different band members are from different places)
    // However, we are restricting the app to only deal with one for the sake of simpler UIs.
    // So, we just choose whatever ID ended up first in our list and keep pushing parent IDs onto a stack until we
    // reach the last parent.
    std::stack<int> appLocationIds;
    if(!nonParentIds.empty()) {
        std::optional<int> locationId{*(nonParentIds.begin())};
        while (locationId) {
            appLocationIds.push(*locationId);
            auto loc = populatedLocations.find(*locationId)->second;
            locationId = loc.parentId;
        }
    }


    // Finally, construct the trail, starting with the LARGEST location
    std::vector<LocationInfo> appLocations;
    while (!appLocationIds.empty()) {
        auto locId = appLocationIds.top();
        auto dbLocation = populatedLocations.find(locId)->second;
        appLocations.push_back(LocationInfo(dbLocation.id, dbLocation.name));
        appLocationIds.pop();
    }

    return appLocations;
}

LocationInfo MusicCollection::get_location_with_id(int locationId) {
    auto dbLoc = impl->db->get_location(locationId);
    return LocationInfo(dbLoc.id, dbLoc.name);
}

SongInfo dbToInfo(std::shared_ptr<MusicDatabase> db, const DBSong& dbSong, const std::set<int>& lonelyLocations) {
    SongInfo songInfo;

    songInfo.name = dbSong.name;
    songInfo.id = dbSong.id;
    songInfo.uri = "file://"_us + dbSong.path;
    songInfo.bandId = dbSong.bandId;
    songInfo.year = dbSong.year;

    // Band-specific info
    auto dbBand = db->get_band(dbSong.bandId);
    songInfo.bandName = dbBand.name;
    songInfo.locationTrail = get_location_trail_for_band(db, dbSong.bandId, lonelyLocations);

    // Album-specific info
    if (dbSong.albumId) {
        auto dbAlbum = db->get_album(*dbSong.albumId);
        AlbumSongInfo albumInfo;
        albumInfo.albumName = dbAlbum.name;
        albumInfo.albumId = *dbSong.albumId;
        if (dbSong.trackIndex) {
            albumInfo.trackNumber = *dbSong.trackIndex;
        }
        songInfo.albumInfo = albumInfo;
    }
    return songInfo;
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
