#include "SongProvider.h"
#include "audio.h"
#include "utils.h"
#include "collection.h"

#include <memory>
#include <string>
#include <vector>


class ShuffleProvider: public SongProvider {
    SongInfo currentSong;

    public:
        ShuffleProvider(std::shared_ptr<MusicCollection> collection, std::optional<int> initialSongId): SongProvider(collection) {
            if (initialSongId) {
                currentSong = collection->get_song(*initialSongId);
            } else {
                currentSong = collection->get_random_song();
            }
        }

        virtual SongInfo current_song() {
            return currentSong;
        }

        virtual bool advance() {
            currentSong = collection->get_random_song();
            return true;
        }

        virtual ProviderMode get_play_mode() {
            return ProviderMode(FULL, SHUFFLE, false, FULL_COLLECTION);
        }
};

class YearProvider: public SongProvider {
    SongInfo currentSong;
    PropValue year;

    public:
        YearProvider(std::shared_ptr<MusicCollection> collection, int yearId, std::optional<int> startSongId): SongProvider(collection), year(year) {
            year = collection->get_year(yearId);
            if (startSongId) {
                currentSong = collection->get_song(*startSongId);
            } else {
                currentSong = collection->get_random_song_for_year(year.id);
            }
        }

        virtual SongInfo current_song() {
            return currentSong;
        }

        virtual bool advance() {
            currentSong = collection->get_random_song_for_year(year.id);
            return true;
        }

        virtual ProviderMode get_play_mode() {
            return(ProviderMode(YEAR, SHUFFLE, false, year));
        }
};


class LocationProvider: public SongProvider {
    SongInfo currentSong;
    PropValue location;

    public:
        LocationProvider(std::shared_ptr<MusicCollection> collection, int locationId, std::optional<int> startSongId):
            SongProvider(collection),
            location(collection->get_location_with_id(locationId)) {
                if (startSongId) {
                    currentSong = collection->get_song(*startSongId);
                } else {
                    currentSong = collection->get_random_song_for_location(location.id);
                }
        }

        virtual SongInfo current_song() {
            return currentSong;
        }

        virtual bool advance() {
            currentSong = collection->get_random_song_for_location(location.id);
            return true;
        }

        virtual ProviderMode get_play_mode() {
            return(ProviderMode(LOCATION, SHUFFLE, false, location));
        }
};


class AlbumProvider: public SongProvider {
    std::vector<SongInfo> albumSongs;
    SongInfo currentSong;
    int initialSongIx;
    int currentSongIx;

    public:

        AlbumProvider(std::shared_ptr<MusicCollection> collection, int albumId): SongProvider(collection) {
            albumSongs = collection->get_ordered_songs_for_album(albumId);
            initialSongIx = currentSongIx = 0;
        }

        AlbumProvider(std::shared_ptr<MusicCollection> collection, int albumId, int startSongId): SongProvider(collection) {
            albumSongs = collection->get_ordered_songs_for_album(albumId);
            auto indexFound = 0; // Start at the beginning if we don't find the song
            auto thisIndex = 0;
            for (auto song: albumSongs) {
                if (song.song.id == startSongId) {
                    indexFound = thisIndex;
                    break;
                }
                ++thisIndex;
            }

            initialSongIx = currentSongIx = indexFound;
        }

        AlbumProvider(std::shared_ptr<MusicCollection> collection, int albumId, int currentSongId, std::optional<int> requestedFirstSongId): SongProvider(collection) {
            albumSongs = collection->get_ordered_songs_for_album(albumId);

            // By default, we look for the currently-playing song...
            int searchId = requestedFirstSongId.has_value() ? *requestedFirstSongId : currentSongId;

            std::optional<int> foundIndex = std::nullopt;
            int thisIndex = 0;
            for (auto albumSong: albumSongs) {
                if (albumSong.song.id == searchId) {
                    foundIndex = thisIndex;
                    break;
                }
                ++thisIndex;
            }

            if (foundIndex.has_value()) {
                if (currentSongId == albumSongs[*foundIndex].song.id) {
                    // The search song is already playing, so this iterator will not provide that song.
                    // Instead, we "advance" to the next song.
                    initialSongIx = *foundIndex;
                    currentSongIx = (initialSongIx + 1) % albumSongs.size();
                } else {
                    initialSongIx = currentSongIx = *foundIndex;
                }
            } else {
                initialSongIx = currentSongIx = 0;
            }
        }

        virtual SongInfo current_song() {
            return albumSongs[currentSongIx];
        }

        virtual bool advance() {
            ++currentSongIx;
            currentSongIx = currentSongIx % albumSongs.size();
            if (currentSongIx == initialSongIx) return false;
            return true;
        }

        virtual ProviderMode get_play_mode() {
            return(ProviderMode(ALBUM, SEQUENTIAL, false, current_song().albumInfo->album));
        }
};

