cmake_minimum_required(VERSION 3.16)
project(WeightBalance LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Librería del núcleo de cálculo (carpeta utils)
add_library(wbcore utils/wb_core.cpp utils/wb_core.hpp utils/wb_units.hpp)
target_include_directories(wbcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/utils)

# Ejecutable de prueba (carpeta src)
add_executable(test_core src/test_core.cpp)
target_link_libraries(test_core PRIVATE wbcore)

if(MINGW)
    target_link_options(test_core PRIVATE -static -static-libgcc -static-libstdc++)
endif()