#pragma once
#include <utility>
#include <vector>
#include <QMainWindow>

class QAction;
class QComboBox;
class QDoubleSpinBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QStandardItemModel;
class QTabWidget;
class QTableView;
class QTextBrowser;
class DeliveryController;
class MapaWidget;
struct Resultado;

// VISTA principal (MVC). Solo muestra datos y delega todo en el controlador.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(DeliveryController* ctrl, QWidget* parent = nullptr);
    void aplicarSesion(const QString& perfilEtiqueta = QString());

signals:
    void sesionCerrada();
    void solicitarRegistro();

protected:
    void closeEvent(QCloseEvent* e) override;

private slots:
    void refrescarTodo();
    void onPestanaCambiada(int indice);
    void onAgregarItem();
    void onLocalOrdenCambiado();
    void onAgregarAlCarrito();
    void onQuitarDelCarrito();
    void onCrearOrden();
    void onAsignar();
    void onAvanzar();
    void onBoleta();
    void refrescarMenu();
    void refrescarResumen();
    void refrescarTrazado();
    void onExportar();
    void onImportar();

private:
    void construirUI();
    void aplicarEstilos();
    QWidget* crearTabMenu();
    QWidget* crearTabOrdenes();
    QWidget* crearTabTrazado();
    QWidget* crearTabTransacciones();
    QWidget* crearTabRegistrar();
    void refrescarCarrito();
    void informar(const Resultado& r);

    DeliveryController* ctrl_ = nullptr;
    QString perfilEtiqueta_;
    bool cerrandoHaciaRegistro_ = false;

    QTabWidget* tabs_ = nullptr;
    int indiceTabRegistrar_ = -1;
    int ultimoIndiceTabValido_ = 0;

    QLabel* lblSesion_ = nullptr;
    QAction* actImportar_ = nullptr;

    // menú
    QComboBox* cmbMenuLocal_ = nullptr;
    QStandardItemModel* modMenu_ = nullptr;
    QGroupBox* grpAgregarItem_ = nullptr;
    QLineEdit* ledItemNombre_ = nullptr;
    QDoubleSpinBox* spItemPrecio_ = nullptr;

    // órdenes
    QComboBox *cmbOrdCliente_ = nullptr, *cmbOrdLocal_ = nullptr, *cmbOrdItem_ = nullptr;
    QSpinBox* spOrdCantidad_ = nullptr;
    QStandardItemModel *modCarrito_ = nullptr, *modOrdenes_ = nullptr;
    QTableView *tblCarrito_ = nullptr, *tblOrdenes_ = nullptr;
    QLabel *lblResumen_ = nullptr, *lblContadores_ = nullptr;
    QPushButton* btnCrearOrden_ = nullptr;
    std::vector<std::pair<int, int>> carrito_;   // (idItem, cantidad)

    // trazado (sin alterar estilo interno de MapaWidget)
    QComboBox* cmbTrazado_ = nullptr;
    MapaWidget* mapa_ = nullptr;
    QTextBrowser* txtTrazado_ = nullptr;

    // transacciones
    QStandardItemModel* modTrans_ = nullptr;
};