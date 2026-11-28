# WnB-GUI-Aero
# Peso y Balance para Aviación (W&B)

Aplicación de escritorio para calcular peso y centro de gravedad (CG) de una aeronave a partir del pesaje en balanzas. Hecha en C++17 con una interfaz gráfica en Qt 6.

> **Aviso:** proyecto de uso personal y en desarrollo. Los datos deben provenir siempre del manual de vuelo y del informe de pesaje oficial de cada aeronave. Esta herramienta no reemplaza un documento de despacho.

## Características actuales

### Núcleo de cálculo (`utils/`)
- Librería en C++ estándar, **sin dependencias de Qt**, y testeable por separado.
- Cálculo de **peso vacío y CG** a partir de las lecturas de las tres ruedas (principal izquierda, principal derecha y auxiliar).
- Soporte para dos configuraciones de tren de aterrizaje: **triciclo** y **convencional (rueda de cola)**.
- Cálculo de peso y CG finales sumando **estaciones de carga** (peso × brazo).
- Verificación de límites de peso por estación.
- Estructura de **envelope** (polígono peso/CG) con comprobación de punto dentro del polígono (ray casting, borde incluido).
- Conversión de combustible de litros a kg según la densidad.
- Conversión de unidades métricas e imperiales (kg/lb, mm/in, momentos). Internamente todo se guarda en **kg y mm**.

### Interfaz gráfica (`gui/`)
- **Primera ventana:** selección de la configuración del tren de aterrizaje, con una descripción de cada una.
- **Segunda ventana:** ingreso de datos y cálculo.
  - **Información general del pesado:** modelo de balanza, fecha, modelo de aeronave, matrícula (se convierte a mayúsculas) y persona a cargo.
  - **Pesaje:** peso y brazo de cada rueda.
  - **Elementos adicionales:** lista con scroll de alto fijo, donde se agregan y quitan filas (descripción, peso y brazo) para sumar imprevistos al cálculo final.
  - **Selector de unidades** métrico/imperial, con conversión automática de todos los campos.
  - El cálculo se ejecuta solo al presionar **Calcular**; si se modifica un dato, el resultado anterior se borra.
  - El resultado muestra peso y CG vacíos y finales, y el momento, en **ambos sistemas de unidades**.

## Estructura del proyecto

```
├── CMakeLists.txt
├── utils/              # núcleo de cálculo (sin Qt)
│   ├── wb_core.hpp
│   ├── wb_core.cpp
│   └── wb_units.hpp    # conversión de unidades
├── src/
│   └── test_core.cpp   # test de consola del núcleo
└── gui/                # interfaz Qt 6 Widgets
    ├── main.cpp
    ├── mainwindow.hpp
    └── mainwindow.cpp
```

## Requisitos

- Compilador con soporte de C++17 (desarrollado con MinGW 64-bit).
- CMake 3.16 o superior.
- Qt 6 (Widgets). Desarrollado con Qt 6.12.1 y Qt Creator.

## Compilación

```bash
cmake -S . -B build
cmake --build build
```

Se generan dos ejecutables:

- `test_core`: pruebas del núcleo por consola.
- `wb_gui`: la aplicación con interfaz gráfica.

En Windows, para ejecutar `wb_gui.exe` fuera de Qt Creator hay que copiar las DLL de Qt junto al ejecutable con `windeployqt6 wb_gui.exe`.

## Hoja de ruta

- [ ] Carga del envelope de cada aeronave y comparación del resultado con sus límites.
- [ ] Gráfico del envelope con el punto de CG.
- [ ] Tabla de estaciones de carga (pilotos, combustible, equipaje) con brazos propios.
- [ ] Guardado y carga de aeronaves y pesajes en JSON.
- [ ] Informe en PDF.
- [ ] Más configuraciones de tren de aterrizaje.