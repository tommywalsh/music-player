#include "SongProvider.h"
#include "audio.h"
#include "collection/collection.h"
#include "utils/utils.h"

#include <memory>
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
        YearProvider(std::shared_ptr<MusicCollection> collection, int yearId, std::optional<int> startSongId): SongProvider(collection) {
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
    int initialSongIx;
    int currentSongIx;

    public:

        AlbumProvider(std::shared_ptr<MusicCollection> collection, int albumId, std::optional<int> startSongId): SongProvider(collection) {
            albumSongs = collection->get_ordered_songs_for_album(albumId);
            auto indexFound = 0; // Start at the beginning if we don't find the song
            if (startSongId) {
                auto thisIndex = 0;
                for (auto song: albumSongs) {
                    if (song.song.id == *startSongId) {
                        indexFound = thisIndex;
                        break;
                    }
                    ++thisIndex;
                }
            }
            initialSongIx = currentSongIx = indexFound;
        }

        virtual SongInfo current_song() {
            return albumSongs[currentSongIx];
        }

        virtual void restart() {
            currentSongIx = initialSongIx = 0;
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
            return(ProviderMode(BAND, SHUFFLE, true, currentSong.bandInfo.band));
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

        virtual void restart() {
            currentSongIx = initialSongIx = 0;
        }

        virtual bool advance() {
            ++currentSongIx;
            if (currentSongIx == initialSongIx) return false;
            currentSongIx = currentSongIx % bandSongs.size();
            return true;
        }

        virtual ProviderMode get_play_mode() {
            return(ProviderMode(BAND, SEQUENTIAL, true, bandSongs[currentSongIx].bandInfo.band));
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


class DoubleShotProvider: public SongProvider {
    std::vector<SongInfo> songBatch;
    public:
        DoubleShotProvider(std::shared_ptr<MusicCollection> collection, int previousSongId):
            SongProvider(collection) {
                auto previousSong = collection->get_song(previousSongId);
                auto bandId = previousSong.bandInfo.band.id;

                // This will try to load 2 songs...
                songBatch = collection->get_random_songs_for_band(bandId, 2);

                // ... but we prefer a single song that is NOT the same as the passed-in song
                if (songBatch.size() > 1) {
                    if (songBatch[0].song.id != previousSongId) {
                        songBatch.pop_back();
                    } else {
                        songBatch = {songBatch[1]};
                    }
                }
        }

        virtual SongInfo current_song() {
            return songBatch.back();
        }

        virtual bool advance() {
            songBatch.pop_back();
            if (songBatch.empty()) {
                int attempts = 0;
                while (attempts < 5 && songBatch.empty()) {
                    auto band = collection->get_random_band();
                    auto thisBatch = collection->get_random_songs_for_band(band.id, 2);
                    if (thisBatch.size() == 2) {
                        songBatch = thisBatch;
                    }
                    ++attempts;
                }
            }
            return true;
        }

        virtual ProviderMode get_play_mode() {
            return(ProviderMode{SPECIAL, SHUFFLE, false, DOUBLE_SHOT});
        }
};

class BlockPartyProvider: public SongProvider {
    std::vector<SongInfo> songBatch;
    bool currentlyPartying;
    public:
        BlockPartyProvider(std::shared_ptr<MusicCollection> collection, int previousSongId):
            SongProvider(collection) {
                auto previousSong = collection->get_song(previousSongId);
                auto bandId = previousSong.bandInfo.band.id;

                auto fullBatch = collection->get_random_songs_for_band(bandId, 5);

                // We actually only want 4 songs!
                for (auto song: fullBatch) {
                    if (song.song.id != previousSongId && songBatch.size() < 4) {
                        songBatch.push_back(song);
                    }
                }
                currentlyPartying = true;
        }

        virtual SongInfo current_song() {
            return songBatch.back();
        }

        virtual bool advance() {
            songBatch.pop_back();
            if (songBatch.empty()) {
                if (currentlyPartying) {
                    songBatch = collection->get_random_songs(5);
                }
                int attempts = 0;
                while (attempts < 5 && songBatch.empty()) {
                    auto band = collection->get_random_band();
                    auto thisBatch = collection->get_random_songs_for_band(band.id, 5);
                    if (thisBatch.size() == 5) {
                        songBatch = thisBatch;
                    }
                    ++attempts;
                }
                currentlyPartying = !currentlyPartying;
            }
            return true;
        }

        virtual ProviderMode get_play_mode() {
            return(ProviderMode{SPECIAL, SHUFFLE, false, BLOCK_PARTY});
        }
};


std::shared_ptr<SongProvider> ProviderRepository::get_shuffle_provider(std::optional<int> initialSongId) {
    return std::make_shared<ShuffleProvider>(collection, initialSongId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_band_provider(int bandId, bool shuffle, std::optional<int> startSongId) {
    if (shuffle) {
        return std::make_shared<BandShuffleProvider>(collection, bandId, startSongId);
    } else {
        return std::make_shared<BandSequentialProvider>(collection, bandId, startSongId);
    }
}

std::shared_ptr<SongProvider> ProviderRepository::get_album_provider(int albumId, std::optional<int> startingSongId) {
    return std::make_shared<AlbumProvider>(collection, albumId, startingSongId);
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

std::shared_ptr<SongProvider> ProviderRepository::get_double_shot_provider(int previousSongId) {
    return std::make_shared<DoubleShotProvider>(collection, previousSongId);
}

std::shared_ptr<SongProvider> ProviderRepository::get_block_party_provider(int previousSongId) {
    return std::make_shared<BlockPartyProvider>(collection, previousSongId);
}
