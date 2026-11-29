#ifndef GEARVIEW_HPP
#define GEARVIEW_HPP

#pragma once
#include <QWidget>
#include "wb_core.hpp"

// Dibujo esquemático (vista superior) del tren de aterrizaje elegido.
// Se dibuja con QPainter: no usa imágenes ni archivos externos.
class GearView : public QWidget
{
public:
    explicit GearView(QWidget *parent = nullptr);
    void setGearType(wb::GearType type);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    wb::GearType type_ = wb::GearType::Tricycle;
};

#endif // GEARVIEW_HPP
