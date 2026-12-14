#include "MainWindow.h"
#include <algorithm>
#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QStandardItemModel>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableView>
#include <QTextBrowser>
#include <QTimer>
#include <QVBoxLayout>
#include "MapaWidget.h"
#include "controller/DeliveryController.h"

// ====================== utilidades de vista ======================
namespace {

const QString ESTILO_PRINCIPAL = R"(
QMainWindow {
    background-color: #eef2f8;
    color: #0f172a;
}

QWidget {
    color: #0f172a;
}

QMenuBar {
    background-color: #ffffff;
    border-bottom: 1px solid #dbe3ef;
    padding: 4px 8px;
    color: #0f172a;
}

QMenuBar::item {
    color: #0f172a;
    padding: 4px 10px;
    border-radius: 6px;
}

QMenuBar::item:selected {
    background-color: #e2e8f0;
    color: #0f172a;
}

QMenu {
    background-color: #ffffff;
    border: 1px solid #cbd5e1;
    border-radius: 8px;
    padding: 4px;
    color: #0f172a;
}

QMenu::item {
    color: #0f172a;
    padding: 6px 14px;
    border-radius: 5px;
}

QMenu::item:selected {
    background-color: #ff8618;
    color: #ffffff;
}

QTabWidget::pane {
    background-color: #ffffff;
    border: 1px solid #dbe3ef;
    border-radius: 12px;
    top: -1px;
}

QTabBar::tab {
    background-color: #e2e8f0;
    color: #1e293b;
    border: 1px solid #cbd5e1;
    border-bottom: none;
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
    padding: 9px 16px;
    margin-right: 4px;
    font-weight: 600;
}

QTabBar::tab:selected {
    background-color: #ffffff;
    color: #10264d;
    border-color: #dbe3ef;
    font-weight: 700;
}

QTabBar::tab:hover:!selected {
    background-color: #f1f5f9;
    color: #0f172a;
}

QGroupBox {
    background-color: #ffffff;
    border: 1px solid #dbe3ef;
    border-radius: 12px;
    margin-top: 12px;
    padding: 14px;
    font-weight: 700;
    color: #10264d;
}

QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 12px;
    padding: 2px 8px;
    background-color: #ffffff;
    color: #10264d;
    border-radius: 6px;
}

QLabel {
    color: #0f172a;
    background-color: transparent;
}

QLineEdit, QComboBox, QDoubleSpinBox, QSpinBox {
    background-color: #f8faff;
    border: 1px solid #cbd5e1;
    border-radius: 8px;
    padding: 7px 10px;
    color: #0f172a;
    min-height: 18px;
}

QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus, QSpinBox:focus {
    border: 2px solid #ff8618;
    background-color: #ffffff;
    color: #0f172a;
}

QComboBox QAbstractItemView {
    background-color: #ffffff;
    color: #0f172a;
    border: 1px solid #cbd5e1;
    selection-background-color: #ff8618;
    selection-color: #ffffff;
}

QPushButton {
    background-color: #10264d;
    color: #ffffff;
    border: none;
    border-radius: 8px;
    padding: 8px 14px;
    font-weight: 650;
}

QPushButton:hover {
    background-color: #1b3b73;
    color: #ffffff;
}

QPushButton:disabled {
    background-color: #e2e8f0;
    color: #64748b;
}

QPushButton#btnDestacado {
    background-color: #ff8618;
    color: #ffffff;
    font-weight: 750;
}

QPushButton#btnDestacado:hover {
    background-color: #ed7410;
    color: #ffffff;
}

QTableView {
    background-color: #ffffff;
    alternate-background-color: #f8fafc;
    border: 1px solid #dbe3ef;
    border-radius: 8px;
    gridline-color: #e2e8f0;
    color: #0f172a;
    selection-background-color: #fff3e6;
    selection-color: #0f172a;
}

QHeaderView::section {
    background-color: #f1f5f9;
    color: #0f172a;
    padding: 7px 8px;
    border: none;
    border-bottom: 1px solid #cbd5e1;
    border-right: 1px solid #e2e8f0;
    font-weight: 700;
}

QTextBrowser {
    background-color: #f8fafc;
    border: 1px solid #dbe3ef;
    border-radius: 8px;
    padding: 10px;
    color: #0f172a;
}

