#include "database.h"

#include "Queries.h"

#include "sqlite3.h"

#include <memory>
#include <vector>
#include <cassert>


Database::Database(const std::filesystem::path& file) {

    // Set up flags appropriately for our use case:
    //    1) We never want to modify the database, so open it in read-only mode
    //    2) Our queries might come from any thread, but they are all fast to execute
    //       So we open with full mutex support, which allows us to reshare SQLite objects across threads.
    int flags = SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX;
    auto result = sqlite3_open_v2(file.string().c_str(), &cx, flags, nullptr);
    opened = (result == SQLITE_OK);
}

Database::~Database() {
    sqlite3_close(cx);
}

bool Database::is_connected() {
    return opened;
}


class MusicDatabaseImpl {
    public:
        VersionQuery versionQuery;

        BandQuery bandQuery;
        AllBandQuery allBandQuery;
        LocationBandQuery locationBandQuery;
        RandomBandQuery randomBandQuery;
        BandPrefixQuery bandPrefixQuery;
        BandWithPrefixQuery bandWithPrefixQuery;

        AlbumQuery albumQuery;
        RandomAlbumQuery randomAlbumQuery;
        AlbumsForBandQuery albumsForBandQuery;

        SongQuery songQuery;
        RandomSongsQuery randomSongsQuery;
        RandomSongsForBandQuery randomSongsForBandQuery;
        RandomSongForAlbumQuery randomSongForAlbumQuery;
        RandomSongForYearQuery randomSongForYearQuery;
        RandomSongForLocationQuery randomSongForLocationQuery;
        OrderedSongsForAlbumQuery orderedSongsForAlbumQuery;
        OrderedSongsForBandQuery orderedSongsForBandQuery;
        LooseSongsForBandQuery looseSongsForBandQuery;

        LocationQuery locationQuery;
        BandLocationQuery bandLocationQuery;
        RootLocationQuery rootLocationQuery;
        ChildLocationQuery childLocationQuery;

        LonelyLocationQuery lonelyLocationQuery;

        AllYearQuery allYearQuery;
        BandYearQuery bandYearQuery;

        std::vector<BaseQuery*> allQueries;

        MusicDatabaseImpl(sqlite3* cx) {

            allQueries.push_back(&versionQuery);

            allQueries.push_back(&bandQuery);
            allQueries.push_back(&allBandQuery);
            allQueries.push_back(&locationBandQuery);
            allQueries.push_back(&randomBandQuery);
            allQueries.push_back(&bandPrefixQuery);
            allQueries.push_back(&bandWithPrefixQuery);

            allQueries.push_back(&albumQuery);
            allQueries.push_back(&randomAlbumQuery);
            allQueries.push_back(&albumsForBandQuery);

            allQueries.push_back(&songQuery);
            allQueries.push_back(&randomSongsQuery);
            allQueries.push_back(&randomSongsForBandQuery);
            allQueries.push_back(&randomSongForAlbumQuery);
            allQueries.push_back(&randomSongForYearQuery);
            allQueries.push_back(&randomSongForLocationQuery);
            allQueries.push_back(&orderedSongsForAlbumQuery);
            allQueries.push_back(&orderedSongsForBandQuery);
            allQueries.push_back(&looseSongsForBandQuery);

            allQueries.push_back(&locationQuery);
            allQueries.push_back(&bandLocationQuery);
            allQueries.push_back(&rootLocationQuery);
            allQueries.push_back(&childLocationQuery);

            allQueries.push_back(&lonelyLocationQuery);
            allQueries.push_back(&allYearQuery);
            allQueries.push_back(&bandYearQuery);

            for (auto q: allQueries) {
                q->prepare(cx);
            }
        }

        ~MusicDatabaseImpl() {
            for (auto q: allQueries) {
                q->finalize();
            }
        }
};

namespace {
const DBVersion EXPECTED_VERSION = DBVersion(1, 0, 0);
}

MusicDatabase::MusicDatabase(const std::filesystem::path& file): Database(file) {
    if (is_connected()) {
        impl = std::make_unique<MusicDatabaseImpl>(cx);
        auto version = impl->versionQuery.run();

        /*
         * MCotP databases use "semantic versioning", which means:
         *   'major' tracks incompatible changes
         *   'minor' tracks backwards-compatible changes
         *   'patch' tracks API-neutral changes (usually bugfixes)
         */
        valid = (version.major == EXPECTED_VERSION.major) &&
            (version.minor >= EXPECTED_VERSION.minor);
    }
}

