
add_executable(music-player
    main.cpp
    desktop.cpp
)

target_link_libraries(music-player
    active
    dbus_server
    dbus_shared
    frontend_turbo
    utils
)

add_executable("music-server"
    main.cpp
    server.cpp
)
target_link_libraries("music-server"
    active
    "dbus_server"
    "dbus_shared"
    "utils"
)
