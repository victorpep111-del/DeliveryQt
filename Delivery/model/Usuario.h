#pragma once
#include <QCryptographicHash>
#include <QString>
#include <QUuid>

// Usuario del sistema (funcionalidad adicional 1: Login con roles)
struct Usuario {
    int id = 0;
    QString username, salt, hash, rol;   // rol: "admin" | "operador"

    bool esAdmin() const { return rol == QLatin1String("admin"); }

    static QString calcularHash(const QString& sal, const QString& clave) {
        const QByteArray datos = (sal + clave).toUtf8();
        return QString::fromLatin1(QCryptographicHash::hash(datos, QCryptographicHash::Sha256).toHex());
    }
    bool claveCorrecta(const QString& clave) const { return calcularHash(salt, clave) == hash; }

    static Usuario crear(const QString& username, const QString& clave, const QString& rol) {
        Usuario u;
        u.username = username;
        u.rol = rol;
        u.salt = QUuid::createUuid().toString(QUuid::WithoutBraces);
        u.hash = calcularHash(u.salt, clave);
        return u;
    }
};