QStatusBar {
    background-color: #ffffff;
    border-top: 1px solid #dbe3ef;
    color: #0f172a;
}

QStatusBar QLabel {
    color: #0f172a;
    background-color: transparent;
}
)";
QStandardItem* celda(const QString& texto, Qt::Alignment al = Qt::AlignLeft | Qt::AlignVCenter) {
    auto* item = new QStandardItem(texto);
    item->setEditable(false);
    item->setTextAlignment(al);
    return item;
}

QStandardItem* celdaNum(const QString& texto) {
    return celda(texto, Qt::AlignRight | Qt::AlignVCenter);
}

QStandardItemModel* nuevoModelo(const QStringList& cabeceras, QObject* padre) {
    auto* m = new QStandardItemModel(padre);
    m->setHorizontalHeaderLabels(cabeceras);
    return m;
}

QTableView* nuevaTabla(QStandardItemModel* modelo) {
    auto* t = new QTableView;
    t->setModel(modelo);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setAlternatingRowColors(true);
    t->verticalHeader()->hide();
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    return t;
}

int idSeleccionado(QTableView* t) {
    const QModelIndexList sel = t->selectionModel()->selectedRows(0);
    return sel.isEmpty() ? 0 : sel.first().data().toInt();
}

void seleccionarId(QTableView* t, int id) {
    const QAbstractItemModel* m = t->model();
    for (int f = 0; f < m->rowCount(); ++f) {
        if (m->index(f, 0).data().toInt() == id) {
            t->selectRow(f);
            return;
        }
    }
}

void llenarCombo(QComboBox* c, const std::vector<std::pair<int, QString>>& datos) {
    const QSignalBlocker bloqueo(c);
    const int previo = c->currentData().toInt();
    c->clear();
    for (const auto& d : datos) {
        c->addItem(d.second, d.first);
    }
    const int pos = c->findData(previo);
    if (pos >= 0) {
        c->setCurrentIndex(pos);
    }
}

QString centrar(const QString& t, int ancho) {
    const int falta = std::max(0, ancho - static_cast<int>(t.size()));
    return QString(falta / 2, ' ') + t;
}

QString textoBoleta(const Orden& o, const Cliente& c, const Establecimiento& l, const Mensajero* m) {
    const int A = 56;
    const QString doble(A, '='), simple(A, '-');
    QString s;
    s += doble + "\n" + centrar("BOLETA DE VENTA", A) + "\n" + centrar(QString("Orden No. %1").arg(o.id()), A) + "\n" + doble + "\n";
    s += "CLIENTE\n  Nombre    : " + c.nombre() + QString("\n  Codigo    : %1\n  Ubicacion : ").arg(c.id()) + c.ubicacion().texto() + "\n";
    s += "ESTABLECIMIENTO\n  Nombre    : " + l.nombre() + "\n  Ubicacion : " + l.ubicacion().texto() + "\n";
    s += "MENSAJERO\n";
    if (m) {
        s += "  Nombre    : " + m->nombre() + "\n  Vehiculo  : " + m->vehiculo() + "\n";
    } else {
        s += "  (sin asignar)\n";
    }
    s += "ESTADO : " + nombreEstado(o.estado()) + "\n" + simple + "\n";
    s += QString("Cant").leftJustified(6) + QString("Descripcion").leftJustified(24) + QString("P.Unit").leftJustified(12) + "Importe\n" + simple + "\n";
    for (const LineaOrden& li : o.lineas()) {
        s += QString::number(li.cantidad).leftJustified(6) + li.nombre.left(22).leftJustified(24)
        + dinero(li.precio).leftJustified(12) + dinero(li.importe()) + "\n";
    }
    s += simple + "\n";
    s += QString("Distancia de envio").leftJustified(42) + QString::number(o.distanciaKm(), 'f', 2) + " km\n";
    s += QString("Subtotal").leftJustified(42) + dinero(o.subtotal()) + "\n";
    s += QString("Tarifa de envio").leftJustified(42) + dinero(o.tarifaEnvio()) + "\n";
    s += QString("TOTAL A PAGAR").leftJustified(42) + dinero(o.total()) + "\n" + simple + "\nHISTORIAL\n";
    int n = 1;
    for (const EventoHistorial& h : o.historial()) {
        s += QString("  %1. [%2] %3\n").arg(n++).arg(h.fecha, h.texto);
    }
    s += doble + "\n" + centrar("Gracias por su compra", A) + "\n" + doble + "\n";
    return s;
}

}  // namespace

