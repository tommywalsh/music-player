#include "Button.h"
#include "Commands.h"

namespace {
    constexpr static const char* playingString = "⏸";
    constexpr static const char* pausedString = "▶";
    constexpr static const char* shuffleString = "→";
    constexpr static const char* sequentialString = "⤨";
    constexpr static const char* restartString = "←";
}

const char* displayString(bool isPlaying) {
    return isPlaying ? playingString : pausedString;
}

PlayPauseButton::PlayPauseButton(const TRect& r, bool alreadyPlaying):
    Button(r, displayString(alreadyPlaying), cmPlayPause, bfNormal),
    isPlaying(alreadyPlaying) {}

void PlayPauseButton::updateMode(bool currentlyPlaying) {
    isPlaying = currentlyPlaying;
    title = displayString(isPlaying);
    drawView();
}


ShuffleSequentialButton::ShuffleSequentialButton(const TRect& r) :
    Button(r, shuffleString, cmShuffleSequential, bfNormal),
    isShuffling(true) {
        setEnabled(false);
}

void ShuffleSequentialButton::onModeChange(const ProviderMode& mode) {
    isShuffling = (mode.strategy == SHUFFLE);
    title = (isShuffling ? shuffleString : sequentialString);
    setEnabled(mode.canChangeStrategy);
    drawView();
}


RestartSelectionButton::RestartSelectionButton(const TRect& r) :
    Button(r, restartString, cmRestartSelection, bfNormal) {
        setEnabled(false);
}

void RestartSelectionButton::onModeChange(const ProviderMode& mode) {
    setEnabled(mode.strategy != SHUFFLE);
}
