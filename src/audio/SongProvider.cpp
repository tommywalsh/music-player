#include "SongProvider.h"
#include "audio.h"
#include "utils.h"
#include "collection.h"

#include <string>
#include <vector>


class ShuffleProvider: public SongProvider {
    MusicCollection& collection;
    SongInfo currentSong;

    public:
        ShuffleProvider(MusicCollection& collection): collection(collection) {
            currentSong = collection.get_random_song();
        }

        virtual SongInfo current_song() {
            return currentSong;
        }

        virtual bool advance() {
            currentSong = collection.get_random_song();
            return true;
        }

        virtual PlayMode get_play_mode() {
            return PlayMode(FULL, SHUFFLE, false);
        }
};

class YearProvider: public SongProvider {
    MusicCollection& collection;
    SongInfo currentSong;
    int year;

    public:
        YearProvider(MusicCollection& collection, int year): collection(collection), year(year) {
            currentSong = collection.get_random_song_for_year(year);
        }

        virtual SongInfo current_song() {
            return currentSong;
        }

        virtual bool advance() {
            currentSong = collection.get_random_song_for_year(year);
            return true;
        }

        virtual PlayMode get_play_mode() {
            return(PlayMode(YEAR, SHUFFLE, false));
        }
};


class LocationProvider: public SongProvider {
    MusicCollection& collection;
    SongInfo currentSong;
    LocationInfo location;

    public:
        LocationProvider(MusicCollection& collection, int locationId): collection(collection) {
            location = collection.get_location_with_id(locationId);
            currentSong = collection.get_random_song_for_location(location.id);
        }

        virtual SongInfo current_song() {
            return currentSong;
        }

        virtual bool advance() {
            currentSong = collection.get_random_song_for_location(location.id);
            return true;
        }

        virtual PlayMode get_play_mode() {
            return(PlayMode(LOCATION, SHUFFLE, false, location));
        }
};


class AlbumProvider: public SongProvider {
    MusicCollection& collection;
    std::vector<SongInfo> albumSongs;
    SongInfo currentSong;
    int initialSongIx;
    int currentSongIx;

    public:
        AlbumProvider(MusicCollection& collection, int albumId, int initialSongId): collection(collection) {
            albumSongs = collection.get_ordered_songs_for_album(albumId);
            initialSongIx = 0;
            while (albumSongs[initialSongIx].id != initialSongId) {
                ++initialSongIx;
            }
            currentSongIx = initialSongIx + 1;
        }

        virtual SongInfo current_song() {
            return albumSongs[currentSongIx];
        }

        virtual bool advance() {
            ++currentSongIx;
            if (currentSongIx == initialSongIx) return false;
            currentSongIx = currentSongIx % albumSongs.size();
            return true;
        }

        virtual PlayMode get_play_mode() {
            return(PlayMode(ALBUM, SEQUENTIAL, false));
        }
};

class BandShuffleProvider : public SongProvider  {
    MusicCollection& collection;
    SongInfo currentSong;
    int bandId;

    public:
        BandShuffleProvider(MusicCollection& collection, int bandId): collection(collection), bandId(bandId) {
            currentSong = collection.get_random_song_for_band(bandId);
        }

        virtual SongInfo current_song() {
            return currentSong;
        }

        virtual bool advance() {
            currentSong = collection.get_random_song_for_band(bandId);
            return true;
        }

        virtual PlayMode get_play_mode() {
            return(PlayMode(BAND, SHUFFLE, false));
        }
};

class BandSequentialProvider : public SongProvider {
    MusicCollection& collection;
    std::vector<SongInfo> bandSongs;
    SongInfo currentSong;
    int initialSongIx;
    int currentSongIx;

    public:
        BandSequentialProvider(MusicCollection& collection, int bandId, int initialSongId): collection(collection) {
            bandSongs = collection.get_ordered_songs_for_band(bandId);
            initialSongIx = 0;
            while (bandSongs[initialSongIx].id != initialSongId) {
                ++initialSongIx;
            }
            currentSongIx = initialSongIx + 1;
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

        virtual PlayMode get_play_mode() {
            return(PlayMode(BAND, SEQUENTIAL, false));
        }
};

class BandProvider: public SongProvider {
    std::shared_ptr<SongProvider> wrappedProvider;
    MusicCollection& collection;

    public:
        BandProvider(MusicCollection& collection, int bandId): collection(collection) {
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
                wrappedProvider = std::make_shared<BandShuffleProvider>(collection, song.bandId);
            } else {
                wrappedProvider = std::make_shared<BandSequentialProvider>(collection, song.bandId, song.id);
            }
        }

        virtual PlayMode get_play_mode() {
            auto mode = wrappedProvider->get_play_mode();
            mode.canChangeMinor = true;
            return mode;
        }
};

class SingleSongProvider: public SongProvider {
    SongInfo song;

    public:
        SingleSongProvider(MusicCollection& collection, int songId) {
            song = collection.get_song(songId);
        }

        virtual SongInfo current_song() {
            return song;
        }

        virtual bool advance() {
            return true;
        }

        virtual PlayMode get_play_mode() {
            return(PlayMode(SONG, SEQUENTIAL, false));
        }
};



std::shared_ptr<SongProvider> ProviderRepository::get_shuffle_provider() {
    return std::make_shared<ShuffleProvider>(collection);
}

std::shared_ptr<SongProvider> ProviderRepository::get_band_provider(int bandId) {
    return std::make_shared<BandProvider>(collection, bandId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_album_provider(int albumId, int initialSongId) {
    return std::make_shared<AlbumProvider>(collection, albumId, initialSongId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_year_provider(int year) {
    return std::make_shared<YearProvider>(collection, year);
}

std::shared_ptr<SongProvider> ProviderRepository::get_location_provider(int locationId) {
    return std::make_shared<LocationProvider>(collection, locationId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_single_song_provider(int songId) {
    return std::make_shared<SingleSongProvider>(collection, songId);
}
