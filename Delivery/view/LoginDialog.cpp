#include "LoginDialog.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QSizePolicy>
#include <QToolButton>
#include <QVBoxLayout>
#include <QMessageBox>

#include "controller/DeliveryController.h"

namespace {

const QString ESTILO = R"(
QDialog {
    background: #eef2f8;
}

QFrame#marca {
    background: #10264d;
    border-radius: 20px;
}

QLabel#marcaTitulo {
    color: white;
    font-size: 30px;
    font-weight: 800;
}

QLabel#marcaTexto {
    color: #d9e5fb;
    font-size: 14px;
}

QFrame#contenido {
    background: white;
    border: 1px solid #dce4f0;
    border-radius: 20px;
}

QLabel#titulo {
    color: #10264d;
    font-size: 25px;
    font-weight: 800;
}

QLabel#subtitulo {
    color: #64748b;
    font-size: 13px;
}

QLabel#campo {
    color: #263653;
    font-weight: 650;
}

QLineEdit, QComboBox, QDoubleSpinBox {
    background: #f8faff;
    border: 1px solid #cbd5e1;
    border-radius: 9px;
    padding: 10px;
    color: #172554;
    min-height: 20px;
}

QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus {
    border: 2px solid #ff8618;
}

QToolButton {
    color: #e7efff;
    background: #18345f;
    border: 1px solid #47618d;
    border-radius: 11px;
    padding: 12px 7px;
    font-weight: 650;
}

QToolButton:checked {
    color: white;
    background: #ff8618;
    border: 2px solid #ffb15f;
}

QPushButton#primario {
    color: white;
    background: #ff8618;
    border: 0;
    border-radius: 10px;
    padding: 12px 20px;
    font-weight: 750;
}

QPushButton#primario:hover {
    background: #ed7410;
}

QPushButton#secundario {
    color: #18345f;
    background: #eef2ff;
    border: 1px solid #c5d0e2;
    border-radius: 10px;
    padding: 11px 18px;
    font-weight: 650;
}

QLabel#error {
    color: #c0392b;
}
)";

QLabel* campo(const QString& texto) {
    auto* etiqueta = new QLabel(texto);
    etiqueta->setObjectName("campo");
    return etiqueta;
}

QPushButton* boton(const QString& texto, const QString& id) {
    auto* b = new QPushButton(texto);
    b->setObjectName(id);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

}

LoginDialog::LoginDialog(DeliveryController* ctrl, QWidget* parent)
    : QDialog(parent), ctrl_(ctrl) {

    construirInterfaz();
    cargarPerfiles();
}

