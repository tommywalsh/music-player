
add_library("collection"
    OBJECT
        MusicCollection.cpp
)

target_link_libraries("collection"
    "utils"
    "database"
)