// ====================== construcción ======================
MainWindow::MainWindow(DeliveryController* ctrl, QWidget* parent)
    : QMainWindow(parent), ctrl_(ctrl) {
    setWindowTitle("Delivery Puno - Simulación de servicio de delivery");
    resize(1180, 720);
    construirUI();
    aplicarEstilos();
    connect(ctrl_, &DeliveryController::datosCambiados, this, &MainWindow::refrescarTodo);
}

void MainWindow::aplicarEstilos() {
    setStyleSheet(ESTILO_PRINCIPAL);
}

void MainWindow::construirUI() {
    QMenu* archivo = menuBar()->addMenu("&Archivo");
    QAction* actExp = archivo->addAction("Exportar respaldo (JSON)...");
    actImportar_ = archivo->addAction("Recuperar / Importar respaldo (JSON)...");
    archivo->addSeparator();
    QAction* actIrRegistro = archivo->addAction("Ir a registro...");
    QAction* actSesion = archivo->addAction("Cambiar perfil / Cerrar sesión");
    QAction* actSalir = archivo->addAction("Salir");

    connect(actExp, &QAction::triggered, this, &MainWindow::onExportar);
    connect(actImportar_, &QAction::triggered, this, &MainWindow::onImportar);
    connect(actIrRegistro, &QAction::triggered, this, [this]() {
        cerrandoHaciaRegistro_ = true;
        ctrl_->cerrarSesion();
        emit solicitarRegistro();
        close();
    });
    connect(actSesion, &QAction::triggered, this, [this]() {
        cerrandoHaciaRegistro_ = true;
        ctrl_->cerrarSesion();
        emit sesionCerrada();
        close();
    });
    connect(actSalir, &QAction::triggered, this, [this]() {
        cerrandoHaciaRegistro_ = false;
        close();
    });

    tabs_ = new QTabWidget;
    tabs_->addTab(crearTabMenu(), "Menú");
    tabs_->addTab(crearTabOrdenes(), "Órdenes");
    tabs_->addTab(crearTabTrazado(), "Trazado de la orden");
    tabs_->addTab(crearTabTransacciones(), "Transacciones");
    indiceTabRegistrar_ = tabs_->addTab(crearTabRegistrar(), "Registrar");

    setCentralWidget(tabs_);

    lblSesion_ = new QLabel;
    statusBar()->addPermanentWidget(lblSesion_);

    connect(tabs_, &QTabWidget::currentChanged, this, &MainWindow::onPestanaCambiada);
}

QWidget* MainWindow::crearTabMenu() {
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);
    lay->setSpacing(12);

    auto* sup = new QHBoxLayout;
    auto* lblEst = new QLabel("Establecimiento:");
    lblEst->setStyleSheet("font-weight: 650; color: #10264d;");
    sup->addWidget(lblEst);
    cmbMenuLocal_ = new QComboBox;
    cmbMenuLocal_->setMinimumWidth(280);
    sup->addWidget(cmbMenuLocal_);
    sup->addStretch();
    lay->addLayout(sup);

    modMenu_ = nuevoModelo({"ID", "Ítem", "Precio"}, this);
    lay->addWidget(nuevaTabla(modMenu_), 1);

    grpAgregarItem_ = new QGroupBox("Agregar ítem al menú");
    auto* h = new QHBoxLayout(grpAgregarItem_);
    ledItemNombre_ = new QLineEdit;
    ledItemNombre_->setPlaceholderText("Nombre del ítem");
    spItemPrecio_ = new QDoubleSpinBox;
    spItemPrecio_->setRange(0, 9999);
    spItemPrecio_->setDecimals(2);
    spItemPrecio_->setPrefix("S/ ");
    auto* btn = new QPushButton("Agregar ítem");
    btn->setObjectName("btnDestacado");
    h->addWidget(ledItemNombre_, 1);
    h->addWidget(spItemPrecio_);
    h->addWidget(btn);
    lay->addWidget(grpAgregarItem_);

    connect(btn, &QPushButton::clicked, this, &MainWindow::onAgregarItem);
    connect(cmbMenuLocal_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refrescarMenu);
    return w;
}