void LoginDialog::construirInterfaz() {

    setWindowTitle("DeliveryQt | Acceso");
    setMinimumSize(900, 590);
    resize(1020, 640);
    setModal(true);
    setStyleSheet(ESTILO);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(16);

    // Panel izquierdo
    auto* marca = new QFrame;
    marca->setObjectName("marca");
    marca->setMinimumWidth(260);

    auto* ml = new QVBoxLayout(marca);
    ml->setContentsMargins(24, 30, 24, 30);

    auto* moto = new QLabel("🛵");
    moto->setAlignment(Qt::AlignCenter);
    moto->setStyleSheet("font-size:78px;");

    auto* nombreMarca = new QLabel("DeliveryQt");
    nombreMarca->setObjectName("marcaTitulo");
    nombreMarca->setAlignment(Qt::AlignCenter);

    auto* frase = new QLabel("Tu pedido, más cerca de ti");
    frase->setObjectName("marcaTexto");
    frase->setAlignment(Qt::AlignCenter);
    frase->setWordWrap(true);

    auto* puntos = new QLabel(
        "✦  Servicio sencillo\n\n"
        "⚡  Entregas rápidas\n\n"
        "⌖  Todo más cerca"
        );

    puntos->setStyleSheet("color:white;font-size:14px;padding:18px;");

    ml->addStretch();
    ml->addWidget(moto);
    ml->addWidget(nombreMarca);
    ml->addWidget(frase);
    ml->addSpacing(24);
    ml->addWidget(puntos);
    ml->addStretch();

    // Panel derecho
    auto* contenido = new QFrame;
    contenido->setObjectName("contenido");

    auto* cl = new QVBoxLayout(contenido);
    cl->setContentsMargins(30, 28, 30, 26);
    cl->setSpacing(13);

    paginas_ = new QStackedWidget;

    // Página de acceso
    paginaAcceso_ = new QWidget;

    auto* al = new QVBoxLayout(paginaAcceso_);
    al->setContentsMargins(0, 0, 0, 0);
    al->setSpacing(14);

    auto* at = new QLabel("Bienvenido");
    at->setObjectName("titulo");

    auto* as = new QLabel(
        "Selecciona tu perfil para ingresar a DeliveryQt."
        );
    as->setObjectName("subtitulo");

    perfiles_ = new QComboBox;
    perfiles_->setMinimumHeight(44);

    auto* entrar = boton("Ingresar  →", "primario");
    auto* nuevo = boton("＋  Crear nuevo usuario", "secundario");

    al->addWidget(at);
    al->addWidget(as);
    al->addSpacing(18);
    al->addWidget(campo("Perfiles registrados"));
    al->addWidget(perfiles_);
    al->addStretch();
    al->addWidget(entrar);
    al->addWidget(nuevo);

    connect(entrar, &QPushButton::clicked,
            this, &LoginDialog::ingresarConPerfil);

    connect(nuevo, &QPushButton::clicked,
            this, &LoginDialog::mostrarRegistro);

    // Página de registro
    paginaRegistro_ = new QWidget;

    auto* rl = new QVBoxLayout(paginaRegistro_);
    rl->setContentsMargins(0, 0, 0, 0);
    rl->setSpacing(10);

    tituloFormulario_ = new QLabel("Crear cuenta de cliente");
    tituloFormulario_->setObjectName("titulo");

    auto* rs = new QLabel(
        "Completa tus datos. Tu perfil quedará guardado para próximas visitas."
        );

    rs->setObjectName("subtitulo");
    rs->setWordWrap(true);

    // Selector de tipo de usuario
    auto* selector = new QHBoxLayout;
    selector->setSpacing(8);

    grupoTipos_ = new QButtonGroup(this);
    grupoTipos_->setExclusive(true);

    btnCliente_ = new QToolButton;
    btnRepartidor_ = new QToolButton;
    btnEstablecimiento_ = new QToolButton;

    const QList<QToolButton*> botones = {
        btnCliente_,
        btnRepartidor_,
        btnEstablecimiento_
    };

    const QStringList textos = {
        "♙\nCliente",
        "🛵\nRepartidor",
        "▣\nEstablecimiento"
    };

    for (int i = 0; i < botones.size(); ++i) {
        botones[i]->setText(textos[i]);
        botones[i]->setCheckable(true);
        botones[i]->setMinimumHeight(68);
        botones[i]->setSizePolicy(
            QSizePolicy::Expanding,
            QSizePolicy::Preferred
            );

        grupoTipos_->addButton(botones[i], i);
        selector->addWidget(botones[i]);
    }

    btnCliente_->setChecked(true);

    // Formulario
    auto* form = new QFormLayout;
    form->setVerticalSpacing(9);
    form->setHorizontalSpacing(12);

    nombre_ = new QLineEdit;
    nombre_->setPlaceholderText("Nombre completo o nombre del negocio");

    vehiculo_ = new QLineEdit;
    vehiculo_->setPlaceholderText("Ej. Motocicleta");

    etiquetaVehiculo_ = campo("Vehículo");

    latitud_ = new QDoubleSpinBox;
    latitud_->setRange(-90, 90);
    latitud_->setDecimals(6);
    latitud_->setValue(-15.8402);

    longitud_ = new QDoubleSpinBox;
    longitud_->setRange(-180, 180);
    longitud_->setDecimals(6);
    longitud_->setValue(-70.0219);

    form->addRow(campo("Nombre"), nombre_);
    form->addRow(etiquetaVehiculo_, vehiculo_);
    form->addRow(campo("Latitud"), latitud_);
    form->addRow(campo("Longitud"), longitud_);

    error_ = new QLabel;
    error_->setObjectName("error");
    error_->setWordWrap(true);

    // Botones del formulario
    auto* acciones = new QHBoxLayout;

    auto* volver = boton("← Volver", "secundario");
    auto* crear = boton("Crear cuenta", "primario");

    acciones->addWidget(volver);
    acciones->addStretch();
    acciones->addWidget(crear);

    rl->addWidget(tituloFormulario_);
    rl->addWidget(rs);
    rl->addLayout(selector);
    rl->addLayout(form);
    rl->addStretch();
    rl->addWidget(error_);
    rl->addLayout(acciones);

    connect(volver, &QPushButton::clicked,
            this, &LoginDialog::mostrarAcceso);

    connect(crear, &QPushButton::clicked,
            this, &LoginDialog::registrarNuevo);

    connect(grupoTipos_, &QButtonGroup::idClicked,
            this, &LoginDialog::cambiarTipo);

    paginas_->addWidget(paginaAcceso_);
    paginas_->addWidget(paginaRegistro_);

    cl->addWidget(paginas_);

    root->addWidget(marca, 2);
    root->addWidget(contenido, 5);
}

