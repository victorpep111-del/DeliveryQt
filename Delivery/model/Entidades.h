#pragma once
// Jerarquía de entidades: Entidad (abstracta) -> Cliente, Establecimiento, Mensajero
#include <algorithm>
#include <vector>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include "Ubicacion.h"

struct ItemMenu {
    int id = 0;
    QString nombre;
    double precio = 0.0;

    QJsonObject aJson() const {
        QJsonObject o;
        o["id"] = id; o["nombre"] = nombre; o["precio"] = precio;
        return o;
    }
    static ItemMenu desdeJson(const QJsonObject& o) {
        ItemMenu i;
        i.id = o["id"].toInt(); i.nombre = o["nombre"].toString(); i.precio = o["precio"].toDouble();
        return i;
    }
};

class Entidad {
public:
    Entidad() = default;
    Entidad(int id, const QString& nombre, const Ubicacion& ub) : id_(id), nombre_(nombre), ubicacion_(ub) {}
    virtual ~Entidad() = default;

    int id() const { return id_; }
    const QString& nombre() const { return nombre_; }
    const Ubicacion& ubicacion() const { return ubicacion_; }
    void setUbicacion(const Ubicacion& u) { ubicacion_ = u; }

    virtual QString tipo() const = 0;                       // polimorfismo
    virtual QString descripcion() const { return tipo() + ": " + nombre_ + " " + ubicacion_.texto(); }
    virtual QJsonObject aJson() const {
        QJsonObject o;
        o["id"] = id_; o["nombre"] = nombre_; o["ubicacion"] = ubicacion_.aJson();
        return o;
    }

private:
    int id_ = 0;
    QString nombre_;
    Ubicacion ubicacion_;
};

class Cliente : public Entidad {
public:
    using Entidad::Entidad;
    QString tipo() const override { return QStringLiteral("Cliente"); }
    static Cliente desdeJson(const QJsonObject& o) {
        return Cliente(o["id"].toInt(), o["nombre"].toString(), Ubicacion::desdeJson(o["ubicacion"].toObject()));
    }
};

class Establecimiento : public Entidad {
public:
    using Entidad::Entidad;
    QString tipo() const override { return QStringLiteral("Establecimiento"); }

    const std::vector<ItemMenu>& menu() const { return menu_; }
    void agregarItem(const ItemMenu& item) { menu_.push_back(item); }
    const ItemMenu* buscarItem(int idItem) const {
        auto it = std::find_if(menu_.begin(), menu_.end(), [idItem](const ItemMenu& m) { return m.id == idItem; });
        return it == menu_.end() ? nullptr : &*it;
    }

    QJsonObject aJson() const override {
        QJsonObject o = Entidad::aJson();
        QJsonArray items;
        for (const ItemMenu& i : menu_) items.append(i.aJson());
        o["menu"] = items;
        return o;
    }
    static Establecimiento desdeJson(const QJsonObject& o) {
        Establecimiento e(o["id"].toInt(), o["nombre"].toString(), Ubicacion::desdeJson(o["ubicacion"].toObject()));
        const QJsonArray items = o["menu"].toArray();
        for (const QJsonValue& v : items) e.agregarItem(ItemMenu::desdeJson(v.toObject()));
        return e;
    }

private:
    std::vector<ItemMenu> menu_;
};

class Mensajero : public Entidad {
public:
    using Entidad::Entidad;
    QString tipo() const override { return QStringLiteral("Mensajero"); }
    QString descripcion() const override {
        return tipo() + ": " + nombre() + " [" + vehiculo_ + "] " + ubicacion().texto();
    }

    const QString& vehiculo() const { return vehiculo_; }
    void setVehiculo(const QString& v) { vehiculo_ = v; }
    bool ocupado() const { return ocupado_; }
    void setOcupado(bool v) { ocupado_ = v; }

    QJsonObject aJson() const override {
        QJsonObject o = Entidad::aJson();
        o["vehiculo"] = vehiculo_; o["ocupado"] = ocupado_;
        return o;
    }
    static Mensajero desdeJson(const QJsonObject& o) {
        Mensajero m(o["id"].toInt(), o["nombre"].toString(), Ubicacion::desdeJson(o["ubicacion"].toObject()));
        m.setVehiculo(o["vehiculo"].toString());
        m.setOcupado(o["ocupado"].toBool());
        return m;
    }

private:
    QString vehiculo_;
    bool ocupado_ = false;
};
