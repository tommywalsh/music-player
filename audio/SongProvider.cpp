#include "SongProvider.h"
#include "utils/utils.h"
#include "collection/collection.h"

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
};

class BandProvider: public SongProvider {
    MusicCollection& collection;
    SongInfo currentSong;
    int bandId;

    public:
        BandProvider(MusicCollection& collection, int bandId): collection(collection), bandId(bandId) {
            currentSong = collection.get_random_song_for_band(bandId);
        }

        virtual SongInfo current_song() {
            return currentSong;
        }

        virtual bool advance() {
            currentSong = collection.get_random_song_for_band(bandId);
            return true;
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
