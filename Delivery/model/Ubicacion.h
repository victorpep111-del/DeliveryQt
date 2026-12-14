#pragma once
#include <cmath>
#include <QJsonObject>
#include <QString>
#include "Tipos.h"

// Posición GPS simulada (latitud/longitud en grados)
struct Ubicacion {
    double latitud = 0.0, longitud = 0.0;

    Ubicacion() = default;
    Ubicacion(double lat, double lon) : latitud(lat), longitud(lon) {}

    double distanciaKm(const Ubicacion& otra) const {
        return std::hypot(latitud - otra.latitud, longitud - otra.longitud) * Config::KM_POR_GRADO;
    }
    bool esValida() const { return latitud >= -90 && latitud <= 90 && longitud >= -180 && longitud <= 180; }
    QString texto() const {
        return QString("(%1, %2)").arg(latitud, 0, 'f', 5).arg(longitud, 0, 'f', 5);
    }

    // Serialización / deserialización
    QJsonObject aJson() const {
        QJsonObject o;
        o["lat"] = latitud;
        o["lon"] = longitud;
        return o;
    }
    static Ubicacion desdeJson(const QJsonObject& o) {
        return Ubicacion(o["lat"].toDouble(), o["lon"].toDouble());
    }
};
