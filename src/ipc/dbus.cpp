#include "audio/audio.h"
#include "utils/utils.h"

#include "ipc.h"

#include "dbus.h"
#include "Serialize.h"
#include "IPC_impl.h"

#include "glib.h"
#include "gio/gio.h"

#include <ostream>
#include <sstream>


std::string get_bus_xml(const DBBus dbBus) {
    std::ostringstream os;
    dbBus.object.write(os);
    return os.str();
}

UnicodeString us(const gchar* gstring) {
    return UnicodeString::from_utf8_char(gstring);
}
/*
 * This function is called whenever dbus wants us to run a method.
 * Its job is to find the correct method definition, and dispatch to the associated callback
 */
void handle_method_call(GDBusConnection* connection, const gchar* sender,
    const gchar* object_path, const gchar* interface_name, const gchar* method_name,
    GVariant* parameters, GDBusMethodInvocation* invocation, gpointer user_data)
{
    auto gateway = static_cast<DBGateway*>(user_data);
    auto busData = gateway->get_bus_data_for_object(us(object_path));
    for (auto interface: busData.object.interfaces) {
        if (interface.name == us(interface_name)) {
            auto methodData = interface.get_method_with_name(us(method_name));
            methodData.callback(gateway->impl);
            g_dbus_method_invocation_return_value(invocation, nullptr);
        }
    }
}

