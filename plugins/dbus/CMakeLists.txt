find_package(Qt6 REQUIRED COMPONENTS Core DBus)
add_library(dbus SHARED dbus.cpp dbus.h)
target_include_directories(dbus PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(dbus PRIVATE Qt6::Core Qt6::DBus)
set_target_properties(dbus PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)
install(TARGETS dbus LIBRARY DESTINATION /usr/lib/resourced/plugins)