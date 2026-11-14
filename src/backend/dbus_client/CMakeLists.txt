include_directories(.)

add_library(dbus_client
    STATIC
    DBusClient.cpp
    DBusCollection.cpp
    DBusPlayer.cpp
    Deserialize.cpp
)

target_link_libraries(dbus_client
    dbus_shared
)
