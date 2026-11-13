find_package(Qt6 REQUIRED COMPONENTS Core)
add_library(accessories SHARED accessories.cpp accessories.h)
target_include_directories(accessories PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(accessories PRIVATE Qt6::Core)
set_target_properties(accessories PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)
install(TARGETS accessories LIBRARY DESTINATION /usr/lib/resourced/plugins)