class BandShuffleProvider : public SongProvider  {
    SongInfo currentSong;
    int bandId;

    public:
        BandShuffleProvider(std::shared_ptr<MusicCollection> collection, int bandId, std::optional<int> startSongId = std::nullopt): SongProvider(collection), bandId(bandId) {
            if (startSongId) {
                currentSong = collection->get_song(*startSongId);
            } else {
                currentSong = collection->get_random_song_for_band(bandId);
            }
        }

        virtual SongInfo current_song() {
            return currentSong;
        }

        virtual bool advance() {
            currentSong = collection->get_random_song_for_band(bandId);
            return true;
        }

        virtual ProviderMode get_play_mode() {
            return(ProviderMode(BAND, SHUFFLE, false, currentSong.bandInfo.band));
        }
};

class BandSequentialProvider : public SongProvider {
    std::vector<SongInfo> bandSongs;
    int bandId;
    int initialSongIx;
    int currentSongIx;

    public:
        BandSequentialProvider(std::shared_ptr<MusicCollection> collection, int bandId, std::optional<int> initialSongId = std::nullopt): SongProvider(collection), bandId(bandId) {
            bandSongs = collection->get_ordered_songs_for_band(bandId);
            initialSongIx = currentSongIx = 0;
            if (initialSongId) {
                int thisIndex = 0;
                for (auto song: bandSongs) {
                    if (song.song.id == *initialSongId) {
                        initialSongIx = currentSongIx = thisIndex;
                        break;
                    }
                    ++thisIndex;
                }
            }
        }

        virtual SongInfo current_song() {
            return bandSongs[currentSongIx];
        }

        virtual bool advance() {
            ++currentSongIx;
            if (currentSongIx == initialSongIx) return false;
            currentSongIx = currentSongIx % bandSongs.size();
            return true;
        }

        virtual ProviderMode get_play_mode() {
            return(ProviderMode(BAND, SEQUENTIAL, false, bandSongs[currentSongIx].bandInfo.band));
        }
};

class BandProvider: public SongProvider {
    std::shared_ptr<SongProvider> wrappedProvider;

    public:
        BandProvider(std::shared_ptr<MusicCollection> collection, int bandId): SongProvider(collection) {
            wrappedProvider = std::make_shared<BandShuffleProvider>(collection, bandId);
        }

        virtual SongInfo current_song() {
            return wrappedProvider->current_song();
        }

        virtual bool advance() {
            return wrappedProvider->advance();
        }

        virtual void set_minor_mode(MinorMode mode) {
            SongInfo song = wrappedProvider->current_song();
            if (mode == SHUFFLE) {
                wrappedProvider = std::make_shared<BandShuffleProvider>(collection, song.bandInfo.band.id);
            } else {
                wrappedProvider = std::make_shared<BandSequentialProvider>(collection, song.bandInfo.band.id, song.song.id);
            }
        }

        virtual ProviderMode get_play_mode() {
            auto mode = wrappedProvider->get_play_mode();
            mode.canChangeMinor = true;
            return mode;
        }
};

class SingleSongProvider: public SongProvider {
    SongInfo song;

    public:
        SingleSongProvider(std::shared_ptr<MusicCollection> collection, int songId) :
            SongProvider(collection)
        {
            song = collection->get_song(songId);
        }

        virtual SongInfo current_song() {
            return song;
        }

        virtual bool advance() {
            return true;
        }

        virtual ProviderMode get_play_mode() {
            return(ProviderMode(SONG, SEQUENTIAL, false, song.song));
        }
};



std::shared_ptr<SongProvider> ProviderRepository::get_shuffle_provider(std::optional<int> initialSongId) {
    return std::make_shared<ShuffleProvider>(collection, initialSongId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_band_provider(int bandId) {
    return std::make_shared<BandProvider>(collection, bandId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_band_provider(int bandId, bool shuffle, std::optional<int> startSongId) {
    if (shuffle) {
        return std::make_shared<BandShuffleProvider>(collection, bandId, startSongId);
    } else {
        return std::make_shared<BandSequentialProvider>(collection, bandId, startSongId);
    }
}


std::shared_ptr<SongProvider> ProviderRepository::get_album_provider(int albumId) {
    return std::make_shared<AlbumProvider>(collection, albumId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_album_provider(int albumId, int startingSongId) {
    return std::make_shared<AlbumProvider>(collection, albumId, startingSongId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_album_provider(int albumId, int currentSongId, std::optional<int> requestedSongId) {
    return std::make_shared<AlbumProvider>(collection, albumId, currentSongId, requestedSongId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_year_provider(int year, std::optional<int> startSongId) {
    return std::make_shared<YearProvider>(collection, year, startSongId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_location_provider(int locationId, std::optional<int> startSongId) {
    return std::make_shared<LocationProvider>(collection, locationId, startSongId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_single_song_provider(int songId) {
    return std::make_shared<SingleSongProvider>(collection, songId);
}
