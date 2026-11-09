
add_executable("music-player"
    "main.cpp"
)

target_link_libraries("music-player"
    "audio"
    "collection"
    "database"
    "ipc"
    "ui"
    "utils"
)
