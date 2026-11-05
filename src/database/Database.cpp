#include "database.h"
#include "collection.h"

#include "Queries.h"

#include "sqlite3.h"

#include <memory>
#include <vector>
#include <cassert>

/*
 * Use "semantic" versioning when changing DB format.  mcotp-x.y.z.sqlite:
 *   - Change Z when making backwards-compatible behavior changes
 *       (e.g. adding an index to speed up certain queries)
 *   - Change Y when making backwards-compatible API changes
 *       (e.g. adding a new field to a table)
 *   - Change X when making incompatible changes
 *       (e.g. changing the name of an existing table)
 */
const char* DB_FILENAME="mcotp-0.2.0.sqlite";


Database::Database(const std::filesystem::path& file) {
    int flags = SQLITE_OPEN_READONLY;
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
        RandomBandQuery randomBandQuery;
        AlbumQuery albumQuery;
        RandomAlbumQuery randomAlbumQuery;
        AlbumsForBandQuery albumsForBandQuery;
        SongQuery songQuery;
        RandomSongQuery randomSongQuery;
        RandomSongForBandQuery randomSongForBandQuery;
        RandomSongForAlbumQuery randomSongForAlbumQuery;
        RandomSongForYearQuery randomSongForYearQuery;
        RandomSongForLocationQuery randomSongForLocationQuery;
        OrderedSongsForAlbumQuery orderedSongsForAlbumQuery;
        OrderedSongsForBandQuery orderedSongsForBandQuery;
        RootLocationQuery rootLocationQuery;
        ChildLocationQuery childLocationQuery;
        LonelyLocationQuery lonelyLocationQuery;
        BandLocationQuery bandLocationQuery;
        LocationFromIdQuery locationQuery;
        AllYearQuery allYearQuery;
        std::vector<SelectQuery*> allQueries;

        MusicDatabaseImpl(sqlite3* cx) {
            allQueries.push_back(&versionQuery);
            allQueries.push_back(&bandQuery);
            allQueries.push_back(&randomBandQuery);
            allQueries.push_back(&albumQuery);
            allQueries.push_back(&randomAlbumQuery);
            allQueries.push_back(&albumsForBandQuery);
            allQueries.push_back(&songQuery);
            allQueries.push_back(&randomSongQuery);
            allQueries.push_back(&randomSongForBandQuery);
            allQueries.push_back(&randomSongForAlbumQuery);
            allQueries.push_back(&randomSongForYearQuery);
            allQueries.push_back(&randomSongForLocationQuery);
            allQueries.push_back(&orderedSongsForAlbumQuery);
            allQueries.push_back(&orderedSongsForBandQuery);
            allQueries.push_back(&rootLocationQuery);
            allQueries.push_back(&childLocationQuery);
            allQueries.push_back(&lonelyLocationQuery);
            allQueries.push_back(&bandLocationQuery);
            allQueries.push_back(&locationQuery);
            allQueries.push_back(&allYearQuery);
            for (auto q: allQueries) {
                q->prepare(cx);
            }
        }

        ~MusicDatabaseImpl() {
            for (auto q: allQueries) {
                q->dispose();
            }
        }
};

MusicDatabase::MusicDatabase(const std::filesystem::path& file): Database(file) {
    if (is_connected()) {
        impl = std::make_unique<MusicDatabaseImpl>(cx);
        impl->versionQuery.run(cx);
        auto version = impl->versionQuery.get_version();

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
    impl->bandQuery.set_band(bandId);
    impl->bandQuery.run(cx);
    return impl->bandQuery.get_band();
}

DBAlbum MusicDatabase::get_album(int albumId) {
    impl->albumQuery.set_album(albumId);
    impl->albumQuery.run(cx);
    return impl->albumQuery.get_album();
}

DBAlbum MusicDatabase::get_random_album() {
    impl->randomAlbumQuery.run(cx);
    return impl->randomAlbumQuery.get_album();
}

std::vector<DBAlbum> MusicDatabase::get_albums_for_band(int bandId) {
    impl->albumsForBandQuery.set_band(bandId);
    impl->albumsForBandQuery.run(cx);
    return impl->albumsForBandQuery.get_albums();
}


DBBand MusicDatabase::get_random_band() {
    impl->randomBandQuery.run(cx);
    return impl->randomBandQuery.get_band();
}

DBSong MusicDatabase::get_song(int songId) {
    impl->songQuery.set_song_id(songId);
    impl->songQuery.run(cx);
    return impl->songQuery.get_song();
}

DBSong MusicDatabase::get_random_song_from_entire_database() {
    impl->randomSongQuery.run(cx);
    return impl->randomSongQuery.get_song();
}

DBSong MusicDatabase::get_random_song_for_band(int bandId) {
    impl->randomSongForBandQuery.set_band(bandId);
    impl->randomSongForBandQuery.run(cx);
    return impl->randomSongForBandQuery.get_song();
}

DBSong MusicDatabase::get_random_song_for_album(int albumId) {
    impl->randomSongForAlbumQuery.set_album(albumId);
    impl->randomSongForAlbumQuery.run(cx);
    return impl->randomSongForAlbumQuery.get_song();
}

DBSong MusicDatabase::get_random_song_for_year(int year) {
    impl->randomSongForYearQuery.set_year(year);
    impl->randomSongForYearQuery.run(cx);
    return impl->randomSongForYearQuery.get_song();
}

DBSong MusicDatabase::get_random_song_for_location(int locationId) {
    impl->randomSongForLocationQuery.set_location(locationId);
    impl->randomSongForLocationQuery.run(cx);
    return impl->randomSongForLocationQuery.get_song();
}

std::vector<DBSong> MusicDatabase::get_ordered_songs_for_album(int albumId) {
    impl->orderedSongsForAlbumQuery.set_album(albumId);
    impl->orderedSongsForAlbumQuery.run(cx);
    return impl->orderedSongsForAlbumQuery.get_songs();
}

std::vector<DBSong> MusicDatabase::get_ordered_songs_for_band(int bandId) {
    impl->orderedSongsForBandQuery.set_band(bandId);
    impl->orderedSongsForBandQuery.run(cx);
    return impl->orderedSongsForBandQuery.get_songs();
}

std::optional<int> MusicDatabase::get_root_location_id(std::string name) {
    impl->rootLocationQuery.set_name(name);
    impl->rootLocationQuery.run(cx);
    return impl->rootLocationQuery.get_id();
}

std::optional<int> MusicDatabase::get_child_location_id(std::string name, int parentId) {
    impl->childLocationQuery.set_params(name, parentId);
    impl->childLocationQuery.run(cx);
    return impl->childLocationQuery.get_id();
}

std::optional<int> MusicDatabase::get_location_id(std::string name, std::optional<int> parentId) {
    if (parentId) {
        return get_child_location_id(name, *parentId);
    } else {
        return get_root_location_id(name);
    }
}

std::set<int> MusicDatabase::get_lonely_location_ids() {
    impl->lonelyLocationQuery.run(cx);
    return impl->lonelyLocationQuery.get_ids();
}

std::vector<DBLocation> MusicDatabase::get_locations_for_band(int bandId) {
    impl->bandLocationQuery.set_band(bandId);
    impl->bandLocationQuery.run(cx);
    return impl->bandLocationQuery.get_locations();
}

DBLocation MusicDatabase::get_location(int locationId) {
    impl->locationQuery.set_id(locationId);
    impl->locationQuery.run(cx);
    return impl->locationQuery.get_location();
}

std::vector<UnicodeString> MusicDatabase::get_all_years() {
    impl->allYearQuery.run(cx);
    return impl->allYearQuery.get_years();
}
