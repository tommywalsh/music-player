
add_executable("music-player"
    main.cpp
    desktop.cpp
)

target_link_libraries("music-player"
    "audio"
    "collection"
    "database"
    "dbus_server"
    "dbus_shared"
    "ui"
    "utils"
)

add_executable("music-server"
    main.cpp
    server.cpp
)
target_link_libraries("music-server"
    "audio"
    "collection"
    "database"
    "dbus_server"
    "dbus_shared"
    "ui"
    "utils"
)
