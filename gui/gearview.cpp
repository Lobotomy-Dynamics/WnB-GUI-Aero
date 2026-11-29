#include "gearview.hpp"

#include <QPainter>
#include <QPalette>
#include <algorithm>
#include <vector>

GearView::GearView(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(240, 240);
}

void GearView::setGearType(wb::GearType type)
{
    type_ = type;
    update();
}

QSize GearView::sizeHint() const
{
    return QSize(340, 340);
}

void GearView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QColor line   = palette().color(QPalette::WindowText);
    const QColor body   = palette().color(QPalette::Button);
    const QColor accent = palette().color(QPalette::Highlight);

    // Se dibuja en un cuadrado de 100 x 100 unidades, centrado y escalado
    const double side = std::min(width(), height());
    const double s = side / 100.0;
    const QPointF origin((width() - side) / 2.0, (height() - side) / 2.0);
    auto map = [&](double x, double y) { return origin + QPointF(x * s, y * s); };
    auto rect = [&](double x0, double y0, double x1, double y1) {
        return QRectF(map(x0, y0), map(x1, y1));
    };

    // Posición de las ruedas y etiquetas según el tipo de tren.
    // Para sumar un tren nuevo: agregar un caso acá.
    QPointF third(50, 20);
    QString thirdName = "Nariz";
    std::vector<double> mainYs = { 62.0 };
    std::vector<QString> leftNames = { "Principal izq." };
    std::vector<QString> rightNames = { "Principal der." };

    switch (type_) {
    case wb::GearType::Taildragger:
        third = QPointF(50, 89.5);
        thirdName = "Cola";
        mainYs = { 30.0 };
        break;
    case wb::GearType::TricycleDualMain:
        third = QPointF(50, 16);
        mainYs = { 54.0, 69.0 };
        leftNames = { "Tren 1 izq.", "Tren 2 izq." };
        rightNames = { "Tren 1 der.", "Tren 2 der." };
        break;
    case wb::GearType::Tricycle:
    default:
        break;
    }

    // ---------- Formas (con coordenadas lógicas) ----------
    p.save();
    p.translate(origin);
    p.scale(s, s);

    QPen pen(line, 0.9);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(body);
    p.drawRoundedRect(QRectF(8, 36, 84, 13), 2, 2);      // alas
    p.drawRoundedRect(QRectF(34, 80, 32, 6), 1.5, 1.5);  // estabilizador
    p.drawRoundedRect(QRectF(44, 8, 12, 84), 6, 6);      // fuselaje

    // Eje entre las ruedas de cada tren principal
    p.setPen(QPen(line, 0.7, Qt::DashLine));
    for (double y : mainYs)
        p.drawLine(QPointF(36, y), QPointF(64, y));

    auto wheel = [&](QPointF c, double w, double h, const QColor &fill) {
        p.setPen(QPen(line, 0.6));
        p.setBrush(fill);
        p.drawRoundedRect(QRectF(c.x() - w / 2, c.y() - h / 2, w, h), 0.8, 0.8);
    };
    for (double y : mainYs) {
        wheel(QPointF(36, y), 4, 10, line);   // izquierda
        wheel(QPointF(64, y), 4, 10, line);   // derecha
    }
    wheel(third, 3, 6.5, accent);             // nariz o cola
    p.restore();

    // ---------- Etiquetas (en píxeles) ----------
    QFont f = font();
    f.setPixelSize(std::max(9, static_cast<int>(side * 0.038)));
    p.setFont(f);
    p.setPen(line);

    p.drawText(rect(0, 0, 100, 7), Qt::AlignHCenter | Qt::AlignVCenter, "Frente");
    for (size_t i = 0; i < mainYs.size(); ++i) {
        const double y = mainYs[i];
        p.drawText(rect(0, y - 3, 31, y + 3),
                   Qt::AlignRight | Qt::AlignVCenter, leftNames[i]);
        p.drawText(rect(69, y - 3, 100, y + 3),
                   Qt::AlignLeft | Qt::AlignVCenter, rightNames[i]);
    }

    p.setPen(QPen(line, 1, Qt::DotLine));
    p.drawLine(map(52.5, third.y()), map(59, third.y()));
    p.setPen(line);
    p.drawText(rect(61, third.y() - 3, 100, third.y() + 3),
               Qt::AlignLeft | Qt::AlignVCenter, thirdName);

    p.drawText(rect(0, 94, 100, 100), Qt::AlignHCenter | Qt::AlignVCenter,
               "Vista superior (esquema)");
}