#pragma once
#include <vector>
#include <QTimer>
#include <QWidget>
#include "model/Tipos.h"
#include "model/Ubicacion.h"

// VISTA: mapa GPS simulado con trazado animado (funcionalidad adicional 3)
class MapaWidget : public QWidget {
    Q_OBJECT
public:
    enum class Tipo { Establecimiento, Cliente, Mensajero };
    struct Punto { Ubicacion ub; QString etiqueta; Tipo tipo; };

    explicit MapaWidget(QWidget* parent = nullptr);

    void mostrarGeneral(const std::vector<Punto>& puntos);
    void mostrarOrden(const std::vector<Punto>& puntos, const Ubicacion& local, const Ubicacion& cliente,
                      EstadoOrden estado, double km, const Ubicacion* mensajero);

    QSize sizeHint() const override { return QSize(560, 400); }
    QSize minimumSizeHint() const override { return QSize(300, 220); }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    std::vector<Punto> puntos_;
    bool hayOrden_ = false;
    Ubicacion local_, cliente_;
    EstadoOrden estado_ = EstadoOrden::Pendiente;
    double km_ = 0.0;
    double progreso_ = 0.0;   // 0..1, posición del mensajero en el tramo local -> cliente
    QTimer timer_;
};
