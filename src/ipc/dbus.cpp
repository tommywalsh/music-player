#include "dbus.h"
#include "ipc.h"
#include "IPC_impl.h"
#include "gio/gio.h"

#include <ostream>
#include <sstream>


std::string get_bus_xml(const DBBus dbBus) {
    std::ostringstream os;
    dbBus.object.write(os);
    return os.str();
}

gboolean on_idle(gpointer userdata) {
    auto gateway = static_cast<DBGateway*>(userdata);
    gateway->impl->process_requests();
    return true;
}

/*
 * This function is called whenever dbus wants us to run a method.
 * Its job is to find the correct method defintion, and dispatch to the associated callback
 */

void handle_method_call(GDBusConnection* connection, const gchar* sender,
    const gchar* object_path, const gchar* interface_name, const gchar* method_name,
    GVariant* parameters, GDBusMethodInvocation* invocation, gpointer user_data)
{
    auto gateway = static_cast<DBGateway*>(user_data);
    auto busData = gateway->get_bus_data_for_object(object_path);
    for (auto interface: busData.object.interfaces) {
        if (interface.name == interface_name) {
            auto methodData = interface.get_method_with_name(method_name);
            methodData.callback(gateway->impl);
        }
    }
}

GVariant* handle_property_read(GDBusConnection* connection, const gchar* sender,
    const gchar* object_path, const gchar* interface_name, const gchar* property_name,
    GError** error, gpointer user_data)
{
    auto gateway = static_cast<DBGateway*>(user_data);
    auto busData = gateway->get_bus_data_for_object(object_path);
    for (auto interface: busData.object.interfaces) {
        if (interface.name == interface_name) {
            auto propertyData = interface.get_property_with_name(property_name);
            void* result = propertyData.callback(gateway->impl);
            return static_cast<GVariant*>(result);
        }
    }
    return nullptr;
}

gboolean handle_property_write(GDBusConnection* connection,  const gchar* sender,
  const gchar* object_path, const gchar* interface_name, const gchar* property_name,
  GVariant* value, GError** error, gpointer user_data)
{
    // We don't actually support writes for now, but we return true to pretend like we do
    return true;
}

/*
 * This function is called when dbus is deciding whether to accept one of our bus names.
 *
 * Its job is to register the associated object (including providing introspection about the object)
 */
void on_bus_acquired(GDBusConnection* cx, const gchar* name, gpointer userdata) {
    auto gateway = static_cast<DBGateway*>(userdata);
    auto busData = gateway->get_bus_data(name);

    auto introspection_xml = get_bus_xml(busData);
    auto introspection_data = g_dbus_node_info_new_for_xml(introspection_xml.c_str(), nullptr);
    g_assert(introspection_data != nullptr);

    GDBusInterfaceVTable vt = {handle_method_call, handle_property_read, handle_property_write};
    GDBusInterfaceInfo** iface = introspection_data->interfaces;
    while (*iface) {
        GError* error = nullptr;
        auto registration_id = g_dbus_connection_register_object(cx, busData.object.path.c_str(),
                            *iface, &vt, userdata, nullptr, &error);
        if (error) {
            log() << error->message << "\n";
        }
        ++iface;
    }
}

// This function is called if/when dbus actually accepts one of our bus names
void on_name_acquired(GDBusConnection* cx, const gchar* name, gpointer userdata) {
}

// This function is called if dbus evicts one of our names from the bus
void on_name_lost(GDBusConnection* cx, const gchar* name, gpointer userdata) {
}

struct LoopData {
    std::vector<guint> nameIds;
    GMainLoop* loop;
};


void* dbus_setup_loop(DBGateway* gateway) {
    auto data = new LoopData();

    // Register all of our bus names
    for (auto b: gateway->get_bus_names()) {
        auto busId = g_bus_own_name(G_BUS_TYPE_SESSION, b.c_str(), G_BUS_NAME_OWNER_FLAGS_NONE,
            on_bus_acquired, on_name_acquired, on_name_lost,
            gateway, nullptr);
        data->nameIds.push_back(busId);
    }

    // Get the main loop ready
    data->loop = g_main_loop_new(nullptr, false);

    // Register an idle time function
    g_idle_add(on_idle, gateway);

    return data;
}



