
add_library("ui"
    OBJECT
    Appearance.cpp
    Basics.cpp
    Button.cpp
    Commands.cpp
    Explorer.cpp
    Group.cpp
    Icon.cpp
    Label.cpp
    UIController.cpp
    UITurbo.cpp
    Window.cpp
)

target_link_libraries("ui"
    PRIVATE
    "audio"
    "collection"
    "utils"
)

target_include_directories(ui PUBLIC ../../3p/tvision/include)
target_link_directories(ui PUBLIC ../../3p/tvision/lib)
target_link_libraries(ui PUBLIC tvision ncurses)