QWidget* MainWindow::crearTabOrdenes() {
    auto* split = new QSplitter;
    split->setContentsMargins(10, 10, 10, 10);

    // ---- izquierda: nueva orden (carrito) ----
    auto* grp = new QGroupBox("Nueva orden");
    auto* lay = new QVBoxLayout(grp);
    lay->setSpacing(10);

    cmbOrdCliente_ = new QComboBox;
    cmbOrdLocal_ = new QComboBox;
    cmbOrdItem_ = new QComboBox;
    spOrdCantidad_ = new QSpinBox;
    spOrdCantidad_->setRange(1, 99);

    auto* form = new QFormLayout;
    form->addRow("Cliente:", cmbOrdCliente_);
    form->addRow("Establecimiento:", cmbOrdLocal_);
    form->addRow("Ítem:", cmbOrdItem_);
    form->addRow("Cantidad:", spOrdCantidad_);
    lay->addLayout(form);

    auto* hb = new QHBoxLayout;
    auto* btnAgregar = new QPushButton("Agregar al carrito");
    auto* btnQuitar = new QPushButton("Quitar seleccionado");
    hb->addWidget(btnAgregar);
    hb->addWidget(btnQuitar);
    lay->addLayout(hb);

    modCarrito_ = nuevoModelo({"ID", "Ítem", "Precio", "Cant.", "Importe"}, this);
    tblCarrito_ = nuevaTabla(modCarrito_);
    lay->addWidget(tblCarrito_, 1);

    lblResumen_ = new QLabel;
    lblResumen_->setWordWrap(true);
    lblResumen_->setStyleSheet("background-color: #f8faff; border: 1px solid #dbe3ef; border-radius: 8px; padding: 8px; color: #0f172a;");
    lay->addWidget(lblResumen_);

    btnCrearOrden_ = new QPushButton("Crear orden");
    btnCrearOrden_->setObjectName("btnDestacado");
    lay->addWidget(btnCrearOrden_);
    split->addWidget(grp);

    // ---- derecha: lista de órdenes ----
    auto* der = new QGroupBox("Órdenes");
    auto* lad = new QVBoxLayout(der);
    lad->setSpacing(10);

    lblContadores_ = new QLabel;
    lblContadores_->setStyleSheet("background-color: #f1f5f9; border-radius: 8px; padding: 8px 10px; font-weight: 600; color: #10264d;");
    lad->addWidget(lblContadores_);

    modOrdenes_ = nuevoModelo({"ID", "Cliente", "Establecimiento", "Mensajero", "Estado", "Dist. (km)", "Total"}, this);
    tblOrdenes_ = nuevaTabla(modOrdenes_);
    lad->addWidget(tblOrdenes_, 1);

    auto* hb2 = new QHBoxLayout;
    auto* btnAsignar = new QPushButton("Asignar mensajero más cercano");
    auto* btnAvanzar = new QPushButton("Avanzar estado");
    auto* btnBoleta = new QPushButton("Ver boleta");
    hb2->addWidget(btnAsignar);
    hb2->addWidget(btnAvanzar);
    hb2->addWidget(btnBoleta);
    lad->addLayout(hb2);

    split->addWidget(der);
    split->setStretchFactor(0, 4);
    split->setStretchFactor(1, 6);

    connect(btnAgregar, &QPushButton::clicked, this, &MainWindow::onAgregarAlCarrito);
    connect(btnQuitar, &QPushButton::clicked, this, &MainWindow::onQuitarDelCarrito);
    connect(btnCrearOrden_, &QPushButton::clicked, this, &MainWindow::onCrearOrden);
    connect(btnAsignar, &QPushButton::clicked, this, &MainWindow::onAsignar);
    connect(btnAvanzar, &QPushButton::clicked, this, &MainWindow::onAvanzar);
    connect(btnBoleta, &QPushButton::clicked, this, &MainWindow::onBoleta);
    connect(cmbOrdLocal_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onLocalOrdenCambiado);
    connect(cmbOrdCliente_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refrescarResumen);
    return split;
}