void cb_toggle_play_pause(IPCControllerImpl* impl) {
    impl->audioApi->toggle_play_pause();
}

void cb_play(IPCControllerImpl* impl) {
    if (!impl->audioApi->get_status().isPlaying) {
        impl->audioApi->toggle_play_pause();
    }
}

void cb_pause(IPCControllerImpl* impl) {
    if (impl->audioApi->get_status().isPlaying) {
        impl->audioApi->toggle_play_pause();
    }
}

// Called when someone on the dbus has asked this app to quit.
// NOTE: THIS IS DIFFERENT THAN THE MESSAGE WE GET WHEN THE APP ITSELF HAS DECIDED TO QUIT!
void cb_quit(IPCControllerImpl*) {
    // This global quit request will eventually cause the dbus loop to exit (and all other threads as well)
    global_quit();
}

// Used for when we are required to implement a method, but we don't want to actually do anything when the method is called.
void cb_noop(IPCControllerImpl*) {
}

void* cb_is_playing(IPCControllerImpl* impl) {
    return g_variant_new("b", impl->audioApi->get_status().isPlaying);
}

void* cb_playback_status(IPCControllerImpl* impl) {
    bool playing = impl->audioApi->get_status().isPlaying;
    return g_variant_new("s", playing ? "Playing" : "Paused");
}

void* cb_loop_status(IPCControllerImpl* impl) {
    /*
     * "Loop status" is not a concept that really applies to this app.
     * This property says what happens when we get to the end of "the playlist", but this app doesn't use playlists.
     * The closest fit is probably "None".
     */
    return g_variant_new("s", "None");
}

void* cb_rate(IPCControllerImpl*) {
    // We never play at anything but 100% speed
    const double rate = 1.0;
    return g_variant_new("d", rate);
}

void* cb_position(IPCControllerImpl*) {
    // TODO: fix this when we get better play status information
    const uint64_t position = 0;
    return g_variant_new("x", position);
}



// Used for boolean constant properties
void* cb_false(IPCControllerImpl* impl) {
    return g_variant_new("b", false);
}
void* cb_true(IPCControllerImpl* impl) {
    return g_variant_new("b", true);
}

void* cb_empty_string_list(IPCControllerImpl*) {
    auto b = g_variant_builder_new(G_VARIANT_TYPE("as"));
    return g_variant_builder_end(b);
}

void* cb_identity(IPCControllerImpl* impl) {
    return g_variant_new("s", "Music Player of The People");
}

void* cb_desktop_entry(IPCControllerImpl* impl) {
    return g_variant_new("s", "su.thepeople.mcotp.player");
}

void *cb_metadata(IPCControllerImpl* impl) {
    // TODO: fix when we get better status info
    auto b = g_variant_builder_new(G_VARIANT_TYPE("a{sv}"));

    // Must be a syntactically-correct object path (although no object needs to exist), which uniquely identifies the track within the playlist
    // We don't use playlists, and so this field is meaningless for us
    g_variant_builder_add(b, "{sv}", "mpris:trackid", g_variant_new_string("/currentTrack"));

    // TODO: when we get song info, add (some) more fields, as documented here https://www.freedesktop.org/wiki/Specifications/mpris-spec/metadata/

    // Generate the full map
    return g_variant_builder_end(b);
}


void dbus_run_main_loop(void* loopdata) {
    auto data = static_cast<LoopData*>(loopdata);
    g_main_loop_run(data->loop);
}

void dbus_cleanup_loop(void* loopData) {
    auto data = static_cast<LoopData*>(loopData);
    g_main_loop_unref(data->loop);
    for (auto name: data->nameIds) {
        g_bus_unown_name(name);
    }
    delete data;
}


