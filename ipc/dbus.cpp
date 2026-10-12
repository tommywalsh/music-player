#include "dbus.h"
#include "ipc.h"
#include "IPC_impl.h"
#include "gio/gio.h"

/**
 * This file provides all of the functionality that interacts with DBUS.
 *
 * DBUS is a GLib/GIO-based system "bus" for exchanging messages between apps.
 * We use it as a standardized, well-known way for other apps to connect with this app for purposes of
 * controlling playback, learning song metadata, etc.
 *
 * Every function in this file will run on the IPC "main thread". The workflow looks like:
 *   - Prepare to run main loop
 *   - Run main loop (this is a long-running operation over almost the full lifetime of this app)
 *      - Glib may occasionally call one of our callbacks. These callbacks run on the same thread, with the main loop
 *        "paused" until we return.
 *      - Our "idle time" callback runs regularly, in which we process any messages from any of our other threads.
 *          - Eventually one of these messages will be a request to end the loop
 *   - Clean up after running main loop
 *
 * Any data/code defined other IPC files will be fully initialized before we prepare the main loop, and will not be
 * disposed of until after the main loop is completed. That means that code in this file doesn't need to worry about
 * synchronization: no need for mutexes, shared pointers, etc.
 *
 * Although this is C++ code, the DBUS APIs are all C functions, and so this file looks a lot like C.
 */

static const gchar introspection_xml[] =
    "<node>"
    "    <interface name='su.thepeople.player'>"
    "        <method name='PlayPause'/>"
    "     </interface>"
    "</node>";


void handle_method_call(GDBusConnection* connection, const gchar* sender,
                               const gchar* object_path, const gchar* interface_name,
                               const gchar* method_name, GVariant* parameters,
                               GDBusMethodInvocation* invocation, gpointer user_data)
{
    auto impl = static_cast<IPCController::Impl*>(user_data);
    if (g_strcmp0(method_name, "PlayPause") == 0) {
        impl->audioApi->toggle_play_pause();
    }
}

void on_bus_acquired(GDBusConnection* cx, const gchar* name, gpointer userdata) {
    auto introspection_data = g_dbus_node_info_new_for_xml(introspection_xml, NULL);
    g_assert(introspection_data != NULL);

    GDBusInterfaceVTable vt = {handle_method_call, NULL, NULL};
    auto registration_id = g_dbus_connection_register_object(cx, "/player",
                        introspection_data->interfaces[0], &vt, userdata, NULL, NULL);
    g_assert(registration_id > 0);
}

void on_name_acquired(GDBusConnection* cx, const gchar* name, gpointer userdata) {
}

void on_name_lost(GDBusConnection* cx, const gchar* name, gpointer userdata) {
}

gboolean on_idle(gpointer userdata) {
    auto impl = static_cast<IPCController::Impl*>(userdata);
    impl->process_requests();
    return true;
}


struct LoopData {
    guint nameId;
    GMainLoop* loop;
};

void* dbus_setup_loop(IPCController::Impl* impl) {
    auto data = new LoopData();
    data->nameId = g_bus_own_name(G_BUS_TYPE_SESSION, "su.thepeople.player", G_BUS_NAME_OWNER_FLAGS_NONE, on_bus_acquired, on_name_acquired, on_name_lost, impl, nullptr);
    data->loop = g_main_loop_new(nullptr, false);
    g_idle_add(on_idle, impl);
    return data;
}

void dbus_run_main_loop(void* loopdata) {
    auto data = static_cast<LoopData*>(loopdata);
    g_main_loop_run(data->loop);
}

void dbus_cleanup_loop(void* loopData) {
    auto data = static_cast<LoopData*>(loopData);
    g_main_loop_unref(data->loop);
    g_bus_unown_name(data->nameId);
    delete data;
}

void dbus_request_loop_end(void* loopData) {
    auto data = static_cast<LoopData*>(loopData);
    g_main_loop_quit(data->loop);
}
