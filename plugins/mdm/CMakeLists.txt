find_package(Qt6 REQUIRED COMPONENTS Core DBus)

add_library(mdm SHARED mdm.cpp mdm.h)
target_include_directories(mdm PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(mdm PRIVATE Qt6::Core Qt6::DBus)

set_target_properties(mdm PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)

install(TARGETS mdm LIBRARY DESTINATION /usr/lib/resourced/plugins)
