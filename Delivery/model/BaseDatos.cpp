#include "BaseDatos.h"

// ---------- Sentencia ----------
Sentencia::Sentencia(sqlite3* db, const QString& sql) : db_(db) {
    const QByteArray utf8 = sql.toUtf8();
    if (sqlite3_prepare_v2(db_, utf8.constData(), -1, &stmt_, nullptr) != SQLITE_OK) stmt_ = nullptr;
}
Sentencia::~Sentencia() { if (stmt_) sqlite3_finalize(stmt_); }

Sentencia& Sentencia::enlazar(int pos, int valor) {
    if (stmt_) sqlite3_bind_int(stmt_, pos, valor);
    return *this;
}
Sentencia& Sentencia::enlazar(int pos, double valor) {
    if (stmt_) sqlite3_bind_double(stmt_, pos, valor);
    return *this;
}
Sentencia& Sentencia::enlazar(int pos, const QString& valor) {
    if (stmt_) {
        const QByteArray utf8 = valor.toUtf8();
        sqlite3_bind_text(stmt_, pos, utf8.constData(), utf8.size(), SQLITE_TRANSIENT);
    }
    return *this;
}

bool Sentencia::fila()     { return stmt_ && sqlite3_step(stmt_) == SQLITE_ROW; }
bool Sentencia::ejecutar() { return stmt_ && sqlite3_step(stmt_) == SQLITE_DONE; }

int Sentencia::entero(int col) const    { return sqlite3_column_int(stmt_, col); }
double Sentencia::decimal(int col) const { return sqlite3_column_double(stmt_, col); }
QString Sentencia::texto(int col) const {
    const unsigned char* t = sqlite3_column_text(stmt_, col);
    return t ? QString::fromUtf8(reinterpret_cast<const char*>(t)) : QString();
}

// ---------- BaseDatos ----------
bool BaseDatos::abrir(const QString& ruta) {
    cerrar();
    const QByteArray utf8 = ruta.toUtf8();
    if (sqlite3_open(utf8.constData(), &db_) != SQLITE_OK) return false;
    return true;
}

void BaseDatos::cerrar() {
    if (db_) { sqlite3_close(db_); db_ = nullptr; }
}

bool BaseDatos::ejecutar(const QString& sql) {
    if (!db_) return false;
    const QByteArray utf8 = sql.toUtf8();
    return sqlite3_exec(db_, utf8.constData(), nullptr, nullptr, nullptr) == SQLITE_OK;
}

QString BaseDatos::ultimoError() const {
    return db_ ? QString::fromUtf8(sqlite3_errmsg(db_)) : QStringLiteral("Base de datos no abierta");
}
