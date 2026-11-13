find_package(Qt6 REQUIRED COMPONENTS Core DBus)
add_library(auth SHARED auth.cpp auth.h)
target_include_directories(auth PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(auth PRIVATE Qt6::Core Qt6::DBus)
set_target_properties(auth PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)
install(TARGETS auth LIBRARY DESTINATION /usr/lib/resourced/plugins)