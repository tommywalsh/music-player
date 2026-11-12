add_compile_options(
    --std=c++20 -g
)

include_directories(
    .
)

add_subdirectory(audio)
add_subdirectory(collection)
add_subdirectory(database)
add_subdirectory(dbus)
add_subdirectory(ui)
add_subdirectory(utils)


add_subdirectory(applications/player)
