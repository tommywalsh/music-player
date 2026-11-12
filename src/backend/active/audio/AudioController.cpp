#include "audio.h"
#include "AudioController.h"
#include "AudioPlayer.h"

#include "collection/collection.h"
#include "common/utils/utils.h"

#include <memory>
#include <thread>
#include <any>
#include <algorithm>


/*
 * This file's job is to manage a cross-thread work queue, used for communications between the
 * audio thread and other threads.
 *
 * Periodically, calls will come in from external threads via the AudioController::API interface.
 * Some calls are simple requests for information, which are serviced immediately, on the external thread.
 *
 * Some calls require action from the audio thread. In these cases, a message is placed on the work queue from the
 * external thread, and then the API call immediately returns.
 *
 * Meanwhile, the audio thread is continually looking for new messages to appear. So, the audio thread will see
 * the new message, and do whatever work is required.
 */

enum AudioControllerCommandType {
    QUIT,
    PLAY_BAND,
    PLAY_ALBUM,
    PLAY_SONG,
    PLAY_YEAR,
    PLAY_LOCATION,
    PLAY_FULL_SHUFFLE,
    TOGGLE_BAND,
    TOGGLE_ALBUM,
    TOGGLE_SONG,
    TOGGLE_YEAR,
    TOGGLE_LOCATION,
    TOGGLE_PLAY_PAUSE,
    NEXT_SONG,
    RESTART_SONG,
    RESTART_SELECTION,
    TOGGLE_SELECTION_STRATEGY,
    ENTER_DOUBLE_SHOT,
    ENTER_BLOCK_PARTY,
    REGISTER_ANNOUNCER,
    UNREGISTER_ANNOUNCER
};


class AcApiImpl : public AudioApi {
    friend class AudioController;
    private:

        // Work queue for passing messages to the audio thread
        std::shared_ptr<ConcurrentQueue> queue;

        // Data storage shared between audio thread and other threads
        std::shared_ptr<SharedStorage<AudioStatus>> status;

    public:
        AcApiImpl(std::shared_ptr<ConcurrentQueue> sharedQueue, std::shared_ptr<SharedStorage<AudioStatus>> sharedStatus):
            queue(sharedQueue), status(sharedStatus){}

        void play_band(int bandId) {
            queue->push(GenericMessage(PLAY_BAND, bandId));
        }

        void play_album(int albumId) {
            queue->push(GenericMessage(PLAY_ALBUM, albumId));
        }

        void play_song(int songId) {
            queue->push(GenericMessage(PLAY_SONG, songId));
        }

        void play_year(int yearId) {
            queue->push(GenericMessage(PLAY_YEAR, yearId));
        }

        void play_location(int locationId) {
            queue->push(GenericMessage(PLAY_LOCATION, locationId));
        }

        void play_full_shuffle() {
            queue->push(GenericMessage(PLAY_FULL_SHUFFLE));
        }

        void toggle_band_lock() {
            queue->push(GenericMessage(TOGGLE_BAND));
        }

        void toggle_album_lock() {
            queue->push(GenericMessage(TOGGLE_ALBUM));
        }

        void toggle_song_lock() {
            queue->push(GenericMessage(TOGGLE_SONG));
        }

        void toggle_year_lock() {
            queue->push(GenericMessage(TOGGLE_YEAR));
        }

        void toggle_location_lock() {
            queue->push(GenericMessage(TOGGLE_LOCATION));
        }

        void toggle_selection_strategy() {
            queue->push(GenericMessage(TOGGLE_SELECTION_STRATEGY));
        }

        void enter_double_shot() {
            queue->push(GenericMessage(ENTER_DOUBLE_SHOT));
        }

        void enter_block_party() {
            queue->push(GenericMessage(ENTER_BLOCK_PARTY));
        }

        void toggle_play_pause() {
            log() << "Going to play/pause" << std::endl;
            queue->push(GenericMessage(TOGGLE_PLAY_PAUSE));
        }

        void next_song() {
            queue->push(GenericMessage(NEXT_SONG));
        }

        void restart_current_song() {
            queue->push(GenericMessage(RESTART_SONG));
        }

        void restart_selection() {
            queue->push({RESTART_SELECTION});
        }

        AudioStatus get_status() {
            return status->read();
        }

        void set_status(const AudioStatus& newStatus) {
            status->write(newStatus);
        }

        void register_announcer(std::shared_ptr<AudioListener> announcer) {
            queue->push(GenericMessage(REGISTER_ANNOUNCER, announcer));
        }

