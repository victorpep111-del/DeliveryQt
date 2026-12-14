#include "Repositorio.h"
#include <QDateTime>

bool Repositorio::crearEsquema() {
    return bd_.ejecutar(QStringLiteral(R"SQL(
        CREATE TABLE IF NOT EXISTS usuarios(
            id INTEGER PRIMARY KEY, username TEXT UNIQUE NOT NULL,
            salt TEXT NOT NULL, hash TEXT NOT NULL, rol TEXT NOT NULL);
        CREATE TABLE IF NOT EXISTS clientes(
            id INTEGER PRIMARY KEY, nombre TEXT NOT NULL, lat REAL NOT NULL, lon REAL NOT NULL);
        CREATE TABLE IF NOT EXISTS establecimientos(
            id INTEGER PRIMARY KEY, nombre TEXT NOT NULL, lat REAL NOT NULL, lon REAL NOT NULL);
        CREATE TABLE IF NOT EXISTS items_menu(
            id INTEGER PRIMARY KEY, id_establecimiento INTEGER NOT NULL,
            nombre TEXT NOT NULL, precio REAL NOT NULL);
        CREATE TABLE IF NOT EXISTS mensajeros(
            id INTEGER PRIMARY KEY, nombre TEXT NOT NULL, vehiculo TEXT NOT NULL,
            lat REAL NOT NULL, lon REAL NOT NULL, ocupado INTEGER NOT NULL DEFAULT 0);
        CREATE TABLE IF NOT EXISTS ordenes(
            id INTEGER PRIMARY KEY, id_cliente INTEGER NOT NULL, id_establecimiento INTEGER NOT NULL,
            id_mensajero INTEGER NOT NULL DEFAULT 0, estado INTEGER NOT NULL DEFAULT 0,
            distancia_km REAL NOT NULL, tarifa_envio REAL NOT NULL);
        CREATE TABLE IF NOT EXISTS lineas_orden(
            id_orden INTEGER NOT NULL, id_item INTEGER NOT NULL, nombre TEXT NOT NULL,
            precio REAL NOT NULL, cantidad INTEGER NOT NULL);
        CREATE TABLE IF NOT EXISTS historial_orden(
            id_orden INTEGER NOT NULL, fecha TEXT NOT NULL, texto TEXT NOT NULL);
        CREATE TABLE IF NOT EXISTS transacciones(
            id INTEGER PRIMARY KEY AUTOINCREMENT, fecha TEXT NOT NULL, usuario TEXT NOT NULL,
            accion TEXT NOT NULL, detalle TEXT);
    )SQL"));
}

// ---------------- usuarios ----------------
int Repositorio::contarUsuarios() {
    Sentencia s(bd_.manejador(), "SELECT COUNT(*) FROM usuarios");
    return s.fila() ? s.entero(0) : 0;
}

bool Repositorio::insertarUsuario(const Usuario& u) {
    Sentencia s(bd_.manejador(), "INSERT INTO usuarios(username,salt,hash,rol) VALUES(?,?,?,?)");
    s.enlazar(1, u.username).enlazar(2, u.salt).enlazar(3, u.hash).enlazar(4, u.rol);
    return s.ejecutar();
}

bool Repositorio::buscarUsuario(const QString& username, Usuario& salida) {
    Sentencia s(bd_.manejador(), "SELECT id,username,salt,hash,rol FROM usuarios WHERE username = ?");
    s.enlazar(1, username);
    if (!s.fila()) return false;
    salida.id = s.entero(0); salida.username = s.texto(1);
    salida.salt = s.texto(2); salida.hash = s.texto(3); salida.rol = s.texto(4);
    return true;
}

// ---------------- escritura ----------------
bool Repositorio::guardarCliente(const Cliente& c) {
    Sentencia s(bd_.manejador(), "INSERT OR REPLACE INTO clientes(id,nombre,lat,lon) VALUES(?,?,?,?)");
    s.enlazar(1, c.id()).enlazar(2, c.nombre())
     .enlazar(3, c.ubicacion().latitud).enlazar(4, c.ubicacion().longitud);
    return s.ejecutar();
}

bool Repositorio::guardarEstablecimiento(const Establecimiento& e) {
    Sentencia s(bd_.manejador(), "INSERT OR REPLACE INTO establecimientos(id,nombre,lat,lon) VALUES(?,?,?,?)");
    s.enlazar(1, e.id()).enlazar(2, e.nombre())
     .enlazar(3, e.ubicacion().latitud).enlazar(4, e.ubicacion().longitud);
    return s.ejecutar();
}

bool Repositorio::guardarItem(int idEstablecimiento, const ItemMenu& item) {
    Sentencia s(bd_.manejador(), "INSERT OR REPLACE INTO items_menu(id,id_establecimiento,nombre,precio) VALUES(?,?,?,?)");
    s.enlazar(1, item.id).enlazar(2, idEstablecimiento).enlazar(3, item.nombre).enlazar(4, item.precio);
    return s.ejecutar();
}

bool Repositorio::guardarMensajero(const Mensajero& m) {
    Sentencia s(bd_.manejador(), "INSERT OR REPLACE INTO mensajeros(id,nombre,vehiculo,lat,lon,ocupado) VALUES(?,?,?,?,?,?)");
    s.enlazar(1, m.id()).enlazar(2, m.nombre()).enlazar(3, m.vehiculo())
     .enlazar(4, m.ubicacion().latitud).enlazar(5, m.ubicacion().longitud).enlazar(6, m.ocupado() ? 1 : 0);
    return s.ejecutar();
}

bool Repositorio::escribirOrden(const Orden& o) {
    {
        Sentencia s(bd_.manejador(), "INSERT OR REPLACE INTO ordenes(id,id_cliente,id_establecimiento,id_mensajero,estado,distancia_km,tarifa_envio) VALUES(?,?,?,?,?,?,?)");
        s.enlazar(1, o.id()).enlazar(2, o.idCliente()).enlazar(3, o.idEstablecimiento())
         .enlazar(4, o.idMensajero()).enlazar(5, static_cast<int>(o.estado()))
         .enlazar(6, o.distanciaKm()).enlazar(7, o.tarifaEnvio());
        if (!s.ejecutar()) return false;
    }
    {
        Sentencia s(bd_.manejador(), "DELETE FROM lineas_orden WHERE id_orden = ?");
        s.enlazar(1, o.id());
        if (!s.ejecutar()) return false;
    }
    {
        Sentencia s(bd_.manejador(), "DELETE FROM historial_orden WHERE id_orden = ?");
        s.enlazar(1, o.id());
        if (!s.ejecutar()) return false;
    }
    for (const LineaOrden& l : o.lineas()) {
        Sentencia s(bd_.manejador(), "INSERT INTO lineas_orden(id_orden,id_item,nombre,precio,cantidad) VALUES(?,?,?,?,?)");
        s.enlazar(1, o.id()).enlazar(2, l.idItem).enlazar(3, l.nombre).enlazar(4, l.precio).enlazar(5, l.cantidad);
        if (!s.ejecutar()) return false;
    }
    for (const EventoHistorial& h : o.historial()) {
        Sentencia s(bd_.manejador(), "INSERT INTO historial_orden(id_orden,fecha,texto) VALUES(?,?,?)");
        s.enlazar(1, o.id()).enlazar(2, h.fecha).enlazar(3, h.texto);
        if (!s.ejecutar()) return false;
    }
    return true;
}

bool Repositorio::guardarOrden(const Orden& o) {
    if (!bd_.comenzar()) return false;
    if (!escribirOrden(o)) { bd_.revertir(); return false; }
    return bd_.confirmar();
}

// ---------------- lectura ----------------
void Repositorio::cargar(Datos& d) {
    sqlite3* db = bd_.manejador();
    d.limpiar();

    { Sentencia s(db, "SELECT id,nombre,lat,lon FROM clientes ORDER BY id");
      while (s.fila()) {
          Cliente c(s.entero(0), s.texto(1), Ubicacion(s.decimal(2), s.decimal(3)));
          d.clientes.insert_or_assign(c.id(), c);
      } }

    { Sentencia s(db, "SELECT id,nombre,lat,lon FROM establecimientos ORDER BY id");
      while (s.fila()) {
          Establecimiento e(s.entero(0), s.texto(1), Ubicacion(s.decimal(2), s.decimal(3)));
          d.establecimientos.insert_or_assign(e.id(), e);
      } }

    { Sentencia s(db, "SELECT id,id_establecimiento,nombre,precio FROM items_menu ORDER BY id");
      while (s.fila()) {
          auto it = d.establecimientos.find(s.entero(1));
          if (it != d.establecimientos.end()) {
              ItemMenu item; item.id = s.entero(0); item.nombre = s.texto(2); item.precio = s.decimal(3);
              it->second.agregarItem(item);
          }
      } }

    { Sentencia s(db, "SELECT id,nombre,vehiculo,lat,lon,ocupado FROM mensajeros ORDER BY id");
      while (s.fila()) {
          Mensajero m(s.entero(0), s.texto(1), Ubicacion(s.decimal(3), s.decimal(4)));
          m.setVehiculo(s.texto(2)); m.setOcupado(s.entero(5) != 0);
          d.mensajeros.insert_or_assign(m.id(), m);
      } }

    { Sentencia s(db, "SELECT id,id_cliente,id_establecimiento,id_mensajero,estado,distancia_km,tarifa_envio FROM ordenes ORDER BY id");
      while (s.fila()) {
          Orden o(s.entero(0), s.entero(1), s.entero(2));
          o.asignarMensajero(s.entero(3));
          o.setEstado(static_cast<EstadoOrden>(s.entero(4)));
          o.definirEnvio(s.decimal(5), s.decimal(6));
          d.ordenes.insert_or_assign(o.id(), o);
      } }

    { Sentencia s(db, "SELECT id_orden,id_item,nombre,precio,cantidad FROM lineas_orden ORDER BY rowid");
      while (s.fila()) {
          auto it = d.ordenes.find(s.entero(0));
          if (it != d.ordenes.end()) {
              LineaOrden l; l.idItem = s.entero(1); l.nombre = s.texto(2); l.precio = s.decimal(3); l.cantidad = s.entero(4);
              it->second.agregarLinea(l);
          }
      } }

    { Sentencia s(db, "SELECT id_orden,fecha,texto FROM historial_orden ORDER BY rowid");
      while (s.fila()) {
          auto it = d.ordenes.find(s.entero(0));
          if (it != d.ordenes.end()) it->second.agregarEvento(s.texto(1), s.texto(2));
      } }
}

bool Repositorio::vaciarDatos() {
    return bd_.ejecutar("DELETE FROM historial_orden; DELETE FROM lineas_orden; DELETE FROM ordenes;"
                        "DELETE FROM mensajeros; DELETE FROM items_menu; DELETE FROM establecimientos;"
                        "DELETE FROM clientes;");
}

bool Repositorio::reemplazarTodo(const Datos& d) {
    if (!bd_.comenzar()) return false;
    bool ok = vaciarDatos();
    for (const auto& par : d.clientes) ok = ok && guardarCliente(par.second);
    for (const auto& par : d.establecimientos) {
        ok = ok && guardarEstablecimiento(par.second);
        for (const ItemMenu& i : par.second.menu()) ok = ok && guardarItem(par.first, i);
    }
    for (const auto& par : d.mensajeros) ok = ok && guardarMensajero(par.second);
    for (const auto& par : d.ordenes) ok = ok && escribirOrden(par.second);
    if (!ok) { bd_.revertir(); return false; }
    return bd_.confirmar();
}

// ---------------- bitácora ----------------
bool Repositorio::registrarTransaccion(const QString& usuario, const QString& accion, const QString& detalle) {
    Sentencia s(bd_.manejador(), "INSERT INTO transacciones(fecha,usuario,accion,detalle) VALUES(?,?,?,?)");
    s.enlazar(1, QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
     .enlazar(2, usuario).enlazar(3, accion).enlazar(4, detalle);
    return s.ejecutar();
}

std::vector<Transaccion> Repositorio::leerTransacciones(int limite) {
    std::vector<Transaccion> lista;
    Sentencia s(bd_.manejador(), "SELECT id,fecha,usuario,accion,detalle FROM transacciones ORDER BY id DESC LIMIT ?");
    s.enlazar(1, limite);
    while (s.fila()) {
        Transaccion t;
        t.id = s.entero(0); t.fecha = s.texto(1); t.usuario = s.texto(2);
        t.accion = s.texto(3); t.detalle = s.texto(4);
        lista.push_back(t);
    }
    return lista;
}
