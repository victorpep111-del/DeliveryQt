#pragma once
// Constantes del negocio y tipos básicos (mismas reglas de la versión 1 en consola)
#include <QString>

namespace Config {
inline constexpr double TARIFA_BASE   = 3.0;   // tarifa fija de envío
inline constexpr double COSTO_POR_KM  = 1.5;   // costo por kilómetro
inline constexpr double TARIFA_MINIMA = 5.0;   // la tarifa nunca baja de este valor
inline constexpr double KM_POR_GRADO  = 111.0; // conversión grados -> km (simulación GPS)
}

enum class EstadoOrden { Pendiente = 0, Preparando = 1, EnCamino = 2, Entregado = 3 };

inline QString nombreEstado(EstadoOrden e) {
    switch (e) {
    case EstadoOrden::Pendiente:  return QStringLiteral("Pendiente");
    case EstadoOrden::Preparando: return QStringLiteral("Preparando");
    case EstadoOrden::EnCamino:   return QStringLiteral("En camino");
    case EstadoOrden::Entregado:  return QStringLiteral("Entregado");
    }
    return QString();
}

inline QString dinero(double valor) { return QStringLiteral("S/ ") + QString::number(valor, 'f', 2); }

// Resultado uniforme de las operaciones del controlador (la vista decide cómo mostrarlo)
struct Resultado {
    bool ok = false;
    QString mensaje;
    int id = 0;
    static Resultado exito(const QString& m, int id = 0) { return {true, m, id}; }
    static Resultado fallo(const QString& m) { return {false, m, 0}; }
};
