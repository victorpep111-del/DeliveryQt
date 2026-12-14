#pragma once
// Capa de persistencia: traduce objetos <-> tablas SQLite
#include <vector>
#include "BaseDatos.h"
#include "Datos.h"
#include "Usuario.h"

struct Transaccion {
    int id = 0;
    QString fecha, usuario, accion, detalle;
};

class Repositorio {
public:
    explicit Repositorio(BaseDatos& bd) : bd_(bd) {}

    bool crearEsquema();

    // usuarios
    int contarUsuarios();
    bool insertarUsuario(const Usuario& u);
    bool buscarUsuario(const QString& username, Usuario& salida);

    // escritura (INSERT OR REPLACE)
    bool guardarCliente(const Cliente& c);
    bool guardarEstablecimiento(const Establecimiento& e);   // solo la fila del local
    bool guardarItem(int idEstablecimiento, const ItemMenu& item);
    bool guardarMensajero(const Mensajero& m);
    bool guardarOrden(const Orden& o);                       // orden + líneas + historial (transacción)

    // lectura y reemplazo total (usado por la importación de respaldos)
    void cargar(Datos& destino);
    bool reemplazarTodo(const Datos& datos);

    // bitácora de transacciones realizadas
    bool registrarTransaccion(const QString& usuario, const QString& accion, const QString& detalle);
    std::vector<Transaccion> leerTransacciones(int limite = 1000);

private:
    bool escribirOrden(const Orden& o);   // sin transacción propia
    bool vaciarDatos();

    BaseDatos& bd_;
};
