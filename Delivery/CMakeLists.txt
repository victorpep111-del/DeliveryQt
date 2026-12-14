cmake_minimum_required(VERSION 3.16)
project(DeliveryQt LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(DeliveryQt
    main.cpp
    mainwindow.ui
    sqlite/sqlite3.c
    sqlite/sqlite3.h
    model/BaseDatos.cpp model/BaseDatos.h
    model/Repositorio.cpp model/Repositorio.h
    model/Respaldo.cpp model/Respaldo.h
    model/Datos.h model/Entidades.h model/Orden.h model/Tipos.h model/Ubicacion.h model/Usuario.h
    controller/DeliveryController.cpp
    view/LoginDialog.cpp view/LoginDialog.h
    view/MainWindow.cpp view/MainWindow.h
    view/MapaWidget.cpp view/MapaWidget.h
)

target_include_directories(DeliveryQt PRIVATE . sqlite model controller view)
target_compile_definitions(DeliveryQt PRIVATE SQLITE_OMIT_LOAD_EXTENSION)
target_link_libraries(DeliveryQt PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)