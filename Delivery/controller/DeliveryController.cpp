#include "DeliveryController.h"
#include <algorithm>
#include "model/Respaldo.h"

namespace {
// Siguiente id para un std::map ordenado por clave (la clave mayor es la última)
template <typename Mapa>
int siguienteId(const Mapa& m) { return m.empty() ? 1 : m.rbegin()->first + 1; }
}

DeliveryController::DeliveryController(QObject* parent) : QObject(parent), repo_(bd_) {}

bool DeliveryController::iniciar(const QString& rutaBD, QString* error) {
    if (!bd_.abrir(rutaBD)) { if (error) *error = "No se pudo abrir la base: " + bd_.ultimoError(); return false; }
    if (!repo_.crearEsquema()) { if (error) *error = "No se pudo crear el esquema: " + bd_.ultimoError(); return false; }
    if (repo_.contarUsuarios() == 0) {   // usuarios iniciales de prueba
        repo_.insertarUsuario(Usuario::crear("admin", "admin123", "admin"));
        repo_.insertarUsuario(Usuario::crear("operador", "operador123", "operador"));
    }
    repo_.cargar(datos_);
    return true;
}

// ================= sesión =================
bool DeliveryController::iniciarSesion(const QString& usuario, const QString& clave) {
    Usuario u;
    if (repo_.buscarUsuario(usuario.trimmed(), u) && u.claveCorrecta(clave)) {
        actual_ = u; haySesion_ = true;
        bitacora("LOGIN", u.username);
        return true;
    }
    repo_.registrarTransaccion("-", "LOGIN_FALLIDO", usuario.trimmed());
    return false;
}

void DeliveryController::cerrarSesion() {
    if (haySesion_) bitacora("LOGOUT", actual_.username);
    haySesion_ = false;
    actual_ = Usuario();
}

void DeliveryController::bitacora(const QString& accion, const QString& detalle) {
    repo_.registrarTransaccion(haySesion_ ? actual_.username : QStringLiteral("-"), accion, detalle);
}

// ================= registros =================
Resultado DeliveryController::registrarCliente(const QString& nombre, const Ubicacion& ub) {
    const QString n = limpiar(nombre);
    if (n.isEmpty()) return Resultado::fallo("El nombre es obligatorio.");
    if (!ub.esValida()) return Resultado::fallo("Ubicación GPS fuera de rango.");
    Cliente c(siguienteId(datos_.clientes), n, ub);
    if (!repo_.guardarCliente(c)) return Resultado::fallo("Error al guardar en la base de datos.");
    datos_.clientes.insert_or_assign(c.id(), c);
    bitacora("REG_CLIENTE", QString::number(c.id()));
    emit datosCambiados();
    return Resultado::exito(QString("Cliente %1 registrado.").arg(c.id()), c.id());
}

Resultado DeliveryController::registrarEstablecimiento(const QString& nombre, const Ubicacion& ub) {
    const QString n = limpiar(nombre);
    if (n.isEmpty()) return Resultado::fallo("El nombre es obligatorio.");
    if (!ub.esValida()) return Resultado::fallo("Ubicación GPS fuera de rango.");
    Establecimiento e(siguienteId(datos_.establecimientos), n, ub);
    if (!repo_.guardarEstablecimiento(e)) return Resultado::fallo("Error al guardar en la base de datos.");
    datos_.establecimientos.insert_or_assign(e.id(), e);
    bitacora("REG_ESTABLECIMIENTO", QString::number(e.id()));
    emit datosCambiados();
    return Resultado::exito(QString("Establecimiento %1 registrado.").arg(e.id()), e.id());
}

Resultado DeliveryController::registrarMensajero(const QString& nombre, const QString& vehiculo, const Ubicacion& ub) {
    const QString n = limpiar(nombre), v = limpiar(vehiculo);
    if (n.isEmpty() || v.isEmpty()) return Resultado::fallo("Nombre y vehículo son obligatorios.");
    if (!ub.esValida()) return Resultado::fallo("Ubicación GPS fuera de rango.");
    Mensajero m(siguienteId(datos_.mensajeros), n, ub);
    m.setVehiculo(v);
    if (!repo_.guardarMensajero(m)) return Resultado::fallo("Error al guardar en la base de datos.");
    datos_.mensajeros.insert_or_assign(m.id(), m);
    bitacora("REG_MENSAJERO", QString::number(m.id()));
    emit datosCambiados();
    return Resultado::exito(QString("Mensajero %1 registrado.").arg(m.id()), m.id());
}

