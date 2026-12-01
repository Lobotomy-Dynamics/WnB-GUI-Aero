cmake_minimum_required(VERSION 3.16)
project(WeightBalance VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Soporte de recursos de Windows (icono y datos de versión del .exe)
if(WIN32)
    enable_language(RC)
endif()

# ---------- Núcleo de cálculo (sin Qt) ----------
add_library(wbcore
    utils/wb_core.cpp
    utils/wb_core.hpp
    utils/wb_units.hpp
)
target_include_directories(wbcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/utils)

# ---------- Test de consola ----------
add_executable(test_core src/test_core.cpp)
target_link_libraries(test_core PRIVATE wbcore)
if(MINGW)
    target_link_options(test_core PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# ---------- Interfaz gráfica (Qt 6 Widgets) ----------
find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(wb_gui
    gui/main.cpp
    gui/mainwindow.hpp
    gui/mainwindow.cpp
    gui/gearview.cpp
    gui/gearview.hpp
)
target_compile_definitions(wb_gui PRIVATE APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(wb_gui PRIVATE wbcore Qt6::Widgets)

# Icono y datos de versión (solo Windows)
if(WIN32)
    target_sources(wb_gui PRIVATE resources/app.rc)
    target_include_directories(wb_gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/resources)
endif()

set_target_properties(wb_gui PROPERTIES
    OUTPUT_NAME "PesoYBalance"     # nombre del ejecutable (genera PesoYBalance.exe)
    AUTOMOC ON
    WIN32_EXECUTABLE ON
)