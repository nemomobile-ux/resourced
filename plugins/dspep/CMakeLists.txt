find_package(Qt6 REQUIRED COMPONENTS Core)

add_library(dspep SHARED dspep.cpp dspep.h)
target_include_directories(dspep PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(dspep PRIVATE Qt6::Core)

set_target_properties(dspep PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)

install(TARGETS dspep LIBRARY DESTINATION /usr/lib/resourced/plugins)
