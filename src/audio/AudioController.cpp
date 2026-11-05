#include "audio.h"
#include "AudioController.h"
#include "AudioPlayer.h"

#include "utils.h"
#include "collection.h"

#include <memory>
#include <thread>
#include <any>
#include <algorithm>


enum AudioControllerCommandType {
    QUIT,
    TOGGLE_PLAY_PAUSE,
    NEXT_SONG,
    CHANGE_MODE,
    CHANGE_MINOR_MODE,
    REGISTER_ANNOUNCER,
    UNREGISTER_ANNOUNCER
};


class AcApiImpl : public AudioController::API {
    friend class AudioController;
    private:
        std::shared_ptr<ConcurrentQueue> queue;
        std::shared_ptr<SharedStorage<AudioStatus>> status;

    public:
        AcApiImpl(std::shared_ptr<ConcurrentQueue> sharedQueue, std::shared_ptr<SharedStorage<AudioStatus>> sharedStatus):
            queue(sharedQueue), status(sharedStatus) {}

        void switch_provider(ProviderRequest provider) {
            queue->push(GenericMessage(CHANGE_MODE, provider));
        }

        void change_minor_mode(MinorMode mode) {
            queue->push(GenericMessage(CHANGE_MINOR_MODE, mode));
        }

        void end_main_loop() {
            queue->push(GenericMessage(QUIT));
        }

        void toggle_play_pause() {
            queue->push(GenericMessage(TOGGLE_PLAY_PAUSE));
        }

        void next_song() {
            queue->push(GenericMessage(NEXT_SONG));
        }

        AudioStatus get_status() {
            return status->read();
        }

        void set_status(const AudioStatus& newStatus) {
            status->write(newStatus);
        }

        // Only to be called from AudioController thread
        void set_is_playing(bool isPlaying) {
            // No concurrency issues here, so no need for a mutex or compare_exchange
            auto s = status->read();
            s.isPlaying = isPlaying;
            status->write(s);
        }

        void register_announcer(std::shared_ptr<AudioListener> announcer) {
            queue->push(GenericMessage(REGISTER_ANNOUNCER, announcer));
        }

        void unregister_announcer(std::shared_ptr<AudioListener> announcer) {
            queue->push(GenericMessage(UNREGISTER_ANNOUNCER, announcer));
        }

};


void AudioController::main_loop(std::shared_ptr<MusicCollection> collection) {
    AudioPlayer player(impl, collection);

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
            case TOGGLE_PLAY_PAUSE:
                player.request_toggle_play_pause();
            break;
            case NEXT_SONG:
                player.request_next_song();
                break;
            case CHANGE_MODE:
                player.request_major_mode_change(std::any_cast<ProviderRequest>(command.payload));
                break;
            case CHANGE_MINOR_MODE:
                player.request_minor_mode_change(std::any_cast<MinorMode>(command.payload));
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


AudioController::Impl::Impl():
    queue(std::make_shared<ConcurrentQueue>()),
    status(std::make_shared<SharedStorage<AudioStatus>>(AudioStatus()))
    {}


void AudioController::Impl::react_to_play_state_change(bool isPlaying) {
    auto s = status->read();
    s.isPlaying = isPlaying;
    status->write(s);
    std::for_each(listeners.begin(), listeners.end(), [&](auto a) {a->on_play_state_change(isPlaying);});
}

void AudioController::Impl::react_to_song_change(const SongInfo &songInfo) {
    auto s = status->read();
    s.songInfo = songInfo;
    status->write(s);
    std::for_each(listeners.begin(), listeners.end(), [&](auto a) {a->on_song_change(songInfo);});
}

void AudioController::Impl::react_to_mode_change(PlayMode playMode) {
    auto s = status->read();
    s.playMode = playMode;
    status->write(s);
    std::for_each(listeners.begin(), listeners.end(), [&](auto a) {a->on_mode_change(playMode);});
}

std::shared_ptr<AudioController::API> AudioController::get_api() {
    return std::make_shared<AcApiImpl>(impl->queue, impl->status);
}

AudioController::AudioController(): impl(std::make_shared<AudioController::Impl>()) {}
AudioController::~AudioController() = default;
