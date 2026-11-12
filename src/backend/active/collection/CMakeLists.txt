
add_library(active_collection
    STATIC
    MusicCollection.cpp
)

target_link_libraries(active_collection
    utils
    active_database
)
