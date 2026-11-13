find_package(Qt6 REQUIRED COMPONENTS Core DBus)

add_library(route SHARED route.cpp route.h)
target_include_directories(route PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(route PRIVATE Qt6::Core Qt6::DBus)

set_target_properties(route PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)

install(TARGETS route LIBRARY DESTINATION /usr/lib/resourced/plugins)
