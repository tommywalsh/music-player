
add_executable(music-player-standalone
    main.cpp
    desktop.cpp
)

target_link_libraries(music-player-standalone
    active
    dbus_server
    frontend_turbo
    utils
)

add_executable(music-server
    main.cpp
    server.cpp
)
target_link_libraries(music-server
    active
    dbus_server
    utils
)

add_executable(music-client
    main.cpp
    client.cpp
)

target_link_libraries(music-client
    dbus_client
    frontend_turbo
    utils
)
