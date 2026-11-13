find_package(Qt6 REQUIRED COMPONENTS Core)
add_library(delay SHARED delay.cpp delay.h)
target_include_directories(delay PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(delay PRIVATE Qt6::Core)
set_target_properties(delay PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)
install(TARGETS delay LIBRARY DESTINATION /usr/lib/resourced/plugins)