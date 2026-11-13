find_package(Qt6 REQUIRED COMPONENTS Core Network)
add_library(console SHARED console.cpp ${CMAKE_SOURCE_DIR}/src/plugin/resourceplugin.h)
target_include_directories(console PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(console PRIVATE Qt6::Core Qt6::Network)
set_target_properties(console PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)
install(TARGETS console LIBRARY DESTINATION /usr/lib/resourced/plugins)