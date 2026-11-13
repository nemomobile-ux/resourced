find_package(Qt6 REQUIRED COMPONENTS Core)
add_library(profile SHARED profile.cpp profile.h)
target_include_directories(profile PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(profile PRIVATE Qt6::Core)
set_target_properties(profile PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)
install(TARGETS profile LIBRARY DESTINATION /usr/lib/resourced/plugins)