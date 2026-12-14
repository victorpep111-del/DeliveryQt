#pragma once
#include <numeric>
#include <vector>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include "Tipos.h"

struct LineaOrden {
    int idItem = 0;
    QString nombre;
    double precio = 0.0;
    int cantidad = 0;

    double importe() const { return precio * cantidad; }
    QJsonObject aJson() const {
        QJsonObject o;
        o["idItem"] = idItem; o["nombre"] = nombre; o["precio"] = precio; o["cantidad"] = cantidad;
        return o;
    }
    static LineaOrden desdeJson(const QJsonObject& o) {
        LineaOrden l;
        l.idItem = o["idItem"].toInt(); l.nombre = o["nombre"].toString();
        l.precio = o["precio"].toDouble(); l.cantidad = o["cantidad"].toInt();
        return l;
    }
};

struct EventoHistorial {
    QString fecha, texto;
    QJsonObject aJson() const {
        QJsonObject o;
        o["fecha"] = fecha; o["texto"] = texto;
        return o;
    }
    static EventoHistorial desdeJson(const QJsonObject& o) {
        EventoHistorial e;
        e.fecha = o["fecha"].toString(); e.texto = o["texto"].toString();
        return e;
    }
};

// Ciclo de vida: Pendiente -> Preparando -> En camino -> Entregado
class Orden {
public:
    Orden() = default;
    Orden(int id, int idCliente, int idEstablecimiento)
        : id_(id), idCliente_(idCliente), idEstablecimiento_(idEstablecimiento) {}

    int id() const { return id_; }
    int idCliente() const { return idCliente_; }
    int idEstablecimiento() const { return idEstablecimiento_; }
    int idMensajero() const { return idMensajero_; }
    bool tieneMensajero() const { return idMensajero_ != 0; }
    EstadoOrden estado() const { return estado_; }
    double distanciaKm() const { return distanciaKm_; }
    double tarifaEnvio() const { return tarifaEnvio_; }
    const std::vector<LineaOrden>& lineas() const { return lineas_; }
    const std::vector<EventoHistorial>& historial() const { return historial_; }

    void agregarLinea(const LineaOrden& l) { lineas_.push_back(l); }
    void definirEnvio(double km, double tarifa) { distanciaKm_ = km; tarifaEnvio_ = tarifa; }
    void asignarMensajero(int idMensajero) { idMensajero_ = idMensajero; }
    void setEstado(EstadoOrden e) { estado_ = e; }
    bool avanzarEstado() {
        if (estado_ == EstadoOrden::Entregado) return false;
        estado_ = static_cast<EstadoOrden>(static_cast<int>(estado_) + 1);
        return true;
    }
    void agregarEvento(const QString& texto) {
        historial_.push_back({QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"), texto});
    }
    void agregarEvento(const QString& fecha, const QString& texto) { historial_.push_back({fecha, texto}); }

    double subtotal() const {   // algoritmo STL: std::accumulate
        return std::accumulate(lineas_.begin(), lineas_.end(), 0.0,
                               [](double acc, const LineaOrden& l) { return acc + l.importe(); });
    }
    double total() const { return subtotal() + tarifaEnvio_; }

    QJsonObject aJson() const {
        QJsonObject o;
        o["id"] = id_; o["idCliente"] = idCliente_; o["idEstablecimiento"] = idEstablecimiento_;
        o["idMensajero"] = idMensajero_; o["estado"] = static_cast<int>(estado_);
        o["distanciaKm"] = distanciaKm_; o["tarifaEnvio"] = tarifaEnvio_;
        QJsonArray ls, hs;
        for (const LineaOrden& l : lineas_) ls.append(l.aJson());
        for (const EventoHistorial& h : historial_) hs.append(h.aJson());
        o["lineas"] = ls; o["historial"] = hs;
        return o;
    }
    static Orden desdeJson(const QJsonObject& o) {
        Orden r(o["id"].toInt(), o["idCliente"].toInt(), o["idEstablecimiento"].toInt());
        r.idMensajero_ = o["idMensajero"].toInt();
        r.estado_ = static_cast<EstadoOrden>(o["estado"].toInt());
        r.definirEnvio(o["distanciaKm"].toDouble(), o["tarifaEnvio"].toDouble());
        const QJsonArray ls = o["lineas"].toArray(), hs = o["historial"].toArray();
        for (const QJsonValue& v : ls) r.agregarLinea(LineaOrden::desdeJson(v.toObject()));
        for (const QJsonValue& v : hs) r.historial_.push_back(EventoHistorial::desdeJson(v.toObject()));
        return r;
    }

private:
    int id_ = 0, idCliente_ = 0, idEstablecimiento_ = 0, idMensajero_ = 0;
    EstadoOrden estado_ = EstadoOrden::Pendiente;
    double distanciaKm_ = 0.0, tarifaEnvio_ = 0.0;
    std::vector<LineaOrden> lineas_;
    std::vector<EventoHistorial> historial_;
};
