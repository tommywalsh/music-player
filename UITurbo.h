#pragma once

#include <atomic>
#include "AudioController.h"

extern std::atomic<bool> shouldUpdateUI;
void do_ui_main(AudioControllerAPI& api);
