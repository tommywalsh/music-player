
add_library(frontend_turbo
    STATIC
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

target_link_libraries(frontend_turbo
    PRIVATE
    "utils"
)

target_include_directories(frontend_turbo PUBLIC ../../../3p/tvision/include)
target_link_directories(frontend_turbo PUBLIC ../../../3p/tvision/lib)
target_link_libraries(frontend_turbo PUBLIC tvision ncurses)
