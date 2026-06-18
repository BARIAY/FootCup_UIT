cmake_minimum_required(VERSION 3.10)
project(FootCupUIT)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

find_package(SFML 2.5 COMPONENTS graphics audio window system REQUIRED)
include_directories(src)

if(MSVC)
    add_compile_options(/EHsc)
    string(REPLACE "/Zi" "/ZI" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/Zi" "/ZI" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
endif()

set(SOURCES
    src/main.cpp
    src/Application.cpp src/Application.h
    src/Match.cpp src/Match.h
    src/Equipe.cpp src/Equipe.h
    src/Poule.cpp src/Poule.h
    src/InputBox.cpp src/InputBox.h
    src/PhaseFinale.cpp src/PhaseFinale.h  # <--- NOUVEAU
)

add_executable(FootCupUIT ${SOURCES})
target_link_libraries(FootCupUIT sfml-graphics sfml-audio sfml-window sfml-system)