DBGateway get_standard_dbus_config(IPCControllerImpl* impl) {
    DBMethodData pp{"PlayPause", cb_toggle_play_pause};
    DBMethodData quit{"Quit", cb_quit};
    DBPropertyData isPlaying{"IsPlaying", cb_is_playing, "b"};

    DBInterface customIface{"su.thepeople.mcotp.player", {isPlaying}, {pp, quit}};
    DBObject customObject{"/player", {customIface}};
    DBBus customBus{"su.thepeople.mcotp.player", customObject};

    DBMethodData raise{"Raise", cb_noop};
    DBPropertyData canQuit{"CanQuit", cb_true, "b"};
    DBPropertyData fullscreen{"Fullscreen", cb_false, "b", true}; // TODO: should be writable
    DBPropertyData canSetFullscreen{"CanSetFullscreen", cb_false, "b"};
    DBPropertyData canRaise{"CanRaise", cb_false, "b"};
    DBPropertyData hasTracklist{"HasTracklist", cb_false, "b"};
    DBPropertyData identity{"Identity", cb_identity, "s"};
    DBPropertyData desktopEntry{"DesktopEntry", cb_desktop_entry, "s"};
    DBPropertyData supportedUriSchemes{"SupportedUriSchemes", cb_empty_string_list, "as"};
    DBPropertyData supportedMimeTypes{"SupportedMimeTypes", cb_empty_string_list, "as"};

    DBInterface mpBaseIface{"org.mpris.MediaPlayer2",
        {canQuit, fullscreen, canSetFullscreen, canRaise, hasTracklist, identity, desktopEntry, supportedUriSchemes, supportedMimeTypes},
        {raise, quit}};

    DBMethodData next{"Next", cb_noop};
    DBMethodData previous{"Previous", cb_noop};
    DBMethodData pause{"Pause", cb_pause};
    DBMethodData stop{"Stop", cb_noop};
    DBMethodData play{"Play", cb_play};
    DBMethodData seek{"Seek", cb_noop, {"x"}};
    DBMethodData setPosition{"SetPosition", cb_noop, {"o", "x"}};
    DBMethodData openUri{"OpenUri", cb_noop, {"s"}};
    DBPropertyData playbackStatus{"PlaybackStatus", cb_playback_status, "s"};
    DBPropertyData loopStatus{"LoopStatus", cb_loop_status, "s", true};
    DBPropertyData rate{"Rate", cb_rate, "d", true};
    DBPropertyData shuffle{"Shuffle", cb_true, "b", true}; // TODO: fix after we get a real song provider
    DBPropertyData metadata{"Metadata", cb_metadata, "a{sv}"};
    DBPropertyData volume{"Volume", cb_rate, "d", true}; // We only ever use 100% volume (same as rate)
    DBPropertyData position{"Position", cb_position, "x"};
    DBPropertyData minRate{"MinimumRate", cb_rate, "d"};
    DBPropertyData maxRate{"MaximumRate", cb_rate, "d"};
    DBPropertyData canGoNext{"CanGoNext", cb_true, "b"};
    DBPropertyData canGoPrevious{"CanGoPrevious", cb_false, "b"};
    DBPropertyData canPlay{"CanPlay", cb_true, "b"};
    DBPropertyData canPause{"CanPause", cb_true, "b"};
    DBPropertyData canSeek{"CanSeek", cb_false, "b"};
    DBPropertyData canControl{"CanControl", cb_true, "b"};


    DBInterface mpPlayerIface{"org.mpris.MediaPlayer2.Player",
        {playbackStatus, loopStatus, rate, shuffle, metadata, volume, position, minRate, maxRate, canGoNext, canGoPrevious, canPlay, canPause, canSeek, canControl},
        {next, previous, pause, pp, stop, play, seek, setPosition, openUri}};
    DBObject mpBaseObj{"/org/mpris/MediaPlayer2", {mpBaseIface, mpPlayerIface}};
    DBBus mpBus{"org.mpris.MediaPlayer2.mcotp", mpBaseObj};

    DBGateway gateway {impl, {customBus, mpBus}};
    return gateway;
}

void DBSession::run() {
    auto data = dbus_setup_loop(&gateway);
    loopData.store(data);
    dbus_run_main_loop(loopData);
    dbus_cleanup_loop(loopData);
    loopData.store(nullptr);
}

void DBSession::request_stop() {
    auto rawdata = loopData.load();
    auto data = static_cast<LoopData*>(rawdata);
    if (data) {
        g_main_loop_quit(data->loop);
    }
}
