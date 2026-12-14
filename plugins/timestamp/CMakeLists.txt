find_package(Qt6 REQUIRED COMPONENTS Core)
add_library(timestamp SHARED timestamp.cpp)
target_include_directories(timestamp PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(timestamp PRIVATE Qt6::Core Qt6::DBus)
set_target_properties(timestamp PROPERTIES
    PREFIX "lib"
    NO_SONAME 1)
install(TARGETS timestamp LIBRARY DESTINATION /usr/lib/resourced/plugins)