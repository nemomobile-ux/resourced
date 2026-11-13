find_package(Qt6 REQUIRED COMPONENTS Core)
add_library(timestamp SHARED timestamp.cpp ${CMAKE_SOURCE_DIR}/src/plugin/resourceplugin.h)
target_include_directories(timestamp PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(timestamp PRIVATE Qt6::Core Qt6::DBus)
set_target_properties(timestamp PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)
install(TARGETS timestamp LIBRARY DESTINATION /usr/lib/resourced/plugins)