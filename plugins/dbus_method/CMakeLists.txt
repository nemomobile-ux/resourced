find_package(Qt6 REQUIRED COMPONENTS Core DBus)

add_library(dbus_method SHARED dbus_method.cpp dbus_method.h)
target_include_directories(dbus_method PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(dbus_method PRIVATE Qt6::Core Qt6::DBus)

set_target_properties(dbus_method PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)

install(TARGETS dbus_method LIBRARY DESTINATION /usr/lib/resourced/plugins)