QWidget* MainWindow::crearTabTrazado() {
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);
    lay->setSpacing(10);

    auto* sup = new QHBoxLayout;
    auto* lblOrd = new QLabel("Orden:");
    lblOrd->setStyleSheet("font-weight: 650; color: #10264d;");
    sup->addWidget(lblOrd);
    cmbTrazado_ = new QComboBox;
    cmbTrazado_->setMinimumWidth(340);
    sup->addWidget(cmbTrazado_);
    sup->addStretch();
    lay->addLayout(sup);

    auto* split = new QSplitter;
    mapa_ = new MapaWidget; // Estética propia de MapaWidget sin modificar
    split->addWidget(mapa_);
    txtTrazado_ = new QTextBrowser;
    split->addWidget(txtTrazado_);
    split->setStretchFactor(0, 6);
    split->setStretchFactor(1, 4);
    lay->addWidget(split, 1);

    connect(cmbTrazado_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refrescarTrazado);
    return w;
}

QWidget* MainWindow::crearTabTransacciones() {
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);
    modTrans_ = nuevoModelo({"#", "Fecha", "Usuario", "Acción", "Detalle"}, this);
    lay->addWidget(nuevaTabla(modTrans_), 1);
    return w;
}

QWidget* MainWindow::crearTabRegistrar() {
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(24, 24, 24, 24);

    auto* grp = new QGroupBox("Registro de perfiles");
    auto* gl = new QVBoxLayout(grp);
    gl->setSpacing(14);

    auto* desc = new QLabel(
        "El registro se gestiona desde la pantalla de acceso. "
        "Al abrir esta pestaña volverás a esa pantalla para crear o seleccionar un perfil."
        );
    desc->setWordWrap(true);
    desc->setStyleSheet("color: #334155; font-size: 13px;");

    auto* btnIr = new QPushButton("Abrir pantalla de registro");
    btnIr->setObjectName("btnDestacado");
    connect(btnIr, &QPushButton::clicked, this, [this]() {
        onPestanaCambiada(indiceTabRegistrar_);
    });

    gl->addWidget(desc);
    gl->addWidget(btnIr, 0, Qt::AlignLeft);
    lay->addWidget(grp);
    lay->addStretch();
    return w;
}

void MainWindow::onPestanaCambiada(int indice) {
    if (indice == indiceTabRegistrar_) {
        const QSignalBlocker blocker(tabs_);
        tabs_->setCurrentIndex(ultimoIndiceTabValido_);
        cerrandoHaciaRegistro_ = true;
        ctrl_->cerrarSesion();
        emit solicitarRegistro();
        close();
        return;
    }
    if (indice >= 0) {
        ultimoIndiceTabValido_ = indice;
    }
}

// ====================== sesión / permisos ======================
void MainWindow::aplicarSesion(const QString& perfilEtiqueta) {
    perfilEtiqueta_ = perfilEtiqueta;
    const bool admin = ctrl_->esAdmin();
    grpAgregarItem_->setEnabled(admin);
    actImportar_->setEnabled(admin);

    const QSignalBlocker blocker(tabs_);
    tabs_->setCurrentIndex(1); // Pestaña Órdenes por defecto
    ultimoIndiceTabValido_ = 1;

    const QString detallePerfil = perfilEtiqueta_.isEmpty()
                                      ? QString("%1 (%2)").arg(ctrl_->usuarioActual().username, ctrl_->usuarioActual().rol)
                                      : perfilEtiqueta_;
    lblSesion_->setText(QString("Sesión: %1").arg(detallePerfil));
    refrescarTodo();
}

void MainWindow::closeEvent(QCloseEvent* e) {
    ctrl_->cerrarSesion();
    e->accept();
    if (!cerrandoHaciaRegistro_) {
        QApplication::quit();
    }
}

void MainWindow::informar(const Resultado& r) {
    if (r.ok) {
        statusBar()->showMessage(r.mensaje, 6000);
    } else {
        QMessageBox::warning(this, "Aviso", r.mensaje);
    }
}

