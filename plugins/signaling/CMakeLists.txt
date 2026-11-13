find_package(Qt6 REQUIRED COMPONENTS Core)
add_library(signaling SHARED signaling.cpp signaling.h)
target_include_directories(signaling PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(signaling PRIVATE Qt6::Core)
set_target_properties(signaling PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)
install(TARGETS signaling LIBRARY DESTINATION /usr/lib/resourced/plugins)