GVariant* handle_property_read(GDBusConnection* connection, const gchar* sender,
    const gchar* object_path, const gchar* interface_name, const gchar* property_name,
    GError** error, gpointer user_data)
{
    auto gateway = static_cast<DBGateway*>(user_data);
    auto busData = gateway->get_bus_data_for_object(us(object_path));
    for (auto interface: busData.object.interfaces) {
        if (interface.name == us(interface_name)) {
            auto propertyData = interface.get_property_with_name(us(property_name));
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
    auto busData = gateway->get_bus_data(us(name));

    auto introspection_xml = get_bus_xml(busData);
    auto introspection_data = g_dbus_node_info_new_for_xml(introspection_xml.c_str(), nullptr);
    g_assert(introspection_data != nullptr);

    GDBusInterfaceVTable vt = {handle_method_call, handle_property_read, handle_property_write};
    GDBusInterfaceInfo** iface = introspection_data->interfaces;
    while (*iface) {
        GError* error = nullptr;
        auto registration_id = g_dbus_connection_register_object(cx, busData.object.path.to_utf8_string().c_str(),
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
        auto busId = g_bus_own_name(G_BUS_TYPE_SESSION, b.to_utf8_string().c_str(), G_BUS_NAME_OWNER_FLAGS_NONE,
            on_bus_acquired, on_name_acquired, on_name_lost,
            gateway, nullptr);
        data->nameIds.push_back(busId);
    }

    // Get the main loop ready
    data->loop = g_main_loop_new(nullptr, false);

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

void cb_next(IPCControllerImpl* impl) {
    impl->audioApi->next_song();
}

void cb_restart_song(IPCControllerImpl* impl) {
    impl->audioApi->restart_current_song();
}

void cb_restart_selection(IPCControllerImpl* impl) {
    impl->audioApi->restart_selection();
}



void cb_toggle_band(IPCControllerImpl* impl) {
    impl->audioApi->toggle_band_lock();
}

void cb_toggle_album(IPCControllerImpl* impl) {
    impl->audioApi->toggle_album_lock();
}

void cb_toggle_song(IPCControllerImpl* impl) {
    impl->audioApi->toggle_song_lock();
}

void cb_toggle_year(IPCControllerImpl* impl) {
    impl->audioApi->toggle_year_lock();
}

void cb_toggle_location(IPCControllerImpl* impl) {
    impl->audioApi->toggle_location_lock();
}

void cb_toggle_strategy(IPCControllerImpl* impl) {
    impl->audioApi->toggle_selection_strategy();
}


void cb_double_shot(IPCControllerImpl* impl) {
    impl->audioApi->enter_double_shot();
}

void cb_block_party(IPCControllerImpl* impl) {
    impl->audioApi->enter_block_party();
}

void cb_full_shuffle(IPCControllerImpl* impl) {
    impl->audioApi->play_full_shuffle();
}


// Used for when we are required to implement a method, but we don't want to actually do anything when the method is called.
void cb_noop(IPCControllerImpl*) {
}

void* cb_is_playing(IPCControllerImpl* impl) {
    return g_variant_new("b", impl->audioApi->get_status().isPlaying);
}

void* cb_audio_status(IPCControllerImpl* impl) {
    return serialize_audio_status(impl->audioApi->get_status());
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
     * Note: this "loop" is referring to looping over a playlist. Nothing to do with the glib thread's main loop.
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
    DBMethodData quit{"Quit"_us, cb_quit};
    DBMethodData next{"Next"_us, cb_next};
    DBMethodData pp{"PlayPause"_us, cb_toggle_play_pause};
    DBMethodData play{"Play"_us, cb_play};
    DBMethodData pause{"Pause"_us, cb_pause};
    DBMethodData stop{"Stop"_us, cb_pause};
    DBMethodData previous{"Previous"_us, cb_restart_song};
    DBMethodData restart{"RestartSelection"_us, cb_restart_selection};
    DBMethodData toggle_band{"ToggleBandLock"_us, cb_toggle_band};
    DBMethodData toggle_album{"ToggleAlbumLock"_us, cb_toggle_album};
    DBMethodData toggle_song{"ToggleSongLock"_us, cb_toggle_song};
    DBMethodData toggle_year{"ToggleYearLock"_us, cb_toggle_year};
    DBMethodData toggle_location{"ToggleLocationLock"_us, cb_toggle_location};
    DBMethodData toggle_strategy{"ToggleShuffleSequential"_us, cb_toggle_strategy};
    DBMethodData double_shot{"EnterDoubleShot"_us, cb_double_shot};
    DBMethodData block_party{"EnterBlockParty"_us, cb_block_party};
    DBMethodData full_shuffle{"EnterFullShuffle"_us, cb_full_shuffle};
    DBPropertyData audioStatus{"Status"_us, cb_audio_status, AUDIO_STATUS_TYPESPEC};

    DBInterface customIface{"su.thepeople.mcotp.player"_us, {audioStatus}, {
        quit,
        pp, play, pause, stop, previous, next, restart,
        toggle_band, toggle_album, toggle_song, toggle_year, toggle_location, toggle_strategy,
        double_shot, block_party, full_shuffle
    }};
    DBObject customObject{"/player"_us, {customIface}};
    DBBus customBus{"su.thepeople.mcotp.player"_us, customObject};

    DBMethodData raise{"Raise"_us, cb_noop};
    DBPropertyData canQuit{"CanQuit"_us, cb_true, "b"_us};
    DBPropertyData fullscreen{"Fullscreen"_us, cb_false, "b"_us, true}; // TODO: should be writable
    DBPropertyData canSetFullscreen{"CanSetFullscreen"_us, cb_false, "b"_us};
    DBPropertyData canRaise{"CanRaise"_us, cb_false, "b"_us};
    DBPropertyData hasTracklist{"HasTracklist"_us, cb_false, "b"_us};
    DBPropertyData identity{"Identity"_us, cb_identity, "s"_us};
    DBPropertyData desktopEntry{"DesktopEntry"_us, cb_desktop_entry, "s"_us};
    DBPropertyData supportedUriSchemes{"SupportedUriSchemes"_us, cb_empty_string_list, "as"_us};
    DBPropertyData supportedMimeTypes{"SupportedMimeTypes"_us, cb_empty_string_list, "as"_us};

    DBInterface mpBaseIface{"org.mpris.MediaPlayer2"_us,
        {canQuit, fullscreen, canSetFullscreen, canRaise, hasTracklist, identity, desktopEntry, supportedUriSchemes, supportedMimeTypes},
        {raise, quit}};

    DBMethodData seek{"Seek"_us, cb_noop, {"x"_us}};
    DBMethodData setPosition{"SetPosition"_us, cb_noop, {"o"_us, "x"_us}};
    DBMethodData openUri{"OpenUri"_us, cb_noop, {"s"_us}};
    DBPropertyData playbackStatus{"PlaybackStatus"_us, cb_playback_status, "s"_us};
    DBPropertyData loopStatus{"LoopStatus"_us, cb_loop_status, "s"_us, true};
    DBPropertyData rate{"Rate"_us, cb_rate, "d"_us, true};
    DBPropertyData shuffle{"Shuffle"_us, cb_true, "b"_us, true}; // TODO: fix after we get a real song provider
    DBPropertyData metadata{"Metadata"_us, cb_metadata, "a{sv}"_us};
    DBPropertyData volume{"Volume"_us, cb_rate, "d"_us, true}; // We only ever use 100% volume (same as rate)
    DBPropertyData position{"Position"_us, cb_position, "x"_us};
    DBPropertyData minRate{"MinimumRate"_us, cb_rate, "d"_us};
    DBPropertyData maxRate{"MaximumRate"_us, cb_rate, "d"_us};
    DBPropertyData canGoNext{"CanGoNext"_us, cb_true, "b"_us};
    DBPropertyData canGoPrevious{"CanGoPrevious"_us, cb_true, "b"_us};
    DBPropertyData canPlay{"CanPlay"_us, cb_true, "b"_us};
    DBPropertyData canPause{"CanPause"_us, cb_true, "b"_us};
    DBPropertyData canSeek{"CanSeek"_us, cb_false, "b"_us};
    DBPropertyData canControl{"CanControl"_us, cb_true, "b"_us};


    DBInterface mpPlayerIface{"org.mpris.MediaPlayer2.Player"_us,
        {playbackStatus, loopStatus, rate, shuffle, metadata, volume, position, minRate, maxRate, canGoNext, canGoPrevious, canPlay, canPause, canSeek, canControl},
        {next, previous, pause, pp, stop, play, seek, setPosition, openUri}};
    DBObject mpBaseObj{"/org/mpris/MediaPlayer2"_us, {mpBaseIface, mpPlayerIface}};
    DBBus mpBus{"org.mpris.MediaPlayer2.mcotp"_us, mpBaseObj};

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