int DeliveryController::siguienteIdItem() const {
    int maximo = 0;
    for (const auto& par : datos_.establecimientos) {
        const std::vector<ItemMenu>& menu = par.second.menu();
        auto it = std::max_element(menu.begin(), menu.end(),
                                   [](const ItemMenu& a, const ItemMenu& b) { return a.id < b.id; });
        if (it != menu.end()) maximo = std::max(maximo, it->id);
    }
    return maximo + 1;
}

Resultado DeliveryController::agregarItem(int idEstablecimiento, const QString& nombre, double precio) {
    auto it = datos_.establecimientos.find(idEstablecimiento);
    if (it == datos_.establecimientos.end()) return Resultado::fallo("Seleccione un establecimiento.");
    const QString n = limpiar(nombre);
    if (n.isEmpty()) return Resultado::fallo("El nombre del ítem es obligatorio.");
    if (precio <= 0) return Resultado::fallo("El precio debe ser mayor que cero.");
    ItemMenu item; item.id = siguienteIdItem(); item.nombre = n; item.precio = precio;
    if (!repo_.guardarItem(idEstablecimiento, item)) return Resultado::fallo("Error al guardar en la base de datos.");
    it->second.agregarItem(item);
    bitacora("ADD_ITEM", QString("%1|%2").arg(idEstablecimiento).arg(n));
    emit datosCambiados();
    return Resultado::exito("Ítem agregado al menú.", item.id);
}

// ================= órdenes =================
double DeliveryController::calcularTarifa(double km) const {
    return std::max(Config::TARIFA_MINIMA, Config::TARIFA_BASE + Config::COSTO_POR_KM * km);
}

Resultado DeliveryController::crearOrden(int idCliente, int idEstablecimiento,
                                         const std::vector<std::pair<int, int>>& carrito) {
    auto itC = datos_.clientes.find(idCliente);
    auto itE = datos_.establecimientos.find(idEstablecimiento);
    if (itC == datos_.clientes.end() || itE == datos_.establecimientos.end())
        return Resultado::fallo("Seleccione un cliente y un establecimiento.");
    if (carrito.empty()) return Resultado::fallo("El carrito está vacío.");

    Orden o(siguienteId(datos_.ordenes), idCliente, idEstablecimiento);
    for (const auto& linea : carrito) {
        const ItemMenu* item = itE->second.buscarItem(linea.first);
        if (!item || linea.second < 1) return Resultado::fallo("El carrito contiene ítems o cantidades inválidas.");
        LineaOrden l; l.idItem = item->id; l.nombre = item->nombre; l.precio = item->precio; l.cantidad = linea.second;
        o.agregarLinea(l);
    }
    const double km = itE->second.ubicacion().distanciaKm(itC->second.ubicacion());
    o.definirEnvio(km, calcularTarifa(km));
    o.agregarEvento("Pendiente: orden creada");

    if (!repo_.guardarOrden(o)) return Resultado::fallo("Error al guardar la orden en la base de datos.");
    const int id = o.id();
    datos_.ordenes.insert_or_assign(id, o);
    bitacora("CREAR_ORDEN", QString::number(id));
    emit datosCambiados();
    return Resultado::exito(QString("Orden %1 creada.").arg(id), id);
}

Mensajero* DeliveryController::mensajeroLibreMasCercano(const Ubicacion& origen) {
    std::vector<Mensajero*> libres;   // iteradores explícitos sobre el std::map
    for (auto it = datos_.mensajeros.begin(); it != datos_.mensajeros.end(); ++it)
        if (!it->second.ocupado()) libres.push_back(&it->second);
    if (libres.empty()) return nullptr;
    auto mejor = std::min_element(libres.begin(), libres.end(), [&origen](const Mensajero* a, const Mensajero* b) {
        return a->ubicacion().distanciaKm(origen) < b->ubicacion().distanciaKm(origen);
    });
    return *mejor;
}