MusicDatabase::~MusicDatabase() {
    // unique_ptr requires a non-inline destructor when used with incomplete types
    // but we don't actually have anything to do here
}

DBBand MusicDatabase::get_band(int bandId) {
    return impl->bandQuery.run(bandId)[0];
}

std::vector<UnicodeString> MusicDatabase::get_band_prefixes() {
    return impl->bandPrefixQuery.run();
}

std::vector<DBBand> MusicDatabase::get_all_bands() {
    return impl->allBandQuery.run();
}

std::vector<DBBand> MusicDatabase::get_bands_for_location(int locationId) {
    return impl->locationBandQuery.run(locationId);
}

std::vector<DBBand> MusicDatabase::get_bands_with_prefix(const UnicodeString& prefix) {
    return impl->bandWithPrefixQuery.run(prefix);
}

DBAlbum MusicDatabase::get_album(int albumId) {
    return impl->albumQuery.run(albumId)[0];
}

DBAlbum MusicDatabase::get_random_album() {
    return impl->randomAlbumQuery.run()[0];
}

std::vector<DBAlbum> MusicDatabase::get_albums_for_band(int bandId) {
    return impl->albumsForBandQuery.run(bandId);
}


DBBand MusicDatabase::get_random_band() {
    return impl->randomBandQuery.run()[0];
}

DBSong MusicDatabase::get_song(int songId) {
    return impl->songQuery.run(songId)[0];
}

DBSong MusicDatabase::get_random_song_from_entire_database() {
    return impl->randomSongsQuery.run(1)[0];
}

std::vector<DBSong> MusicDatabase::get_random_songs_from_entire_database(int maxSongCount) {
    return impl->randomSongsQuery.run(maxSongCount);
}


DBSong MusicDatabase::get_random_song_for_band(int bandId) {
    return impl->randomSongsForBandQuery.run(bandId, 1)[0];
}

std::vector<DBSong> MusicDatabase::get_random_songs_for_band(int bandId, int maxSongCount) {
    return impl->randomSongsForBandQuery.run(bandId, maxSongCount);
}


std::vector<DBSong> MusicDatabase::get_loose_songs_for_band(int bandId) {
    return impl->looseSongsForBandQuery.run(bandId);
}


DBSong MusicDatabase::get_random_song_for_album(int albumId) {
    return impl->randomSongForAlbumQuery.run(albumId)[0];
}

DBSong MusicDatabase::get_random_song_for_year(int yearId) {
    auto yearStr = UnicodeString::from_utf8_string(std::to_string(yearId));
    return impl->randomSongForYearQuery.run(yearStr)[0];
}

DBSong MusicDatabase::get_random_song_for_location(int locationId) {
    return impl->randomSongForLocationQuery.run(locationId)[0];
}

std::vector<DBSong> MusicDatabase::get_ordered_songs_for_album(int albumId) {
    return impl->orderedSongsForAlbumQuery.run(albumId);
}

std::vector<DBSong> MusicDatabase::get_ordered_songs_for_band(int bandId) {
    return impl->orderedSongsForBandQuery.run(bandId);
}

std::vector<DBLocation> MusicDatabase::get_lonely_locations(int maxBandCount) {
    return impl->lonelyLocationQuery.run(1);
}

std::vector<DBLocation> MusicDatabase::get_locations_for_band(int bandId) {
    return impl->bandLocationQuery.run(bandId);
}

DBLocation MusicDatabase::get_location(int locationId) {
    return impl->locationQuery.run(locationId)[0];
}

std::vector<DBLocation> MusicDatabase::get_root_locations() {
    return impl->rootLocationQuery.run();
}

std::vector<DBLocation> MusicDatabase::get_child_locations(int parentId) {
    return impl->childLocationQuery.run(parentId);
}


std::vector<int> MusicDatabase::get_all_years() {
    return impl->allYearQuery.run();
}

std::vector<int> MusicDatabase::get_years_for_band(int bandId) {
    return impl->bandYearQuery.run(bandId);
}
