find_package(Qt6 REQUIRED COMPONENTS Core DBus)

add_library(dbus_signal SHARED dbus_signal.cpp dbus_signal.h)
target_include_directories(dbus_signal PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(dbus_signal PRIVATE Qt6::Core Qt6::DBus)

set_target_properties(dbus_signal PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)

install(TARGETS dbus_signal LIBRARY DESTINATION /usr/lib/resourced/plugins)
