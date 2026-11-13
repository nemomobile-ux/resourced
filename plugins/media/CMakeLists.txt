find_package(Qt6 REQUIRED COMPONENTS Core DBus)
add_library(media SHARED media.cpp media.h)
target_include_directories(media PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(media PRIVATE Qt6::Core Qt6::DBus)
set_target_properties(media PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)
install(TARGETS media LIBRARY DESTINATION /usr/lib/resourced/plugins)