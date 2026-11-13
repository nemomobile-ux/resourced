find_package(Qt6 REQUIRED COMPONENTS Core)

add_library(fsif SHARED fsif.cpp fsif.h ${CMAKE_SOURCE_DIR}/src/factstore/factstore.cpp ${CMAKE_SOURCE_DIR}/src/factstore/factstore.h)
target_include_directories(fsif PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(fsif PRIVATE Qt6::Core)

set_target_properties(fsif PROPERTIES
    PREFIX "lib"
    VERSION 0.0.1
    SOVERSION 0)

install(TARGETS fsif LIBRARY DESTINATION /usr/lib/resourced/plugins)