Resultado DeliveryController::asignarMensajero(int idOrden) {
    auto it = datos_.ordenes.find(idOrden);
    if (it == datos_.ordenes.end()) return Resultado::fallo("Seleccione una orden.");
    Orden& o = it->second;
    if (o.tieneMensajero()) return Resultado::fallo("La orden ya tiene mensajero.");
    if (o.estado() >= EstadoOrden::EnCamino) return Resultado::fallo("La orden ya no admite asignación.");

    const Ubicacion origen = datos_.establecimientos.at(o.idEstablecimiento()).ubicacion();
    Mensajero* m = mensajeroLibreMasCercano(origen);
    if (!m) return Resultado::fallo("No hay mensajeros disponibles.");

    const double km = m->ubicacion().distanciaKm(origen);
    m->setOcupado(true);
    o.asignarMensajero(m->id());
    o.agregarEvento("Asignado a " + m->nombre());
    if (!repo_.guardarOrden(o) || !repo_.guardarMensajero(*m))
        return Resultado::fallo("Error al guardar en la base de datos.");
    bitacora("ASIGNAR", QString("%1|%2").arg(idOrden).arg(m->id()));
    emit datosCambiados();
    return Resultado::exito(QString("Mensajero %1 asignado (a %2 km del establecimiento).")
                                .arg(m->nombre()).arg(km, 0, 'f', 2), m->id());
}

Resultado DeliveryController::avanzarEstado(int idOrden) {
    auto it = datos_.ordenes.find(idOrden);
    if (it == datos_.ordenes.end()) return Resultado::fallo("Seleccione una orden.");
    Orden& o = it->second;
    if (o.estado() == EstadoOrden::Entregado) return Resultado::fallo("La orden ya fue entregada.");
    if (o.estado() == EstadoOrden::Preparando && !o.tieneMensajero())
        return Resultado::fallo("Asigne un mensajero antes de pasar a 'En camino'.");

    o.avanzarEstado();
    o.agregarEvento(nombreEstado(o.estado()));
    bool ok = true;
    if (o.estado() == EstadoOrden::Entregado) {   // el mensajero queda libre en la casa del cliente
        Mensajero& m = datos_.mensajeros.at(o.idMensajero());
        m.setOcupado(false);
        m.setUbicacion(datos_.clientes.at(o.idCliente()).ubicacion());
        ok = repo_.guardarMensajero(m);
    }
    if (!ok || !repo_.guardarOrden(o)) return Resultado::fallo("Error al guardar en la base de datos.");
    bitacora("ESTADO", QString("%1|%2").arg(idOrden).arg(nombreEstado(o.estado())));
    emit datosCambiados();
    return Resultado::exito("Estado actual: " + nombreEstado(o.estado()), idOrden);
}

// ================= consultas =================
template <typename Mapa>
static const typename Mapa::mapped_type* buscar(const Mapa& m, int id) {
    auto it = m.find(id);
    return it == m.end() ? nullptr : &it->second;
}
const Cliente* DeliveryController::cliente(int id) const { return buscar(datos_.clientes, id); }
const Establecimiento* DeliveryController::establecimiento(int id) const { return buscar(datos_.establecimientos, id); }
const Mensajero* DeliveryController::mensajero(int id) const { return buscar(datos_.mensajeros, id); }
const Orden* DeliveryController::orden(int id) const { return buscar(datos_.ordenes, id); }

std::vector<const Orden*> DeliveryController::ordenesRecientesPrimero() const {
    std::vector<const Orden*> lista;
    for (const auto& par : datos_.ordenes) lista.push_back(&par.second);
    std::sort(lista.begin(), lista.end(), [](const Orden* a, const Orden* b) { return a->id() > b->id(); });
    return lista;
}

int DeliveryController::contarPorEstado(EstadoOrden estado) const {
    return static_cast<int>(std::count_if(datos_.ordenes.begin(), datos_.ordenes.end(),
        [estado](const std::pair<const int, Orden>& par) { return par.second.estado() == estado; }));
}

std::vector<Transaccion> DeliveryController::transacciones() const {
    return const_cast<Repositorio&>(repo_).leerTransacciones();
}

// ================= respaldo =================
Resultado DeliveryController::exportarRespaldo(const QString& ruta) {
    QString error;
    if (!Respaldo::exportar(ruta, datos_, &error)) return Resultado::fallo(error);
    bitacora("EXPORTAR_JSON", ruta);
    return Resultado::exito("Respaldo exportado correctamente.");
}

Resultado DeliveryController::importarRespaldo(const QString& ruta) {
    if (!esAdmin()) return Resultado::fallo("Solo el administrador puede importar respaldos.");
    Datos nuevos;
    QString error;
    if (!Respaldo::importar(ruta, nuevos, &error)) return Resultado::fallo(error);
    if (!repo_.reemplazarTodo(nuevos)) return Resultado::fallo("No se pudo guardar el respaldo en la base de datos.");
    datos_ = nuevos;
    bitacora("IMPORTAR_JSON", ruta);
    emit datosCambiados();
    return Resultado::exito("Respaldo importado: los datos fueron restaurados.");
}
