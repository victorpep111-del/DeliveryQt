#pragma once

#include <QDialog>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QToolButton;
class QButtonGroup;
class QStackedWidget;
class DeliveryController;

class LoginDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoginDialog(DeliveryController* ctrl, QWidget* parent = nullptr);
    QString perfilSeleccionado() const { return perfil_; }

private slots:
    void cambiarTipo(int id);
    void registrarNuevo();
    void ingresarConPerfil();
    void mostrarRegistro();
    void mostrarAcceso();

private:
    void construirInterfaz();
    void cargarPerfiles();

    DeliveryController* ctrl_ = nullptr;
    QString tipo_ = QStringLiteral("cliente");
    QString perfil_;

    QWidget* paginaAcceso_ = nullptr;
    QWidget* paginaRegistro_ = nullptr;

    QComboBox* perfiles_ = nullptr;
    QButtonGroup* grupoTipos_ = nullptr;

    QToolButton *btnCliente_ = nullptr;
    QToolButton *btnRepartidor_ = nullptr;
    QToolButton *btnEstablecimiento_ = nullptr;

    QLineEdit *nombre_ = nullptr;
    QLineEdit *vehiculo_ = nullptr;

    QDoubleSpinBox *latitud_ = nullptr;
    QDoubleSpinBox *longitud_ = nullptr;

    QLabel *tituloFormulario_ = nullptr;
    QLabel *etiquetaVehiculo_ = nullptr;
    QLabel *error_ = nullptr;

    QStackedWidget* paginas_ = nullptr;
};