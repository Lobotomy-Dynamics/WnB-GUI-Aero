#pragma once
#include <QMainWindow>
#include "wb_core.hpp"

class QComboBox;
class QDoubleSpinBox;
class QLabel;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onUnitsChanged(int index);
    void recalculate();

private:
    QDoubleSpinBox *makeSpin(double min, double max, int decimals);
    wb::WeighingData readWeighing() const;   // devuelve kg
    wb::GearConfig   readGear() const;       // devuelve mm
    void writeValues(const wb::WeighingData &w, const wb::GearConfig &g);
    void updateSuffixes();

    bool imperial_ = false;
    bool updating_ = false;

    QComboBox *unitsCombo_ = nullptr;
    QDoubleSpinBox *weights_[3] = {};   // 0 = izq, 1 = der, 2 = nariz
    QDoubleSpinBox *arms_[3] = {};
    QLabel *totalWeightLabel_ = nullptr;
    QLabel *cgLabel_ = nullptr;
    QLabel *momentLabel_ = nullptr;
};