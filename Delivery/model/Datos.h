#pragma once
#include <map>
#include "Entidades.h"
#include "Orden.h"

// Contenedor en memoria de todo el modelo (STL: std::map ordenado por id)
struct Datos {
    std::map<int, Cliente> clientes;
    std::map<int, Establecimiento> establecimientos;
    std::map<int, Mensajero> mensajeros;
    std::map<int, Orden> ordenes;

    void limpiar() { clientes.clear(); establecimientos.clear(); mensajeros.clear(); ordenes.clear(); }
};