// ====================== refresco de datos ======================
void MainWindow::refrescarTodo() {
    std::vector<std::pair<int, QString>> locales, clientes, ordenesCombo;
    for (const auto& par : ctrl_->establecimientos()) {
        locales.emplace_back(par.first, par.second.nombre());
    }
    for (const auto& par : ctrl_->clientes()) {
        clientes.emplace_back(par.first, par.second.nombre());
    }
    ordenesCombo.emplace_back(0, "(Vista general de todas las entidades)");
    for (const Orden* o : ctrl_->ordenesRecientesPrimero()) {
        const Cliente* c = ctrl_->cliente(o->idCliente());
        ordenesCombo.emplace_back(
            o->id(),
            QString("Orden %1 - %2 [%3]").arg(o->id()).arg(c ? c->nombre() : "?", nombreEstado(o->estado()))
            );
    }

    llenarCombo(cmbMenuLocal_, locales);
    llenarCombo(cmbOrdLocal_, locales);
    llenarCombo(cmbOrdCliente_, clientes);
    llenarCombo(cmbTrazado_, ordenesCombo);

    const bool puedeCrear = (cmbOrdCliente_->count() > 0) && (cmbOrdLocal_->count() > 0);
    if (btnCrearOrden_) {
        btnCrearOrden_->setEnabled(puedeCrear);
    }

    const int previa = idSeleccionado(tblOrdenes_);
    modOrdenes_->removeRows(0, modOrdenes_->rowCount());
    for (const Orden* o : ctrl_->ordenesRecientesPrimero()) {
        const Cliente* c = ctrl_->cliente(o->idCliente());
        const Establecimiento* l = ctrl_->establecimiento(o->idEstablecimiento());
        const Mensajero* m = ctrl_->mensajero(o->idMensajero());
        modOrdenes_->appendRow({
            celda(QString::number(o->id())),
            celda(c ? c->nombre() : "?"),
            celda(l ? l->nombre() : "?"),
            celda(m ? m->nombre() : "(sin asignar)"),
            celda(nombreEstado(o->estado())),
            celdaNum(QString::number(o->distanciaKm(), 'f', 2)),
            celdaNum(dinero(o->total()))
        });
    }
    if (previa) {
        seleccionarId(tblOrdenes_, previa);
    }

    lblContadores_->setText(
        QString("Pendientes: %1   |   Preparando: %2   |   En camino: %3   |   Entregadas: %4")
            .arg(ctrl_->contarPorEstado(EstadoOrden::Pendiente))
            .arg(ctrl_->contarPorEstado(EstadoOrden::Preparando))
            .arg(ctrl_->contarPorEstado(EstadoOrden::EnCamino))
            .arg(ctrl_->contarPorEstado(EstadoOrden::Entregado))
        );

    modTrans_->removeRows(0, modTrans_->rowCount());
    for (const Transaccion& t : ctrl_->transacciones()) {
        modTrans_->appendRow({
            celda(QString::number(t.id)),
            celda(t.fecha),
            celda(t.usuario),
            celda(t.accion),
            celda(t.detalle)
        });
    }

    refrescarMenu();
    onLocalOrdenCambiado();
    refrescarTrazado();
}

void MainWindow::refrescarMenu() {
    modMenu_->removeRows(0, modMenu_->rowCount());
    const Establecimiento* l = ctrl_->establecimiento(cmbMenuLocal_->currentData().toInt());
    if (!l) {
        return;
    }
    for (const ItemMenu& i : l->menu()) {
        modMenu_->appendRow({celda(QString::number(i.id)), celda(i.nombre), celdaNum(dinero(i.precio))});
    }
}

void MainWindow::onLocalOrdenCambiado() {
    static int ultimoLocal = -1;
    const int actual = cmbOrdLocal_->currentData().toInt();
    if (actual != ultimoLocal) {
        carrito_.clear();
        ultimoLocal = actual;
    }

    const QSignalBlocker b(cmbOrdItem_);
    cmbOrdItem_->clear();
    if (const Establecimiento* l = ctrl_->establecimiento(actual)) {
        for (const ItemMenu& i : l->menu()) {
            cmbOrdItem_->addItem(QString("%1 - %2").arg(i.nombre, dinero(i.precio)), i.id);
        }
    }
    refrescarCarrito();
}

void MainWindow::refrescarCarrito() {
    modCarrito_->removeRows(0, modCarrito_->rowCount());
    const Establecimiento* l = ctrl_->establecimiento(cmbOrdLocal_->currentData().toInt());
    if (l) {
        for (const auto& linea : carrito_) {
            const ItemMenu* it = l->buscarItem(linea.first);
            if (!it) {
                continue;
            }
            modCarrito_->appendRow({
                celda(QString::number(it->id)),
                celda(it->nombre),
                celdaNum(dinero(it->precio)),
                celdaNum(QString::number(linea.second)),
                celdaNum(dinero(it->precio * linea.second))
            });
        }
    }
    refrescarResumen();
}

