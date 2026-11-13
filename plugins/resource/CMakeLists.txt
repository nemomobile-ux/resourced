find_package(Qt6 REQUIRED COMPONENTS Core DBus)

add_library(resource SHARED resource.cpp resource.h)
target_include_directories(resource PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(resource PRIVATE Qt6::Core Qt6::DBus)

set_target_properties(resource PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)

install(TARGETS resource LIBRARY DESTINATION /usr/lib/resourced/plugins)
