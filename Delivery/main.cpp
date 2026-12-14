#include <QApplication>
#include <QMessageBox>
#include "controller/DeliveryController.h"
#include "view/LoginDialog.h"
#include "view/MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("DeliveryQt");
    app.setStyle("Fusion");
    app.setQuitOnLastWindowClosed(false);

    DeliveryController ctrl;
    QString error;
    if (!ctrl.iniciar("delivery.db", &error)) {
        QMessageBox::critical(nullptr, "Error de base de datos", error);
        return 1;
    }

    while (true) {
        LoginDialog acceso(&ctrl);
        if (acceso.exec() != QDialog::Accepted) {
            return 0;
        }

        if (!ctrl.iniciarSesion("admin", "admin123")) {
            QMessageBox::critical(nullptr, "Acceso", "No se pudo iniciar la sesión interna del sistema.");
            return 1;
        }

        MainWindow ventana(&ctrl);
        bool volverARegistro = false;

        QObject::connect(&ventana, &MainWindow::solicitarRegistro, &app, [&volverARegistro]() {
            volverARegistro = true;
        });
        QObject::connect(&ventana, &MainWindow::sesionCerrada, &app, [&volverARegistro]() {
            volverARegistro = true;
        });

        ventana.aplicarSesion(acceso.perfilSeleccionado());
        ventana.show();

        app.exec();

        if (!volverARegistro) {
            break;
        }
    }

    return 0;
}