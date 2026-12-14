#pragma once
// Funcionalidad adicional 2: SERIALIZACIÓN / DESERIALIZACIÓN de objetos a JSON
#include <QString>
#include "Datos.h"

class Respaldo {
public:
    static bool exportar(const QString& ruta, const Datos& datos, QString* error);
    static bool importar(const QString& ruta, Datos& datos, QString* error);
};
