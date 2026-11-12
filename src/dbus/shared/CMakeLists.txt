
find_program(
    dbusgen
    NAMES gdbus-codegen
)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/generated/mcotp.c ${CMAKE_CURRENT_SOURCE_DIR}/generated/mcotp.h
    COMMAND ${dbusgen} --interface-prefix su.thepeople.mcotp --generate-c-code ${CMAKE_CURRENT_SOURCE_DIR}/generated/mcotp ${CMAKE_CURRENT_SOURCE_DIR}/mcotp.xml
    MAIN_DEPENDENCY ${CMAKE_CURRENT_SOURCE_DIR}/mcotp.xml
)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/generated/mpris.c ${CMAKE_CURRENT_SOURCE_DIR}/generated/mpris.h
    COMMAND ${dbusgen} --interface-prefix org.mpris --generate-c-code ${CMAKE_CURRENT_SOURCE_DIR}/generated/mpris ${CMAKE_CURRENT_SOURCE_DIR}/mpris.xml
    MAIN_DEPENDENCY ${CMAKE_CURRENT_SOURCE_DIR}/mpris.xml
)

add_library(dbus_shared
    OBJECT
    generated/mcotp.c
    generated/mpris.c
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GSTREAMER REQUIRED gstreamer-1.0)
pkg_check_modules(GIO REQUIRED gio-2.0)
target_include_directories(dbus_shared PUBLIC ${GSTREAMER_INCLUDE_DIRS} ${GIO_INCLUDE_DIRS})
target_link_libraries(dbus_shared ${GSTREAMER_LIBRARIES} ${GIO_LIBRARIES})
target_compile_options(dbus_shared PUBLIC ${GSTREAMER_CFLAGS_OTHER} ${GIO_CFLAGS_OTHER})
