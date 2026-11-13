find_package(Qt6 REQUIRED COMPONENTS Core DBus)

add_library(telephony SHARED telephony.cpp telephony.h)
target_include_directories(telephony PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(telephony PRIVATE Qt6::Core Qt6::DBus)

set_target_properties(telephony PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)

install(TARGETS telephony LIBRARY DESTINATION /usr/lib/resourced/plugins)
