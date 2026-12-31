cmake_minimum_required(VERSION 3.10.0)

project(booster-nemo
    VERSION 1.0.0
    DESCRIPTION "Glacier application launch booster")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FindPkgConfig)
include(GNUInstallDirs)

option(USE_SYSTEMD "Install systemd user units" ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick)
find_package(PkgConfig REQUIRED)

pkg_check_modules(APPLAUNCHERD applauncherd REQUIRED IMPORTED_TARGET)
pkg_check_modules(QDECLBOOST qdeclarative6-boostable REQUIRED)

# MDeclarativeCache headers
include_directories(${CMAKE_CURRENT_SOURCE_DIR}
                    ${QDECLBOOST_INCLUDE_DIRS})

set(SRC nemobooster.cpp)

add_executable(booster-nemo ${SRC})

target_link_libraries(booster-nemo
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    PkgConfig::APPLAUNCHERD
    mdeclarativecache6)

install(TARGETS booster-nemo
    DESTINATION ${CMAKE_INSTALL_FULL_LIBEXECDIR}/mapplauncherd/)

# Post-link helper for boostable applications: clears the DF_1_PIE bit
# so that boosters can dlopen() the binary. Applications call it from
# their build after linking with the qt6-boostable pkg-config flags.
add_executable(clearpie tools/clearpie.c)
install(TARGETS clearpie
    DESTINATION ${CMAKE_INSTALL_FULL_BINDIR})

install(FILES qml/booster-nemo-preload.qml
    DESTINATION ${CMAKE_INSTALL_FULL_DATAROOTDIR}/mapplauncherd)

if(USE_SYSTEMD)
    install(FILES systemd/booster-nemo@.service
        DESTINATION ${CMAKE_INSTALL_PREFIX}/lib/systemd/user)
endif()
