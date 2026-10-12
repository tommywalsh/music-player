#pragma once

#include "IPC_impl.h"

// To be called just before starting main loop. All other IPC code/data must be initialized.
// We use an opaque void pointer for our data so that the rest of the code doesn't need to include GLib code.
void* dbus_setup_loop(IPCController::Impl* impl);

// Long-running main loop.
void dbus_run_main_loop(void* loopData);

// Can be called via a callback while the main loop is running.
void dbus_request_loop_end(void* loopData);

// To be called just after the main loop exits. All other IPC code/data may only be destroyed afterwards.
void dbus_cleanup_loop(void* loopData);
