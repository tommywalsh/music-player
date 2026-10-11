#include "IPC.h"

#include <thread>

#include "gio/gio.h"

#include <iostream>

static const gchar introspection_xml[] =
    "<node>"
    "    <interface name='su.thepeople.player'>"
    "        <method name='PlayPause'/>"
    "     </interface>"
    "</node>";

void IPCControllerAPI::request_quit() {
    queue.push(IPCCommand(IQUIT));
}

void handle_method_call(GDBusConnection* connection, const gchar* sender,
                               const gchar* object_path, const gchar* interface_name,
                               const gchar* method_name, GVariant* parameters,
                               GDBusMethodInvocation* invocation, gpointer user_data)
{
    IPCController* controller = static_cast<IPCController*>(user_data);
    if (g_strcmp0(method_name, "PlayPause") == 0) {
        controller->request_play_pause();
    }
}

void on_bus_acquired(GDBusConnection* cx, const gchar* name, gpointer userdata) {
    std::cout << "Bus acquired. Now is the time to register objects and publish introspection data\n";

    auto introspection_data = g_dbus_node_info_new_for_xml(introspection_xml, NULL);
    g_assert(introspection_data != NULL);

    GDBusInterfaceVTable vt = {handle_method_call, NULL, NULL};
    auto registration_id = g_dbus_connection_register_object(cx, "/player",
                        introspection_data->interfaces[0], &vt, userdata, NULL, NULL);
    g_assert(registration_id > 0);
}

void on_name_acquired(GDBusConnection* cx, const gchar* name, gpointer userdata) {
    std::cout << "Name acquired.\n";
}

void on_name_lost(GDBusConnection* cx, const gchar* name, gpointer userdata) {
    std::cout << "Name lost. Time to unregister objects (but only with a non-null connection)\n";
}



gboolean on_idle(gpointer userdata) {
    auto controller = static_cast<IPCController*>(userdata);
    controller->process_requests();
    return true;
}


void IPCController::request_play_pause() {
    audioApi.toggle_play_pause();
}


void IPCController::process_requests() {
    IPCCommand command{NOOP};
    while(queue.try_pop(command)) {
        switch(command.type) {
            case IQUIT:
                g_main_loop_quit(loop);
                break;

        }
    }
}

void IPCController::main_loop() {

    audioApi.register_announcer(&receiver);

    auto nameId = g_bus_own_name(G_BUS_TYPE_SESSION, "su.thepeople.player", G_BUS_NAME_OWNER_FLAGS_NONE, on_bus_acquired, on_name_acquired, on_name_lost, this, nullptr);

    loop = g_main_loop_new(nullptr, false);
    g_idle_add(on_idle, this);
    g_main_loop_run(loop);

    g_main_loop_unref(loop);
    g_bus_unown_name(nameId);

    audioApi.unregister_announcer(&receiver);

}
