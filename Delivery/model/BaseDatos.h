#pragma once
// Envoltorio C++ (RAII) sobre la API C de SQLite (amalgamation: sqlite3.c / sqlite3.h)
#include <QString>
#include "sqlite3.h"

// Sentencia preparada: enlaza parámetros (?), ejecuta y lee columnas
class Sentencia {
public:
    Sentencia(sqlite3* db, const QString& sql);
    ~Sentencia();
    Sentencia(const Sentencia&) = delete;
    Sentencia& operator=(const Sentencia&) = delete;

    bool valida() const { return stmt_ != nullptr; }
    Sentencia& enlazar(int pos, int valor);
    Sentencia& enlazar(int pos, double valor);
    Sentencia& enlazar(int pos, const QString& valor);

    bool fila();       // avanza una fila de un SELECT: true si hay fila
    bool ejecutar();   // INSERT/UPDATE/DELETE: true si terminó bien

    int entero(int col) const;
    double decimal(int col) const;
    QString texto(int col) const;

private:
    sqlite3* db_;
    sqlite3_stmt* stmt_ = nullptr;
};

class BaseDatos {
public:
    BaseDatos() = default;
    ~BaseDatos() { cerrar(); }
    BaseDatos(const BaseDatos&) = delete;
    BaseDatos& operator=(const BaseDatos&) = delete;

    bool abrir(const QString& ruta);
    void cerrar();
    bool abierta() const { return db_ != nullptr; }

    bool ejecutar(const QString& sql);           // sentencias sin resultado (puede haber varias)
    bool comenzar()  { return ejecutar("BEGIN TRANSACTION"); }
    bool confirmar() { return ejecutar("COMMIT"); }
    void revertir()  { ejecutar("ROLLBACK"); }

    sqlite3* manejador() const { return db_; }
    QString ultimoError() const;

private:
    sqlite3* db_ = nullptr;
};