void LoginDialog::cargarPerfiles() {

    perfiles_->clear();

    for (const auto& p : ctrl_->clientes()) {
        perfiles_->addItem(
            "Cliente · " + p.second.nombre(),
            QString("cliente:%1").arg(p.first)
            );
    }

    for (const auto& p : ctrl_->mensajeros()) {
        perfiles_->addItem(
            "Repartidor · " + p.second.nombre(),
            QString("repartidor:%1").arg(p.first)
            );
    }

    for (const auto& p : ctrl_->establecimientos()) {
        perfiles_->addItem(
            "Establecimiento · " + p.second.nombre(),
            QString("establecimiento:%1").arg(p.first)
            );
    }

    if (perfiles_->count() == 0) {
        perfiles_->addItem(
            "Todavía no hay perfiles. Crea el primero.",
            QString()
            );

        perfiles_->setEnabled(false);
    } else {
        perfiles_->setEnabled(true);
    }
}

void LoginDialog::mostrarRegistro() {
    error_->clear();
    paginas_->setCurrentWidget(paginaRegistro_);
}

void LoginDialog::mostrarAcceso() {
    cargarPerfiles();
    paginas_->setCurrentWidget(paginaAcceso_);
}

void LoginDialog::cambiarTipo(int id) {

    tipo_ = id == 0 ? "cliente"
            : id == 1 ? "repartidor"
                      : "establecimiento";

    const bool mensajero = (tipo_ == "repartidor");

    tituloFormulario_->setText(
        tipo_ == "cliente" ? "Crear cuenta de cliente"
        : mensajero ? "Registro de repartidor"
                           : "Registrar establecimiento"
        );

    etiquetaVehiculo_->setVisible(mensajero);
    vehiculo_->setVisible(mensajero);

    error_->clear();
}

void LoginDialog::registrarNuevo() {

    const QString nombre = nombre_->text().simplified();

    if (nombre.isEmpty()) {
        error_->setText("Escribe el nombre para continuar.");
        nombre_->setFocus();
        return;
    }

    const Ubicacion ub(
        latitud_->value(),
        longitud_->value()
        );

    Resultado r;

    if (tipo_ == "cliente") {
        r = ctrl_->registrarCliente(nombre, ub);
    }
    else if (tipo_ == "establecimiento") {
        r = ctrl_->registrarEstablecimiento(nombre, ub);
    }
    else {
        const QString vehiculo = vehiculo_->text().simplified();

        if (vehiculo.isEmpty()) {
            error_->setText("Indica el vehículo que utilizarás.");
            vehiculo_->setFocus();
            return;
        }

        r = ctrl_->registrarMensajero(nombre, vehiculo, ub);
    }

    if (!r.ok) {
        error_->setText(r.mensaje);
        return;
    }

    perfil_ = QString("%1:%2").arg(tipo_).arg(r.id);

    QMessageBox::information(
        this,
        "Cuenta creada",
        "Tu perfil se guardó correctamente. Ahora ingresarás a DeliveryQt."
        );

    accept();
}

void LoginDialog::ingresarConPerfil() {

    if (perfiles_->currentData().toString().isEmpty()) {
        mostrarRegistro();
        return;
    }

    perfil_ = perfiles_->currentData().toString();
    accept();
}