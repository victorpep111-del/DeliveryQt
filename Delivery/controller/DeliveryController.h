#pragma once
// CONTROLADOR (MVC): reglas de negocio. La vista le pide cosas; él modifica el modelo y la BD.
#include <map>
#include <utility>
#include <vector>
#include <QObject>
#include "model/BaseDatos.h"
#include "model/Datos.h"
#include "model/Repositorio.h"
#include "model/Tipos.h"
#include "model/Usuario.h"

class DeliveryController : public QObject {
    Q_OBJECT
public:
    explicit DeliveryController(QObject* parent = nullptr);

    bool iniciar(const QString& rutaBD, QString* error);

    // ---- sesión (login) ----
    bool iniciarSesion(const QString& usuario, const QString& clave);
    void cerrarSesion();
    bool haySesion() const { return haySesion_; }
    bool esAdmin() const { return haySesion_ && actual_.esAdmin(); }
    const Usuario& usuarioActual() const { return actual_; }

    // ---- gestión de entidades ----
    Resultado registrarCliente(const QString& nombre, const Ubicacion& ub);
    Resultado registrarEstablecimiento(const QString& nombre, const Ubicacion& ub);
    Resultado registrarMensajero(const QString& nombre, const QString& vehiculo, const Ubicacion& ub);
    Resultado agregarItem(int idEstablecimiento, const QString& nombre, double precio);

    // ---- órdenes ----
    double calcularTarifa(double km) const;
    // carrito: pares (idItem, cantidad)
    Resultado crearOrden(int idCliente, int idEstablecimiento, const std::vector<std::pair<int, int>>& carrito);
    Resultado asignarMensajero(int idOrden);
    Resultado avanzarEstado(int idOrden);

    // ---- consultas ----
    const std::map<int, Cliente>& clientes() const { return datos_.clientes; }
    const std::map<int, Establecimiento>& establecimientos() const { return datos_.establecimientos; }
    const std::map<int, Mensajero>& mensajeros() const { return datos_.mensajeros; }
    const std::map<int, Orden>& ordenes() const { return datos_.ordenes; }
    const Cliente* cliente(int id) const;
    const Establecimiento* establecimiento(int id) const;
    const Mensajero* mensajero(int id) const;
    const Orden* orden(int id) const;
    std::vector<const Orden*> ordenesRecientesPrimero() const;
    int contarPorEstado(EstadoOrden estado) const;
    std::vector<Transaccion> transacciones() const;

    // ---- respaldo (serialización) ----
    Resultado exportarRespaldo(const QString& ruta);
    Resultado importarRespaldo(const QString& ruta);

signals:
    void datosCambiados();

private:
    Mensajero* mensajeroLibreMasCercano(const Ubicacion& origen);
    int siguienteIdItem() const;
    void bitacora(const QString& accion, const QString& detalle);
    static QString limpiar(const QString& texto) { return texto.simplified(); }

    BaseDatos bd_;
    Repositorio repo_;
    Datos datos_;
    Usuario actual_;
    bool haySesion_ = false;
};