void MainWindow::refrescarResumen() {
    const Establecimiento* l = ctrl_->establecimiento(cmbOrdLocal_->currentData().toInt());
    const Cliente* c = ctrl_->cliente(cmbOrdCliente_->currentData().toInt());
    if (!l || !c) {
        lblResumen_->setText("Registre al menos un cliente y un establecimiento.");
        return;
    }
    double subtotal = 0;
    for (const auto& linea : carrito_) {
        if (const ItemMenu* it = l->buscarItem(linea.first)) {
            subtotal += it->precio * linea.second;
        }
    }
    const double km = l->ubicacion().distanciaKm(c->ubicacion());
    const double tarifa = ctrl_->calcularTarifa(km);
    lblResumen_->setText(
        QString("Distancia: %1 km  |  Subtotal: %2  |  Envío: %3  |  <b>TOTAL: %4</b>")
            .arg(km, 0, 'f', 2)
            .arg(dinero(subtotal), dinero(tarifa), dinero(subtotal + tarifa))
        );
}

void MainWindow::refrescarTrazado() {
    std::vector<MapaWidget::Punto> puntos;
    for (const auto& p : ctrl_->establecimientos()) {
        puntos.push_back({p.second.ubicacion(), p.second.nombre(), MapaWidget::Tipo::Establecimiento});
    }
    for (const auto& p : ctrl_->clientes()) {
        puntos.push_back({p.second.ubicacion(), p.second.nombre(), MapaWidget::Tipo::Cliente});
    }
    for (const auto& p : ctrl_->mensajeros()) {
        puntos.push_back({p.second.ubicacion(), p.second.nombre(), MapaWidget::Tipo::Mensajero});
    }

    const Orden* o = ctrl_->orden(cmbTrazado_->currentData().toInt());
    if (!o) {
        mapa_->mostrarGeneral(puntos);
        txtTrazado_->setHtml(
            QString("<h3>Vista general</h3><p>Clientes: %1<br>Establecimientos: %2<br>Mensajeros: %3<br>Órdenes: %4</p>"
                    "<p>Seleccione una orden para ver su trazado.</p>")
                .arg(ctrl_->clientes().size())
                .arg(ctrl_->establecimientos().size())
                .arg(ctrl_->mensajeros().size())
                .arg(ctrl_->ordenes().size())
            );
        return;
    }

    const Cliente* c = ctrl_->cliente(o->idCliente());
    const Establecimiento* l = ctrl_->establecimiento(o->idEstablecimiento());
    const Mensajero* m = ctrl_->mensajero(o->idMensajero());
    if (!c || !l) {
        return;
    }

    Ubicacion posMens;
    if (m) {
        posMens = m->ubicacion();
    }
    mapa_->mostrarOrden(puntos, l->ubicacion(), c->ubicacion(), o->estado(), o->distanciaKm(), m ? &posMens : nullptr);

    QString html = QString("<h3>Orden %1 &mdash; %2</h3>").arg(o->id()).arg(nombreEstado(o->estado()));
    html += "<p><b>" + l->descripcion().toHtmlEscaped() + "</b><br><b>" + c->descripcion().toHtmlEscaped() + "</b><br>";
    html += m ? "<b>" + m->descripcion().toHtmlEscaped() + "</b>" : QString("Mensajero: (sin asignar)");
    html += QString("</p><p>Distancia: %1 km<br>Subtotal: %2<br>Envío: %3<br><b>Total: %4</b></p><p><b>Detalle</b></p><ul>")
                .arg(o->distanciaKm(), 0, 'f', 2)
                .arg(dinero(o->subtotal()), dinero(o->tarifaEnvio()), dinero(o->total()));
    for (const LineaOrden& li : o->lineas()) {
        html += QString("<li>%1 x %2 (%3)</li>").arg(li.cantidad).arg(li.nombre.toHtmlEscaped(), dinero(li.precio));
    }
    html += "</ul><p><b>Historial</b></p><ol>";
    for (const EventoHistorial& h : o->historial()) {
        html += QString("<li>%1 &mdash; %2</li>").arg(h.fecha, h.texto.toHtmlEscaped());
    }
    html += "</ol>";
    txtTrazado_->setHtml(html);
}

