#include "Button.h"
#include "Commands.h"

namespace {
    constexpr static const char* playingString = "⏸";
    constexpr static const char* pausedString = "▶";
}

const char* displayString(bool isPlaying) {
    return isPlaying ? playingString : pausedString;
}

PlayPauseButton::PlayPauseButton(const TRect& r, bool alreadyPlaying):
    TButton(r, displayString(alreadyPlaying), cmPlayPause, bfNormal),
    isPlaying(alreadyPlaying) {}

void PlayPauseButton::updateMode(bool currentlyPlaying) {
    isPlaying = currentlyPlaying;
    title = displayString(isPlaying);
    drawView();
}