        void unregister_announcer(std::shared_ptr<AudioListener> announcer) {
            queue->push(GenericMessage(UNREGISTER_ANNOUNCER, announcer));
        }
};

#include <cassert>
void AudioController::main_loop() {
    AudioPlayer player(impl);
//    impl->status = std::make_shared<SharedStorage<AudioStatus>>();

    /*
     * Start up the AudioPlayer's main loop (which is a GLib loop)
     */
    std::thread playerThread {[&]{player.main_loop();}};

    // This is our main loop
    while (true) {
        // Block this loop unless/until something appears on the queue.
        auto command = impl->queue->pop();
        switch (command.type) {
            case QUIT:
                // Don't forget to end the AudioPlayer loop before we exit our loop.
                player.request_end_loop();
                playerThread.join();
                return;
            case PLAY_BAND:
                player.request_band(std::any_cast<int>(command.payload));
                break;
            case PLAY_ALBUM:
                player.request_album(std::any_cast<int>(command.payload));
                break;
            case PLAY_SONG:
                player.request_song(std::any_cast<int>(command.payload));
                break;
            case PLAY_YEAR:
                player.request_year(std::any_cast<int>(command.payload));
                break;
            case PLAY_LOCATION:
                player.request_location(std::any_cast<int>(command.payload));
                break;
            case PLAY_FULL_SHUFFLE:
                player.request_full_shuffle();
                break;
            case TOGGLE_BAND:
                player.request_toggle_band_lock();
                break;
            case TOGGLE_ALBUM:
                player.request_toggle_album_lock();
                break;
            case TOGGLE_SONG:
                player.request_toggle_song_lock();
                break;
            case TOGGLE_YEAR:
                player.request_toggle_year_lock();
                break;
            case TOGGLE_LOCATION:
                player.request_toggle_location_lock();
                break;
            case TOGGLE_PLAY_PAUSE:
                player.request_toggle_play_pause();
                break;
            case NEXT_SONG:
                player.request_next_song();
                break;
            case RESTART_SONG:
                player.request_restart_song();
                break;
            case RESTART_SELECTION:
                player.request_restart_selection();
                break;
            case TOGGLE_SELECTION_STRATEGY:
                player.request_toggle_selection_strategy();
                break;
            case ENTER_DOUBLE_SHOT:
                player.request_double_shot();
                break;
            case ENTER_BLOCK_PARTY:
                player.request_block_party();
                break;
            case REGISTER_ANNOUNCER:
                log() << "Registering listener\n" << std::endl;
                impl->listeners.insert(std::any_cast<std::shared_ptr<AudioListener>>(command.payload));
                break;
            case UNREGISTER_ANNOUNCER:
                impl->listeners.erase(std::any_cast<std::shared_ptr<AudioListener>>(command.payload));
                break;
            default:
                // do nothing yet
                break;
        }
    }
}


AudioController::Impl::Impl(std::shared_ptr<MusicCollection> collection):
    collection(collection),
    status(std::make_shared<SharedStorage<AudioStatus>>(AudioStatus())),
    queue(std::make_shared<ConcurrentQueue>())
    {}


void AudioController::Impl::react_to_play_state_change(bool isPlaying) {
    auto s = status->read();
    s.isPlaying = isPlaying;
    status->write(s);
    std::for_each(listeners.begin(), listeners.end(), [&](auto a) {a->on_play_state_change(isPlaying);});
}

void AudioController::Impl::react_to_song_change(const SongInfo &songInfo) {
    auto s = status->read();
    s.currentSong = songInfo;
    status->write(s);
    std::for_each(listeners.begin(), listeners.end(), [&](auto a) {a->on_song_change(songInfo);});
}

void AudioController::Impl::react_to_mode_change(PlayMode providerMode) {
    auto s = status->read();
    s.providerMode = providerMode;
    status->write(s);
    std::for_each(listeners.begin(), listeners.end(), [&](auto a) {a->on_mode_change(providerMode);});
}

std::shared_ptr<AudioApi> AudioController::get_api() {
    return std::make_shared<AcApiImpl>(impl->queue, impl->status);
}

AudioController::AudioController(std::shared_ptr<MusicCollection> collection): impl(std::make_shared<AudioController::Impl>(collection)) {}
AudioController::~AudioController() = default;

void AudioController::end_main_loop() {
    impl->queue->push(GenericMessage(QUIT));
}
