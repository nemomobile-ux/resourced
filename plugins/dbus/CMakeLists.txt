find_package(Qt6 REQUIRED COMPONENTS Core DBus)
add_library(dbus SHARED dbus.cpp)
target_include_directories(dbus PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(dbus PRIVATE Qt6::Core Qt6::DBus)
set_target_properties(dbus PROPERTIES
    PREFIX "lib"
    NO_SONAME 1)
install(TARGETS dbus LIBRARY DESTINATION /usr/lib/resourced/plugins)