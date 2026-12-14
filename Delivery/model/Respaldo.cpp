#include "Respaldo.h"
#include <algorithm>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
constexpr int VERSION_RESPALDO = 1;

bool fallar(QString* error, const QString& msg) {
    if (error) *error = msg;
    return false;
}
}

bool Respaldo::exportar(const QString& ruta, const Datos& d, QString* error) {
    QJsonObject raiz;
    raiz["version"] = VERSION_RESPALDO;
    raiz["generado"] = QDateTime::currentDateTime().toString(Qt::ISODate);

    QJsonArray cs, es, ms, os;
    for (const auto& par : d.clientes)         cs.append(par.second.aJson());
    for (const auto& par : d.establecimientos) es.append(par.second.aJson());
    for (const auto& par : d.mensajeros)       ms.append(par.second.aJson());
    for (const auto& par : d.ordenes)          os.append(par.second.aJson());
    raiz["clientes"] = cs; raiz["establecimientos"] = es; raiz["mensajeros"] = ms; raiz["ordenes"] = os;

    QFile archivo(ruta);
    if (!archivo.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return fallar(error, "No se pudo escribir el archivo: " + archivo.errorString());
    archivo.write(QJsonDocument(raiz).toJson(QJsonDocument::Indented));
    return true;
}

bool Respaldo::importar(const QString& ruta, Datos& d, QString* error) {
    QFile archivo(ruta);
    if (!archivo.open(QIODevice::ReadOnly))
        return fallar(error, "No se pudo abrir el archivo: " + archivo.errorString());

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(archivo.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return fallar(error, "El archivo no es un JSON válido: " + err.errorString());

    const QJsonObject raiz = doc.object();
    if (raiz["version"].toInt() != VERSION_RESPALDO)
        return fallar(error, "Versión de respaldo no soportada.");

    Datos nuevo;
    const QJsonArray cs = raiz["clientes"].toArray(), es = raiz["establecimientos"].toArray(),
                     ms = raiz["mensajeros"].toArray(), os = raiz["ordenes"].toArray();
    for (const QJsonValue& v : cs) { Cliente c = Cliente::desdeJson(v.toObject()); nuevo.clientes.insert_or_assign(c.id(), c); }
    for (const QJsonValue& v : es) { Establecimiento e = Establecimiento::desdeJson(v.toObject()); nuevo.establecimientos.insert_or_assign(e.id(), e); }
    for (const QJsonValue& v : ms) { Mensajero m = Mensajero::desdeJson(v.toObject()); nuevo.mensajeros.insert_or_assign(m.id(), m); }
    for (const QJsonValue& v : os) { Orden o = Orden::desdeJson(v.toObject()); nuevo.ordenes.insert_or_assign(o.id(), o); }

    // Validación de integridad referencial antes de aceptar los datos
    auto idsValidos = [](const auto& mapa) {
        return std::all_of(mapa.begin(), mapa.end(), [](const auto& p) { return p.first > 0; });
    };
    if (!idsValidos(nuevo.clientes) || !idsValidos(nuevo.establecimientos) ||
        !idsValidos(nuevo.mensajeros) || !idsValidos(nuevo.ordenes))
        return fallar(error, "El respaldo contiene identificadores inválidos.");

    for (const auto& par : nuevo.ordenes) {
        const Orden& o = par.second;
        const bool refsOk = nuevo.clientes.count(o.idCliente()) && nuevo.establecimientos.count(o.idEstablecimiento())
                            && (!o.tieneMensajero() || nuevo.mensajeros.count(o.idMensajero()));
        if (!refsOk) return fallar(error, QString("La orden %1 referencia datos inexistentes.").arg(o.id()));
    }

    d = nuevo;
    return true;
}