// ====================== acciones del usuario ======================
void MainWindow::onAgregarItem() {
    const Resultado r = ctrl_->agregarItem(cmbMenuLocal_->currentData().toInt(), ledItemNombre_->text(), spItemPrecio_->value());
    informar(r);
    if (r.ok) {
        ledItemNombre_->clear();
        spItemPrecio_->setValue(0);
    }
}

void MainWindow::onAgregarAlCarrito() {
    if (cmbOrdItem_->currentIndex() < 0) {
        QMessageBox::warning(this, "Aviso", "El establecimiento no tiene ítems en su menú.");
        return;
    }
    const int idItem = cmbOrdItem_->currentData().toInt();
    const int cantidad = spOrdCantidad_->value();
    auto it = std::find_if(carrito_.begin(), carrito_.end(),
                           [idItem](const std::pair<int, int>& l) { return l.first == idItem; });
    if (it != carrito_.end()) {
        it->second += cantidad;
    } else {
        carrito_.emplace_back(idItem, cantidad);
    }
    refrescarCarrito();
}

void MainWindow::onQuitarDelCarrito() {
    const int idItem = idSeleccionado(tblCarrito_);
    if (!idItem) {
        return;
    }
    carrito_.erase(std::remove_if(carrito_.begin(), carrito_.end(),
                                  [idItem](const std::pair<int, int>& l) { return l.first == idItem; }),
                   carrito_.end());
    refrescarCarrito();
}

void MainWindow::onCrearOrden() {
    const int idCli = cmbOrdCliente_->currentData().toInt();
    const int idLoc = cmbOrdLocal_->currentData().toInt();
    if (!ctrl_->cliente(idCli) || !ctrl_->establecimiento(idLoc)) {
        QMessageBox::warning(this, "Aviso", "Debe seleccionar un cliente y un establecimiento registrados.");
        return;
    }
    const Resultado r = ctrl_->crearOrden(idCli, idLoc, carrito_);
    if (r.ok) {
        carrito_.clear();
    }
    informar(r);
    if (r.ok) {
        refrescarCarrito();
        seleccionarId(tblOrdenes_, r.id);
    }
}

void MainWindow::onAsignar() {
    informar(ctrl_->asignarMensajero(idSeleccionado(tblOrdenes_)));
}

void MainWindow::onAvanzar() {
    const int id = idSeleccionado(tblOrdenes_);
    informar(ctrl_->avanzarEstado(id));
    if (id) {
        const int pos = cmbTrazado_->findData(id);
        if (pos >= 0) {
            cmbTrazado_->setCurrentIndex(pos);
        }
    }
}

void MainWindow::onBoleta() {
    const Orden* o = ctrl_->orden(idSeleccionado(tblOrdenes_));
    if (!o) {
        QMessageBox::warning(this, "Aviso", "Seleccione una orden.");
        return;
    }
    const Cliente* c = ctrl_->cliente(o->idCliente());
    const Establecimiento* l = ctrl_->establecimiento(o->idEstablecimiento());
    if (!c || !l) {
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle(QString("Boleta - Orden %1").arg(o->id()));
    dlg.resize(560, 640);
    auto* lay = new QVBoxLayout(&dlg);
    auto* txt = new QTextBrowser;
    txt->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    txt->setPlainText(textoBoleta(*o, *c, *l, ctrl_->mensajero(o->idMensajero())));
    lay->addWidget(txt);
    auto* cerrar = new QPushButton("Cerrar");
    cerrar->setObjectName("btnDestacado");
    connect(cerrar, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(cerrar);
    dlg.exec();
}

// ---- serialización (exportar y recuperar respaldo JSON) ----
void MainWindow::onExportar() {
    const QString ruta = QFileDialog::getSaveFileName(this, "Exportar respaldo", "respaldo_delivery.json", "JSON (*.json)");
    if (ruta.isEmpty()) {
        return;
    }
    informar(ctrl_->exportarRespaldo(ruta));
}

void MainWindow::onImportar() {
    const QString ruta = QFileDialog::getOpenFileName(this, "Recuperar respaldo", QString(), "JSON (*.json)");
    if (ruta.isEmpty()) {
        return;
    }
    if (QMessageBox::question(
            this,
            "Recuperar respaldo",
            "Se recuperarán y reemplazarán los datos actuales (clientes, locales, mensajeros y órdenes) desde el archivo JSON. ¿Continuar?"
            ) != QMessageBox::Yes) {
        return;
    }
    informar(ctrl_->importarRespaldo(ruta));
}