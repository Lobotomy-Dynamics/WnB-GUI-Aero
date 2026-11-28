#include "mainwindow.hpp"
#include "wb_units.hpp"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Peso y Balance");

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);

    // --- Selector de unidades ---
    auto *unitsRow = new QHBoxLayout;
    unitsRow->addWidget(new QLabel("Unidades:"));
    unitsCombo_ = new QComboBox;
    unitsCombo_->addItem("Métrico (kg / mm)");
    unitsCombo_->addItem("Imperial (lb / in)");
    unitsRow->addWidget(unitsCombo_);
    unitsRow->addStretch();
    root->addLayout(unitsRow);

    // --- Pesaje del tren triciclo ---
    auto *gearBox = new QGroupBox("Pesaje - tren triciclo");
    auto *grid = new QGridLayout(gearBox);
    grid->addWidget(new QLabel("Rueda"), 0, 0);
    grid->addWidget(new QLabel("Peso"), 0, 1);
    grid->addWidget(new QLabel("Brazo"), 0, 2);

    const char *names[3] = {"Principal izquierda", "Principal derecha", "Nariz"};
    for (int i = 0; i < 3; ++i) {
        weights_[i] = makeSpin(0, 100000, 1);
        arms_[i] = makeSpin(-100000, 100000, 1);
        grid->addWidget(new QLabel(names[i]), i + 1, 0);
        grid->addWidget(weights_[i], i + 1, 1);
        grid->addWidget(arms_[i], i + 1, 2);
    }
    root->addWidget(gearBox);

    // --- Resultado ---
    auto *resBox = new QGroupBox("Resultado (peso vacío)");
    auto *form = new QFormLayout(resBox);
    totalWeightLabel_ = new QLabel;
    cgLabel_ = new QLabel;
    momentLabel_ = new QLabel;
    form->addRow("Peso total:", totalWeightLabel_);
    form->addRow("CG (brazo):", cgLabel_);
    form->addRow("Momento:", momentLabel_);
    root->addWidget(resBox);

    setCentralWidget(central);

    // --- Valores iniciales (los mismos del test, en kg y mm) ---
    wb::WeighingData w{300, 305, 150};
    wb::GearConfig g;
    g.mainArm_mm = 1000;
    g.nosArm_mm = -400;
    updating_ = true;
    updateSuffixes();
    writeValues(w, g);
    updating_ = false;

    // El brazo de la principal derecha copia al de la izquierda
    arms_[1]->setEnabled(false);

    // --- Conexiones ---
    connect(unitsCombo_, &QComboBox::currentIndexChanged,
            this, &MainWindow::onUnitsChanged);
    for (int i = 0; i < 3; ++i)
        connect(weights_[i], &QDoubleSpinBox::valueChanged,
                this, [this](double) { recalculate(); });
    connect(arms_[0], &QDoubleSpinBox::valueChanged,
            this, [this](double v) { arms_[1]->setValue(v); recalculate(); });
    connect(arms_[2], &QDoubleSpinBox::valueChanged,
            this, [this](double) { recalculate(); });

    recalculate();
}

QDoubleSpinBox *MainWindow::makeSpin(double min, double max, int decimals)
{
    auto *s = new QDoubleSpinBox;
    s->setRange(min, max);
    s->setDecimals(decimals);
    s->setSingleStep(1.0);
    s->setMinimumWidth(120);
    return s;
}

void MainWindow::updateSuffixes()
{
    const QString ws = imperial_ ? " lb" : " kg";
    const QString as = imperial_ ? " in" : " mm";
    for (int i = 0; i < 3; ++i) {
        weights_[i]->setSuffix(ws);
        arms_[i]->setSuffix(as);
        arms_[i]->setDecimals(imperial_ ? 2 : 1);
    }
}

wb::WeighingData MainWindow::readWeighing() const
{
    auto toKg = [this](double v) { return imperial_ ? wb::lbToKg(v) : v; };
    wb::WeighingData w;
    w.leftMain_kg  = toKg(weights_[0]->value());
    w.rightMain_kg = toKg(weights_[1]->value());
    w.nose_kg      = toKg(weights_[2]->value());
    return w;
}

wb::GearConfig MainWindow::readGear() const
{
    auto toMm = [this](double v) { return imperial_ ? wb::inToMm(v) : v; };
    wb::GearConfig g;
    g.mainArm_mm = toMm(arms_[0]->value());
    g.nosArm_mm  = toMm(arms_[2]->value());
    return g;
}

void MainWindow::writeValues(const wb::WeighingData &w, const wb::GearConfig &g)
{
    auto fromKg = [this](double v) { return imperial_ ? wb::kgToLb(v) : v; };
    auto fromMm = [this](double v) { return imperial_ ? wb::mmToIn(v) : v; };
    weights_[0]->setValue(fromKg(w.leftMain_kg));
    weights_[1]->setValue(fromKg(w.rightMain_kg));
    weights_[2]->setValue(fromKg(w.nose_kg));
    arms_[0]->setValue(fromMm(g.mainArm_mm));
    arms_[1]->setValue(fromMm(g.mainArm_mm));
    arms_[2]->setValue(fromMm(g.nosArm_mm));
}

void MainWindow::onUnitsChanged(int index)
{
    // Leer con las unidades anteriores, cambiar, y volver a escribir
    const wb::WeighingData w = readWeighing();
    const wb::GearConfig g = readGear();

    updating_ = true;
    imperial_ = (index == 1);
    updateSuffixes();
    writeValues(w, g);
    updating_ = false;

    recalculate();
}

void MainWindow::recalculate()
{
    if (updating_)
        return;

    const wb::Result r = wb::emptyFromWeighing(readGear(), readWeighing());
    const wb::Dual wt = wb::weightDual(r.weight_kg);
    const wb::Dual cg = wb::armDual(r.cg_mm);

    totalWeightLabel_->setText(QString("%1 kg  |  %2 lb")
                                   .arg(wt.metric, 0, 'f', 1).arg(wt.imperial, 0, 'f', 1));
    cgLabel_->setText(QString("%1 mm  |  %2 in")
                          .arg(cg.metric, 0, 'f', 1).arg(cg.imperial, 0, 'f', 2));
    momentLabel_->setText(QString("%1 kg.mm  |  %2 lb.in")
                              .arg(r.moment_kgmm, 0, 'f', 0)
                              .arg(wb::momentToLbIn(r.moment_kgmm), 0, 'f', 0));
}