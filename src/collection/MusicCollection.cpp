#include "collection.h"
#include "MusicDatabase.h"
#include "Scanner.h"

#include <memory>
#include <cassert>
#include <random>

MusicCollection::MusicCollection() {
    // We always begin with a read-only database connection.
    // We might need to make another connection later, if we need to build it from scratch.

    // TODO: Probably we just want to check for database existence?
    db = std::make_shared<MusicDatabase>();
}

bool MusicCollection::is_initialized() {
    return db->is_connected();
}

void scan_files_into_new_database() {
    WritableMusicDatabase wdb;
    assert(wdb.is_connected());
    scan_mcotp(&wdb);
}

void MusicCollection::initialize() {
    assert(!db->is_connected());

    scan_files_into_new_database();

    // Now, we have a database to connect to, so swap in a new connection
    db = std::make_shared<ReadOnlyMusicDatabase>();
    assert(db->is_connected());
}

namespace {
    std::random_device rd;  // a seed source for the random number engine
    std::mt19937 gen(rd());
}

int random_integer(int smallest, int largest) {
    std::uniform_int_distribution<int> dist{0, largest+1};
    return smallest + dist(gen);
}


SongInfo dbToInfo(std::shared_ptr<MusicDatabase> db, const DBSong& dbSong) {
    SongInfo songInfo;
    auto dbBand = db->get_band(dbSong.bandId);

    songInfo.name = dbSong.name;
    songInfo.id = dbSong.id;
    songInfo.uri = "file://"_us + dbSong.path;
    songInfo.bandName = dbBand.name;
    songInfo.bandId = dbSong.bandId;
    songInfo.year = dbSong.year;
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
            dbSong = db->get_random_song_for_album(db->get_random_album().id);
            break;
        case 2:
            // 25% chance of choosing by band
            dbSong = db->get_random_song_for_band(db->get_random_band().id);
            break;
        default:
            // 50% chance of choosing from entire collection
            dbSong = db->get_random_song_from_entire_database();
    }

    return dbToInfo(db, dbSong);
}


SongInfo MusicCollection::get_random_song_for_band(int bandId) {
    return dbToInfo(db, db->get_random_song_for_band(bandId));
}

SongInfo MusicCollection::get_random_song_for_album(int albumId) {
    return dbToInfo(db, db->get_random_song_for_album(albumId));
}

SongInfo MusicCollection::get_random_song_for_year(int year) {
    return dbToInfo(db, db->get_random_song_for_year(year));
}

std::vector<SongInfo> MusicCollection::get_ordered_songs_for_album(int albumId) {
    std::vector<SongInfo> songs;
    for (auto s: db->get_ordered_songs_for_album(albumId)) {
        songs.push_back(dbToInfo(db, s));
    }
    return songs;
}

std::vector<SongInfo> MusicCollection::get_ordered_songs_for_band(int bandId) {
    std::vector<SongInfo> songs;
    for (auto s: db->get_ordered_songs_for_band(bandId)) {
        songs.push_back(dbToInfo(db, s));
    }
    return songs;
}
