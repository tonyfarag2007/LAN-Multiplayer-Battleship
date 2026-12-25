cmake_minimum_required(VERSION 3.24)
project(Battleship_GUI)

set(CMAKE_CXX_STANDARD 17)

add_executable(Battleship_GUI
        Network.cpp
        Network.h
)

add_executable(NetworkingTest
        NetworkingTest.cpp
        Network.cpp
        Network.h
)

set(SFML_STATIC_LIBRARIES TRUE)
set(SFML_DIR C:/mingw64-sfml/SFML-3.1.0/lib/cmake/SFML)
find_package(SFML COMPONENTS Window Graphics Audio Network REQUIRED)
configure_file(
        ${CMAKE_SOURCE_DIR}/AsapSharp.ttf
        ${CMAKE_BINARY_DIR}/AsapSharp.ttf
        COPYONLY
)
configure_file(
        ${CMAKE_SOURCE_DIR}/water.png
        ${CMAKE_BINARY_DIR}/water.png
        COPYONLY
)
configure_file(
        ${CMAKE_SOURCE_DIR}/size1.png
        ${CMAKE_BINARY_DIR}/size1.png
        COPYONLY
)
configure_file(
        ${CMAKE_SOURCE_DIR}/size2.png
        ${CMAKE_BINARY_DIR}/size2.png
        COPYONLY
)
configure_file(
        ${CMAKE_SOURCE_DIR}/size3.png
        ${CMAKE_BINARY_DIR}/size3.png
        COPYONLY
)
configure_file(
        ${CMAKE_SOURCE_DIR}/size4.png
        ${CMAKE_BINARY_DIR}/size4.png
        COPYONLY
)
configure_file(
        ${CMAKE_SOURCE_DIR}/size5.png
        ${CMAKE_BINARY_DIR}/size5.png
        COPYONLY
)
configure_file(
        ${CMAKE_SOURCE_DIR}/button_click.ogg
        ${CMAKE_BINARY_DIR}/button_click.ogg
        COPYONLY
)
configure_file(
        ${CMAKE_SOURCE_DIR}/attack_miss.ogg
        ${CMAKE_BINARY_DIR}/attack_miss.ogg
        COPYONLY
)
configure_file(
        ${CMAKE_SOURCE_DIR}/attack_hit.ogg
        ${CMAKE_BINARY_DIR}/attack_hit.ogg
        COPYONLY
)
configure_file(
        ${CMAKE_SOURCE_DIR}/ship_sunk.ogg
        ${CMAKE_BINARY_DIR}/ship_sunk.ogg
        COPYONLY
)

target_link_libraries(Battleship_GUI SFML::Window SFML::Graphics SFML::Audio SFML::Network)
target_link_libraries(NetworkingTest SFML::Window SFML::Graphics SFML::Audio SFML::Network)

# Statically link the MinGW runtime so the exe has no external DLL dependencies
target_link_options(Battleship_GUI PRIVATE -static -static-libgcc -static-libstdc++)
target_link_options(NetworkingTest PRIVATE -static -static-libgcc -static-libstdc++)