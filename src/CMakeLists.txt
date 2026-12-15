find_package(Qt6 REQUIRED COMPONENTS Core DBus)

set(SRCS
    main.cpp
    core/resourcemanager.cpp
    core/resourceclient.cpp
    dbus/clientadaptor.cpp
    dbus/manageradaptor.cpp
    factstore/factstore.cpp
    plugin/pluginmanager.cpp
    policy/securitypolicy.cpp
    policy/prioritypolicy.cpp
    util/logger.cpp
)

set(HEADERS
    core/resourcemanager.h
    core/resourceclient.h
    dbus/manageradaptor.h
    dbus/clientadaptor.h
    factstore/factstore.h
    plugin/pluginmanager.h
    plugin/resourcedplugin.h
    plugin/resourceplugin.h
    policy/securitypolicy.h
    policy/prioritypolicy.h
    util/logger.h)

add_executable(resourced
    ${SRCS}
    ${HEADERS}
    ${GENERATED_SOURCES}
)

set_target_properties(resourced PROPERTIES ENABLE_EXPORTS ON)

target_include_directories(resourced PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
)
find_path(QDBUSMESSAGE_P_H qdbusmessage_p.h
    HINTS ${Qt6DBus_INCLUDE_DIRS}
    PATH_SUFFIXES
        QtDBus/${Qt6DBus_VERSION}/QtDBus/private
        QtDBus/private
)
if(QDBUSMESSAGE_P_H)
    set(_qdbus_private_dir "${QDBUSMESSAGE_P_H}")
    get_filename_component(_qdbus_dir "${_qdbus_private_dir}" DIRECTORY)
    get_filename_component(_qdbus_base "${_qdbus_dir}" DIRECTORY)
    target_include_directories(resourced PRIVATE "${_qdbus_base}" "${_qdbus_dir}" "${_qdbus_private_dir}")
endif()

find_path(QGLOBAL_P_H qglobal_p.h
    HINTS ${Qt6Core_INCLUDE_DIRS}
    PATH_SUFFIXES
        QtCore/${Qt6Core_VERSION}/QtCore/private
        QtCore/private
)
if(QGLOBAL_P_H)
    set(_qcore_private_dir "${QGLOBAL_P_H}")
    get_filename_component(_qcore_dir "${_qcore_private_dir}" DIRECTORY)
    get_filename_component(_qcore_base "${_qcore_dir}" DIRECTORY)
    target_include_directories(resourced PRIVATE "${_qcore_base}" "${_qcore_dir}" "${_qcore_private_dir}")
endif()

target_link_libraries(resourced
    Qt6::Core
    Qt6::DBus
)

install(TARGETS resourced
    LIBRARY DESTINATION ${CMAKE_INSTALL_BINDIR}
)
