#include "MapaWidget.h"
#include <algorithm>
#include <QPainter>
#include <QPolygonF>

MapaWidget::MapaWidget(QWidget* parent) : QWidget(parent) {
    timer_.setInterval(40);
    connect(&timer_, &QTimer::timeout, this, [this]() {
        progreso_ += 0.01;
        if (progreso_ > 1.0) progreso_ = 0.0;
        update();
    });
}

void MapaWidget::mostrarGeneral(const std::vector<Punto>& puntos) {
    puntos_ = puntos;
    hayOrden_ = false;
    timer_.stop();
    update();
}

void MapaWidget::mostrarOrden(const std::vector<Punto>& puntos, const Ubicacion& local, const Ubicacion& cliente,
                              EstadoOrden estado, double km, const Ubicacion*) {
    puntos_ = puntos;
    hayOrden_ = true;
    local_ = local; cliente_ = cliente; estado_ = estado; km_ = km;
    progreso_ = 0.0;
    if (estado_ == EstadoOrden::EnCamino) timer_.start(); else timer_.stop();
    update();
}

void MapaWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor(244, 246, 249));

    // cuadrícula de fondo
    p.setPen(QColor(220, 224, 230));
    for (int x = 0; x < width(); x += 40) p.drawLine(x, 0, x, height());
    for (int y = 0; y < height(); y += 40) p.drawLine(0, y, width(), y);

    if (puntos_.empty()) {
        p.setPen(QColor(90, 90, 90));
        p.drawText(rect(), Qt::AlignCenter, "Sin datos para mostrar.\nRegistre entidades y cree órdenes.");
        return;
    }

    // límites geográficos (algoritmo STL: minmax_element)
    auto lat = std::minmax_element(puntos_.begin(), puntos_.end(),
        [](const Punto& a, const Punto& b) { return a.ub.latitud < b.ub.latitud; });
    auto lon = std::minmax_element(puntos_.begin(), puntos_.end(),
        [](const Punto& a, const Punto& b) { return a.ub.longitud < b.ub.longitud; });
    const double minLat = lat.first->ub.latitud, maxLat = lat.second->ub.latitud;
    const double minLon = lon.first->ub.longitud, maxLon = lon.second->ub.longitud;
    const double spanLat = std::max(maxLat - minLat, 0.004), spanLon = std::max(maxLon - minLon, 0.004);
    const double margen = 55.0;
    const double escala = std::min((width() - 2 * margen) / spanLon, (height() - 2 * margen) / spanLat);
    const double cLat = (minLat + maxLat) / 2.0, cLon = (minLon + maxLon) / 2.0;
    auto aPantalla = [&](const Ubicacion& u) {
        return QPointF(width() / 2.0 + (u.longitud - cLon) * escala, height() / 2.0 - (u.latitud - cLat) * escala);
    };

    // trazado de la orden seleccionada
    if (hayOrden_) {
        const QPointF a = aPantalla(local_), b = aPantalla(cliente_);
        p.setPen(QPen(QColor(41, 128, 185), 3));
        p.drawLine(a, b);
        p.setPen(QColor(41, 128, 185));
        p.drawText((a + b) / 2.0 + QPointF(8, -8), QString("%1 km").arg(km_, 0, 'f', 2));

        if (estado_ == EstadoOrden::EnCamino) {   // mensajero animado
            const QPointF pos = a + (b - a) * progreso_;
            p.setBrush(QColor(231, 76, 60));
            p.setPen(QPen(Qt::white, 2));
            p.drawEllipse(pos, 8, 8);
            p.setPen(QColor(192, 57, 43));
            p.drawText(pos + QPointF(12, -10), "En camino");
        }
    }

    // entidades
    for (const Punto& pt : puntos_) {
        const QPointF c = aPantalla(pt.ub);
        p.setPen(QPen(Qt::white, 1.5));
        switch (pt.tipo) {
        case Tipo::Establecimiento:
            p.setBrush(QColor(230, 126, 34));
            p.drawRoundedRect(QRectF(c.x() - 8, c.y() - 8, 16, 16), 3, 3);
            break;
        case Tipo::Cliente:
            p.setBrush(QColor(52, 152, 219));
            p.drawEllipse(c, 8, 8);
            break;
        case Tipo::Mensajero:
            p.setBrush(QColor(39, 174, 96));
            p.drawPolygon(QPolygonF({QPointF(c.x(), c.y() - 10), QPointF(c.x() - 9, c.y() + 7), QPointF(c.x() + 9, c.y() + 7)}));
            break;
        }
        p.setPen(QColor(40, 40, 40));
        p.drawText(c + QPointF(-30, 24), pt.etiqueta.left(18));
    }

    // leyenda
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(230, 126, 34)); p.drawRect(10, 10, 10, 10);
    p.setBrush(QColor(52, 152, 219)); p.drawEllipse(QPointF(15, 33), 5, 5);
    p.setBrush(QColor(39, 174, 96));  p.drawPolygon(QPolygonF({QPointF(15, 40), QPointF(10, 50), QPointF(20, 50)}));
    p.setPen(QColor(60, 60, 60));
    p.drawText(26, 20, "Establecimiento");
    p.drawText(26, 37, "Cliente");
    p.drawText(26, 52, "Mensajero");
}
