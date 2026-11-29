#include "mainwindow.hpp"
#include "wb_units.hpp"
#include "gearview.hpp"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <QDate>
#include <QDateEdit>
#include <QLineEdit>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QStatusBar>
#include <cmath>
#include <QDateTime>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QTextDocument>
#include <QAbstractTextDocumentLayout>
#include <QColor>
#include <QPainter>
#include <QRegularExpressionValidator>
#include <QShortcut>

namespace {

// Para sumar una configuración nueva: agregar el valor al enum GearType
// en wb_core.hpp, una entrada acá en kGears y otra en defaultsFor().
struct GearInfo {
    wb::GearType type;
    const char *name;
    const char *description;
    const char *thirdWheel;   // nombre de la rueda auxiliar
};

const GearInfo kGears[] = {
    { wb::GearType::Tricycle,
     "Triciclo (rueda de nariz)",
     "Dos ruedas principales detrás del CG y una rueda de nariz adelante.",
     "Nariz" },
    { wb::GearType::Taildragger,
     "Convencional (rueda de cola)",
     "Dos ruedas principales delante del CG y una rueda de cola atrás.",
     "Cola" },
    };

const GearInfo &infoFor(wb::GearType t)
{
    for (const GearInfo &gi : kGears)
        if (gi.type == t)
            return gi;
    return kGears[0];
}

// Valores de ejemplo (ficticios), en kg y mm
struct Defaults {
    wb::WeighingData w;
    wb::GearConfig g;
};

Defaults defaultsFor(wb::GearType t)
{
    Defaults d;
    d.g.type = t;
    if (t == wb::GearType::Taildragger) {
        d.w = { 330, 335, 35 };
        d.g.mainArm_mm = 850;
        d.g.nosArm_mm = 5200;
    } else {
        d.w = { 300, 305, 150 };
        d.g.mainArm_mm = 1000;
        d.g.nosArm_mm = -400;
    }
    return d;
}

// Los campos opcionales aceptan coma o punto como separador decimal
bool parseField(const QString &text, double &out)
{
    QString t = text.trimmed();
    if (t.isEmpty())
        return false;
    t.replace(',', '.');
    bool ok = false;
    const double v = t.toDouble(&ok);
    if (!ok || !std::isfinite(v))
        return false;
    out = v;
    return true;
}

QString fmtField(double v, int decimals)
{
    QString s = QString::number(v, 'f', decimals);
    s.replace('.', QLocale().decimalPoint());
    return s;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QString("Peso y Balance v%1").arg(QString::fromLatin1(APP_VERSION)));
    resize(1000, 720);   // tamaño al "restaurar" desde maximizada

    // F11 alterna entre maximizada y pantalla completa
    auto *fullScreenKey = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(fullScreenKey, &QShortcut::activated, this, [this]() {
        if (isFullScreen())
            showMaximized();
        else
            showFullScreen();
    });

    stack_ = new QStackedWidget(this);
    stack_->addWidget(buildSelectionPage());   // índice 0
    stack_->addWidget(buildDataPage());        // índice 1
    setCentralWidget(stack_);
}

// ======================= Página 1: selección =======================

QWidget *MainWindow::buildSelectionPage()
{
    auto *page = new QWidget;
    auto *root = new QVBoxLayout(page);

    auto *title = new QLabel("Seleccione la configuración del tren de aterrizaje");
    QFont f = title->font();
    f.setBold(true);
    f.setPointSize(f.pointSize() + 2);
    title->setFont(f);
    root->addWidget(title);

    gearList_ = new QListWidget;
    for (const GearInfo &gi : kGears) {
        auto *item = new QListWidgetItem(QString::fromUtf8(gi.name), gearList_);
        item->setData(Qt::UserRole, static_cast<int>(gi.type));
    }
    auto *mid = new QHBoxLayout;      // lista a la izquierda, dibujo a la derecha
    auto *left = new QVBoxLayout;
    left->addWidget(gearList_);

    gearDescLabel_ = new QLabel;
    gearDescLabel_->setWordWrap(true);
    left->addWidget(gearDescLabel_);
    mid->addLayout(left, 1);
    gearView_ = new GearView;
    mid->addWidget(gearView_, 1);
    root->addLayout(mid, 1);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    nextButton_ = new QPushButton("Siguiente");
    nextButton_->setDefault(true);
    buttons->addWidget(nextButton_);
    root->addLayout(buttons);

    connect(gearList_, &QListWidget::currentRowChanged,
            this, &MainWindow::onGearSelectionChanged);
    connect(gearList_, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem *) { onNext(); });
    connect(nextButton_, &QPushButton::clicked, this, &MainWindow::onNext);

    gearList_->setCurrentRow(0);
    return page;
}

wb::GearType MainWindow::selectedType() const
{
    const QListWidgetItem *item = gearList_->currentItem();
    if (!item)
        return wb::GearType::Tricycle;
    return static_cast<wb::GearType>(item->data(Qt::UserRole).toInt());
}

void MainWindow::onGearSelectionChanged()
{
    const bool hasSelection = gearList_->currentRow() >= 0;
    nextButton_->setEnabled(hasSelection);
    if (hasSelection) {
        gearDescLabel_->setText(QString::fromUtf8(infoFor(selectedType()).description));
        gearView_->setGearType(selectedType());
    } else {
        gearDescLabel_->clear();
    }
}

void MainWindow::onNext()
{
    if (gearList_->currentRow() < 0)
        return;

    currentType_ = selectedType();
    const GearInfo &info = infoFor(currentType_);

    gearTitleLabel_->setText("Configuración: " + QString::fromUtf8(info.name));
    thirdWheelLabel_->setText(QString::fromUtf8(info.thirdWheel));

    loadDefaults(currentType_);
    clearResults();
    stack_->setCurrentIndex(1);
}

void MainWindow::onBack()
{
    stack_->setCurrentIndex(0);
}

// ======================= Página 2: datos y cálculo =======================

QWidget *MainWindow::buildDataPage()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);   // scroll arriba + botones abajo

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *content = new QWidget;
    auto *root = new QVBoxLayout(content);  // todo el contenido va acá
    scroll->setWidget(content);
    outer->addWidget(scroll, 1);

    // --- Encabezado: configuración elegida + unidades ---
    auto *top = new QHBoxLayout;
    gearTitleLabel_ = new QLabel;
    QFont f = gearTitleLabel_->font();
    f.setBold(true);
    gearTitleLabel_->setFont(f);
    top->addWidget(gearTitleLabel_);
    top->addStretch();
    top->addWidget(new QLabel("Unidades:"));
    unitsCombo_ = new QComboBox;
    unitsCombo_->addItem("Métrico (kg / mm)");
    unitsCombo_->addItem("Imperial (lb / in)");
    top->addWidget(unitsCombo_);
    root->addLayout(top);

    // --- Información general del pesado ---
    auto *infoBox = new QGroupBox("Información general del pesado");
    auto *infoForm = new QFormLayout(infoBox);

    scaleModelEdit_ = new QLineEdit;
    scaleModelEdit_->setPlaceholderText("Marca y modelo de la balanza");

    dateEdit_ = new QDateEdit(QDate::currentDate());
    dateEdit_->setCalendarPopup(true);
    dateEdit_->setDisplayFormat("dd/MM/yyyy");

    aircraftModelEdit_ = new QLineEdit;
    aircraftModelEdit_->setPlaceholderText("Ej.: modelo y versión");

    registrationEdit_ = new QLineEdit;
    registrationEdit_->setMaxLength(10);

    operatorEdit_ = new QLineEdit;
    operatorEdit_->setPlaceholderText("Nombre y apellido");

    infoForm->addRow("Modelo de balanza:", scaleModelEdit_);
    infoForm->addRow("Fecha de pesado:", dateEdit_);
    infoForm->addRow("Modelo de aeronave:", aircraftModelEdit_);
    infoForm->addRow("Matrícula:", registrationEdit_);
    infoForm->addRow("Persona a cargo del pesado:", operatorEdit_);
    root->addWidget(infoBox);

    // La matrícula siempre en mayúsculas
    connect(registrationEdit_, &QLineEdit::textEdited, this,
            [this](const QString &t) {
                const int pos = registrationEdit_->cursorPosition();
                registrationEdit_->setText(t.toUpper());
                registrationEdit_->setCursorPosition(pos);
            });

    // --- Pesaje ---
    auto *gearBox = new QGroupBox("Pesaje");
    auto *grid = new QGridLayout(gearBox);
    grid->addWidget(new QLabel("Rueda"), 0, 0);
    grid->addWidget(new QLabel("Peso"), 0, 1);
    grid->addWidget(new QLabel("Brazo"), 0, 2);

    thirdWheelLabel_ = new QLabel;
    QWidget *rowLabels[3] = {
        new QLabel("Principal izquierda"),
        new QLabel("Principal derecha"),
        thirdWheelLabel_
    };
    for (int i = 0; i < 3; ++i) {
        weights_[i] = makeSpin(0, 100000, 1);
        arms_[i] = makeSpin(-100000, 100000, 1);
        grid->addWidget(rowLabels[i], i + 1, 0);
        grid->addWidget(weights_[i], i + 1, 1);
        grid->addWidget(arms_[i], i + 1, 2);
    }
    // --- MAC y LEMAC (opcionales) ---
    const QRegularExpression numRx("^-?[0-9]*[.,]?[0-9]*$");
    macEdit_ = new QLineEdit;
    lemacEdit_ = new QLineEdit;
    for (QLineEdit *e : {macEdit_, lemacEdit_}) {
        e->setPlaceholderText("Opcional");
        e->setValidator(new QRegularExpressionValidator(numRx, e));
        e->setMinimumWidth(120);
    }
    macEdit_->setToolTip("Longitud de la cuerda media aerodinámica. "
                         "Si MAC o LEMAC están vacíos, no se calcula el %MAC.");
    lemacEdit_->setToolTip("Brazo del borde de ataque de la MAC, medido desde el datum. "
                           "Si MAC o LEMAC están vacíos, no se calcula el %MAC.");
    macUnitLabel_ = new QLabel;
    lemacUnitLabel_ = new QLabel;
    grid->addWidget(new QLabel("MAC"), 4, 0);
    grid->addWidget(macEdit_, 4, 1);
    grid->addWidget(macUnitLabel_, 4, 2);
    grid->addWidget(new QLabel("LEMAC"), 5, 0);
    grid->addWidget(lemacEdit_, 5, 1);
    grid->addWidget(lemacUnitLabel_, 5, 2);

    // Si cambia un dato, el resultado anterior queda obsoleto
    connect(macEdit_, &QLineEdit::textChanged, this,
            [this](const QString &) { if (!updating_) clearResults(); });
    connect(lemacEdit_, &QLineEdit::textChanged, this,
            [this](const QString &) { if (!updating_) clearResults(); });

    root->addWidget(gearBox);

    // --- Elementos adicionales ---
    auto *extrasBox = new QGroupBox("Elementos adicionales");
    auto *extrasBoxLayout = new QVBoxLayout(extrasBox);

    extrasScroll_ = new QScrollArea;
    extrasScroll_->setWidgetResizable(true);
    extrasScroll_->setMinimumHeight(110);   // crece si hay espacio, scrollea si no

    auto *extrasContent = new QWidget;
    extrasLayout_ = new QVBoxLayout(extrasContent);
    extrasLayout_->setContentsMargins(4, 4, 4, 4);
    extrasLayout_->addStretch();          // mantiene las filas arriba
    extrasScroll_->setWidget(extrasContent);
    extrasBoxLayout->addWidget(extrasScroll_, 1);

    auto *addExtraButton = new QPushButton("Agregar elemento");
    auto *extrasButtons = new QHBoxLayout;
    extrasButtons->addWidget(addExtraButton);
    extrasButtons->addStretch();
    extrasBoxLayout->addLayout(extrasButtons);
    root->addWidget(extrasBox, 1);

    connect(addExtraButton, &QPushButton::clicked, this, &MainWindow::onAddExtra);

    // El brazo de la principal derecha copia al de la izquierda
    arms_[1]->setEnabled(false);

    // --- Resultado ---
    auto *resBox = new QGroupBox("Resultado");
    resultForm_ = new QFormLayout(resBox);
    emptyWeightLabel_ = new QLabel;
    emptyCgLabel_ = new QLabel;
    totalWeightLabel_ = new QLabel;
    cgLabel_ = new QLabel;
    momentLabel_ = new QLabel;
    macEmptyLabel_ = new QLabel;
    macFinalLabel_ = new QLabel;
    statusLabel_ = new QLabel;
    statusLabel_->setWordWrap(true);
    resultForm_->addRow("Peso vacío:", emptyWeightLabel_);
    resultForm_->addRow("CG vacío:", emptyCgLabel_);
    resultForm_->addRow("Peso final:", totalWeightLabel_);
    resultForm_->addRow("CG final:", cgLabel_);
    resultForm_->addRow("Momento final:", momentLabel_);
    resultForm_->addRow("%MAC vacío:", macEmptyLabel_);
    resultForm_->addRow("%MAC final:", macFinalLabel_);
    resultForm_->addRow(statusLabel_);
    root->addWidget(resBox);

    // --- Botones ---
    auto *buttons = new QHBoxLayout;
    auto *backButton = new QPushButton("Volver");
    auto *saveButton = new QPushButton("Guardar");
    auto *loadButton = new QPushButton("Cargar");
    exportButton_ = new QPushButton("Exportar PDF");
    exportButton_->setVisible(false);   // aparece recién después de calcular
    auto *calcButton = new QPushButton("Calcular");
    calcButton->setDefault(true);
    buttons->addWidget(backButton);
    buttons->addWidget(saveButton);
    buttons->addWidget(loadButton);
    buttons->addStretch();
    buttons->addWidget(exportButton_);
    buttons->addWidget(calcButton);
    outer->addLayout(buttons);

    connect(saveButton, &QPushButton::clicked, this, &MainWindow::onSave);
    connect(loadButton, &QPushButton::clicked, this, &MainWindow::onLoad);
    connect(exportButton_, &QPushButton::clicked, this, &MainWindow::onExportPdf);

    // --- Conexiones ---
    connect(backButton, &QPushButton::clicked, this, &MainWindow::onBack);
    connect(calcButton, &QPushButton::clicked, this, &MainWindow::onCalculate);
    connect(unitsCombo_, &QComboBox::currentIndexChanged,
            this, &MainWindow::onUnitsChanged);

    // Si el usuario cambia un dato, el resultado anterior queda obsoleto
    for (int i = 0; i < 3; ++i)
        connect(weights_[i], &QDoubleSpinBox::valueChanged,
                this, [this](double) { if (!updating_) clearResults(); });
    connect(arms_[0], &QDoubleSpinBox::valueChanged,
            this, [this](double v) {
                arms_[1]->setValue(v);
                if (!updating_) clearResults();
            });
    connect(arms_[2], &QDoubleSpinBox::valueChanged,
            this, [this](double) { if (!updating_) clearResults(); });

    updateSuffixes();
    clearResults();
    return page;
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
    const int armDecimals = imperial_ ? 2 : 1;
    for (int i = 0; i < 3; ++i) {
        weights_[i]->setSuffix(ws);
        arms_[i]->setSuffix(as);
        arms_[i]->setDecimals(armDecimals);
    }
    for (const ExtraRow &er : extraRows_) {
        er.weight->setSuffix(ws);
        er.arm->setSuffix(as);
        er.arm->setDecimals(armDecimals);
    }
    if (macUnitLabel_) {
        const QString u = imperial_ ? "in" : "mm";
        macUnitLabel_->setText(u);
        lemacUnitLabel_->setText(u);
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
    g.type = currentType_;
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

void MainWindow::loadDefaults(wb::GearType type)
{
    const Defaults d = defaultsFor(type);
    updating_ = true;
    writeValues(d.w, d.g);
    updating_ = false;
}

void MainWindow::clearResults()
{
    const QString dash = QString::fromUtf8("—");
    emptyWeightLabel_->setText(dash);
    emptyCgLabel_->setText(dash);
    totalWeightLabel_->setText(dash);
    cgLabel_->setText(dash);
    momentLabel_->setText(dash);
    statusLabel_->clear();
    if (exportButton_)
        exportButton_->setVisible(false);
    if (resultForm_) {
        resultForm_->setRowVisible(macEmptyLabel_, false);
        resultForm_->setRowVisible(macFinalLabel_, false);
    }
}

MainWindow::MacInput MainWindow::readMac() const
{
    MacInput m;
    double mac = 0, lemac = 0;
    // Si cualquiera de los dos está vacío (o no es un número), no se incluye
    if (parseField(macEdit_->text(), mac) && parseField(lemacEdit_->text(), lemac)) {
        m.mac_mm   = imperial_ ? wb::inToMm(mac)   : mac;
        m.lemac_mm = imperial_ ? wb::inToMm(lemac) : lemac;
        m.present = (m.mac_mm > 0);
        m.invalid = !m.present;
    }
    return m;
}

void MainWindow::onUnitsChanged(int index)
{
    // Leer con las unidades anteriores, cambiar, y volver a escribir.
    // El resultado ya muestra ambos sistemas, así que no se borra.
    const wb::WeighingData w = readWeighing();
    const wb::GearConfig g = readGear();
    const std::vector<wb::Station> extras = readExtras();

    updating_ = true;
    auto convertEdit = [this, index](QLineEdit *e) {
        double v = 0;
        if (!parseField(e->text(), v))
            return;
        const double mm = imperial_ ? wb::inToMm(v) : v;   // imperial_ todavía es el valor anterior
        const bool toImperial = (index == 1);
        e->setText(fmtField(toImperial ? wb::mmToIn(mm) : mm, toImperial ? 2 : 1));
    };
    convertEdit(macEdit_);
    convertEdit(lemacEdit_);
    imperial_ = (index == 1);
    updateSuffixes();
    writeValues(w, g);
    for (size_t i = 0; i < extraRows_.size(); ++i) {
        const double kg = extras[i].weight_kg;
        const double mm = extras[i].arm_mm;
        extraRows_[i].weight->setValue(imperial_ ? wb::kgToLb(kg) : kg);
        extraRows_[i].arm->setValue(imperial_ ? wb::mmToIn(mm) : mm);
    }
    updating_ = false;
}

void MainWindow::onCalculate()
{
    const wb::Result empty = wb::emptyFromWeighing(readGear(), readWeighing());

    if (empty.weight_kg <= 0) {
        clearResults();
        statusLabel_->setText("Ingrese al menos un peso mayor que cero.");
        return;
    }

    const std::vector<wb::Station> extras = readExtras();
    const wb::Result total = wb::compute(empty, extras);

    if (total.weight_kg <= 0) {
        clearResults();
        statusLabel_->setText("El peso final es cero o negativo: revise los elementos adicionales.");
        return;
    }

    auto fmtWeight = [](double kg) {
        return QString("%1 kg  |  %2 lb")
        .arg(kg, 0, 'f', 1).arg(wb::kgToLb(kg), 0, 'f', 1);
    };
    auto fmtArm = [](double mm) {
        return QString("%1 mm  |  %2 in")
        .arg(mm, 0, 'f', 1).arg(wb::mmToIn(mm), 0, 'f', 2);
    };

    emptyWeightLabel_->setText(fmtWeight(empty.weight_kg));
    emptyCgLabel_->setText(fmtArm(empty.cg_mm));
    totalWeightLabel_->setText(fmtWeight(total.weight_kg));
    cgLabel_->setText(fmtArm(total.cg_mm));
    momentLabel_->setText(QString("%1 kg.mm  |  %2 lb.in")
                              .arg(total.moment_kgmm, 0, 'f', 0)
                              .arg(wb::momentToLbIn(total.moment_kgmm), 0, 'f', 0));

    QString status = QString("Incluye %1 elemento(s) adicional(es).").arg(extras.size());
    const MacInput mac = readMac();
    if (mac.present) {
        auto fmtPct = [](double v) { return QString("%1 %").arg(v, 0, 'f', 1); };
        macEmptyLabel_->setText(fmtPct(wb::percentMac(empty.cg_mm, mac.lemac_mm, mac.mac_mm)));
        macFinalLabel_->setText(fmtPct(wb::percentMac(total.cg_mm, mac.lemac_mm, mac.mac_mm)));
    } else if (mac.invalid) {
        status += "\nLa MAC debe ser mayor que cero: no se calcula el %MAC.";
    }
    resultForm_->setRowVisible(macEmptyLabel_, mac.present);
    resultForm_->setRowVisible(macFinalLabel_, mac.present);

    statusLabel_->setText(status);
    exportButton_->setVisible(true);
}

void MainWindow::onAddExtra()
{
    auto *row = new QWidget;
    auto *lay = new QHBoxLayout(row);
    lay->setContentsMargins(0, 0, 0, 0);

    ExtraRow er;
    er.widget = row;
    er.name = new QLineEdit;
    er.name->setPlaceholderText("Descripción (ej.: equipaje, radio)");
    er.weight = makeSpin(-100000, 100000, 1);
    er.arm = makeSpin(-100000, 100000, 1);
    er.weight->setToolTip("Peso (puede ser negativo si se retira un elemento)");
    er.arm->setToolTip("Brazo respecto al datum");
    er.weight->setSuffix(imperial_ ? " lb" : " kg");
    er.arm->setSuffix(imperial_ ? " in" : " mm");
    er.arm->setDecimals(imperial_ ? 2 : 1);
    auto *removeButton = new QPushButton("Quitar");

    lay->addWidget(er.name, 1);
    lay->addWidget(er.weight);
    lay->addWidget(er.arm);
    lay->addWidget(removeButton);

    // Se inserta antes del stretch final
    extrasLayout_->insertWidget(extrasLayout_->count() - 1, row);
    extraRows_.push_back(er);

    // Si el usuario cambia un dato, el resultado anterior queda obsoleto
    connect(er.weight, &QDoubleSpinBox::valueChanged,
            this, [this](double) { if (!updating_) clearResults(); });
    connect(er.arm, &QDoubleSpinBox::valueChanged,
            this, [this](double) { if (!updating_) clearResults(); });
    connect(removeButton, &QPushButton::clicked,
            this, [this, row]() { removeExtraRow(row); });

    // Mostrar la fila nueva: scroll hasta el final y foco en la descripción
    QScrollBar *bar = extrasScroll_->verticalScrollBar();
    QTimer::singleShot(0, bar, [bar]() { bar->setValue(bar->maximum()); });
    er.name->setFocus();
}

void MainWindow::removeExtraRow(QWidget *row)
{
    for (auto it = extraRows_.begin(); it != extraRows_.end(); ++it) {
        if (it->widget == row) {
            extraRows_.erase(it);
            break;
        }
    }
    row->hide();
    row->deleteLater();
    clearResults();
}

std::vector<wb::Station> MainWindow::readExtras() const
{
    std::vector<wb::Station> out;
    for (const ExtraRow &er : extraRows_) {
        wb::Station s;
        s.name = er.name->text().trimmed().toStdString();
        s.weight_kg = imperial_ ? wb::lbToKg(er.weight->value()) : er.weight->value();
        s.arm_mm    = imperial_ ? wb::inToMm(er.arm->value())    : er.arm->value();
        out.push_back(s);
    }
    return out;
}

// ======================= Guardado y carga (JSON) =======================

namespace {

const int kFileVersion = 1;

// Límites de validación al cargar (en kg y mm). 45000 kg equivale a unas
// 99200 lb, así que entra en los campos tanto en métrico como en imperial.
const double kMaxWeight_kg = 45000.0;
const double kMaxArm_mm = 100000.0;

const char *gearTypeToString(wb::GearType t)
{
    return t == wb::GearType::Taildragger ? "taildragger" : "tricycle";
}

bool gearTypeFromString(const QString &s, wb::GearType &out)
{
    if (s == "tricycle")    { out = wb::GearType::Tricycle;    return true; }
    if (s == "taildragger") { out = wb::GearType::Taildragger; return true; }
    return false;
}

bool readNum(const QJsonObject &o, const char *key,
             double min, double max, double &out)
{
    const QJsonValue v = o.value(key);
    if (!v.isDouble())
        return false;
    const double d = v.toDouble();
    if (!std::isfinite(d) || d < min || d > max)
        return false;
    out = d;
    return true;
}

// Todo lo que se lee de un archivo, ya validado
struct LoadedData {
    wb::GearType type = wb::GearType::Tricycle;
    bool imperial = false;
    QString scaleModel, aircraftModel, registration, operatorName;
    QDate date;
    wb::WeighingData w;
    wb::GearConfig g;
    std::vector<wb::Station> extras;
    bool hasMac = false;
    double mac_mm = 0, lemac_mm = 0;
};

// Devuelve una cadena vacía si todo está bien; si no, el motivo del error.
QString parseFile(const QByteArray &bytes, LoadedData &d)
{
    QJsonParseError perr;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &perr);
    if (perr.error != QJsonParseError::NoError)
        return "El archivo no es un JSON válido: " + perr.errorString();
    if (!doc.isObject())
        return "El archivo no tiene el formato esperado.";

    const QJsonObject root = doc.object();

    const int version = root.value("version").toInt(0);
    if (version < 1)
        return "El archivo no es un pesaje de esta aplicación (falta la versión).";
    if (version > kFileVersion)
        return "El archivo fue creado con una versión más nueva de la aplicación.";

    if (!gearTypeFromString(root.value("gear_type").toString(), d.type))
        return "Tipo de tren de aterrizaje desconocido.";
    d.imperial = (root.value("units").toString() == "imperial");

    const QJsonObject info = root.value("info").toObject();
    d.scaleModel    = info.value("scale_model").toString();
    d.aircraftModel = info.value("aircraft_model").toString();
    d.registration  = info.value("registration").toString().toUpper();
    d.operatorName  = info.value("operator").toString();
    d.date = QDate::fromString(info.value("date").toString(), Qt::ISODate);

    const QJsonObject wt = root.value("weighing").toObject();
    if (!readNum(wt, "left_main_kg",  0, kMaxWeight_kg, d.w.leftMain_kg) ||
        !readNum(wt, "right_main_kg", 0, kMaxWeight_kg, d.w.rightMain_kg) ||
        !readNum(wt, "third_wheel_kg", 0, kMaxWeight_kg, d.w.nose_kg) ||
        !readNum(wt, "main_arm_mm", -kMaxArm_mm, kMaxArm_mm, d.g.mainArm_mm) ||
        !readNum(wt, "third_wheel_arm_mm", -kMaxArm_mm, kMaxArm_mm, d.g.nosArm_mm))
        return "Faltan datos del pesaje o tienen valores fuera de rango.";
    d.g.type = d.type;

    if (wt.contains("mac_mm") || wt.contains("lemac_mm")) {
        if (!readNum(wt, "mac_mm", 0.001, kMaxArm_mm, d.mac_mm) ||
            !readNum(wt, "lemac_mm", -kMaxArm_mm, kMaxArm_mm, d.lemac_mm))
            return "MAC o LEMAC tienen valores faltantes o fuera de rango.";
        d.hasMac = true;
    }

    const QJsonArray extras = root.value("extras").toArray();
    for (const QJsonValue &v : extras) {
        const QJsonObject o = v.toObject();
        wb::Station s;
        s.name = o.value("name").toString().toStdString();
        if (!readNum(o, "weight_kg", -kMaxWeight_kg, kMaxWeight_kg, s.weight_kg) ||
            !readNum(o, "arm_mm", -kMaxArm_mm, kMaxArm_mm, s.arm_mm))
            return "Un elemento adicional tiene datos faltantes o fuera de rango.";
        d.extras.push_back(s);
    }
    return QString();
}

} // namespace

void MainWindow::onSave()
{
    const wb::WeighingData w = readWeighing();
    const wb::GearConfig g = readGear();

    QJsonObject info;
    info["scale_model"]    = scaleModelEdit_->text().trimmed();
    info["date"]           = dateEdit_->date().toString(Qt::ISODate);
    info["aircraft_model"] = aircraftModelEdit_->text().trimmed();
    info["registration"]   = registrationEdit_->text().trimmed();
    info["operator"]       = operatorEdit_->text().trimmed();

    QJsonObject weighing;
    weighing["left_main_kg"]       = w.leftMain_kg;
    weighing["right_main_kg"]      = w.rightMain_kg;
    weighing["third_wheel_kg"]     = w.nose_kg;
    weighing["main_arm_mm"]        = g.mainArm_mm;
    weighing["third_wheel_arm_mm"] = g.nosArm_mm;
    const MacInput mac = readMac();
    if (mac.present) {
        weighing["mac_mm"]   = mac.mac_mm;
        weighing["lemac_mm"] = mac.lemac_mm;
    }

    QJsonArray extras;
    for (const wb::Station &s : readExtras()) {
        QJsonObject o;
        o["name"]      = QString::fromStdString(s.name);
        o["weight_kg"] = s.weight_kg;
        o["arm_mm"]    = s.arm_mm;
        extras.append(o);
    }

    QJsonObject root;
    root["version"]   = kFileVersion;
    root["gear_type"] = gearTypeToString(currentType_);
    root["units"]     = imperial_ ? "imperial" : "metric";
    root["info"]      = info;
    root["weighing"]  = weighing;
    root["extras"]    = extras;

    // Nombre sugerido: matrícula + fecha
    QString base = registrationEdit_->text().trimmed();
    base.replace(QRegularExpression("[^A-Za-z0-9_-]"), "_");
    if (base.isEmpty())
        base = "pesaje";
    const QString dir = lastDir_.isEmpty() ? QDir::homePath() : lastDir_;
    const QString suggested = QDir(dir).filePath(
        base + "_" + dateEdit_->date().toString("yyyy-MM-dd") + ".json");

    QString path = QFileDialog::getSaveFileName(
        this, "Guardar pesaje", suggested, "Archivos JSON (*.json)");
    if (path.isEmpty())
        return;   // el usuario canceló
    if (!path.endsWith(".json", Qt::CaseInsensitive))
        path += ".json";

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Guardar",
                             "No se pudo abrir el archivo para escribir:\n" + file.errorString());
        return;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        QMessageBox::warning(this, "Guardar",
                             "No se pudo guardar el archivo:\n" + file.errorString());
        return;
    }

    lastDir_ = QFileInfo(path).absolutePath();
    statusBar()->showMessage("Guardado: " + QDir::toNativeSeparators(path), 5000);
}

void MainWindow::onLoad()
{
    const QString dir = lastDir_.isEmpty() ? QDir::homePath() : lastDir_;
    const QString path = QFileDialog::getOpenFileName(
        this, "Cargar pesaje", dir, "Archivos JSON (*.json);;Todos los archivos (*)");
    if (path.isEmpty())
        return;   // el usuario canceló

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Cargar",
                             "No se pudo abrir el archivo:\n" + file.errorString());
        return;
    }
    const QByteArray bytes = file.readAll();
    file.close();

    // Se valida todo antes de tocar la pantalla: si hay un error, no cambia nada
    LoadedData d;
    const QString error = parseFile(bytes, d);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, "Cargar", error);
        return;
    }

    lastDir_ = QFileInfo(path).absolutePath();

    // --- Configuración de tren ---
    currentType_ = d.type;
    const GearInfo &gi = infoFor(currentType_);
    gearTitleLabel_->setText("Configuración: " + QString::fromUtf8(gi.name));
    thirdWheelLabel_->setText(QString::fromUtf8(gi.thirdWheel));
    for (int i = 0; i < gearList_->count(); ++i) {
        if (gearList_->item(i)->data(Qt::UserRole).toInt() == static_cast<int>(d.type)) {
            gearList_->setCurrentRow(i);
            break;
        }
    }

    // --- Información general ---
    scaleModelEdit_->setText(d.scaleModel);
    aircraftModelEdit_->setText(d.aircraftModel);
    registrationEdit_->setText(d.registration);
    operatorEdit_->setText(d.operatorName);
    if (d.date.isValid())
        dateEdit_->setDate(d.date);

    // --- Unidades, elementos adicionales y pesaje ---
    updating_ = true;

    const std::vector<QWidget *> oldRows = [this] {
        std::vector<QWidget *> v;
        for (const ExtraRow &er : extraRows_)
            v.push_back(er.widget);
        return v;
    }();
    for (QWidget *row : oldRows)
        removeExtraRow(row);

    imperial_ = d.imperial;
    {
        const QSignalBlocker blocker(unitsCombo_);
        unitsCombo_->setCurrentIndex(imperial_ ? 1 : 0);
    }

    for (size_t i = 0; i < d.extras.size(); ++i) {
        onAddExtra();
        const ExtraRow &er = extraRows_.back();
        er.name->setText(QString::fromStdString(d.extras[i].name));
        er.weight->setValue(imperial_ ? wb::kgToLb(d.extras[i].weight_kg)
                                      : d.extras[i].weight_kg);
        er.arm->setValue(imperial_ ? wb::mmToIn(d.extras[i].arm_mm)
                                   : d.extras[i].arm_mm);
    }

    updateSuffixes();
    writeValues(d.w, d.g);
    if (d.hasMac) {
        macEdit_->setText(fmtField(imperial_ ? wb::mmToIn(d.mac_mm) : d.mac_mm, imperial_ ? 2 : 1));
        lemacEdit_->setText(fmtField(imperial_ ? wb::mmToIn(d.lemac_mm) : d.lemac_mm, imperial_ ? 2 : 1));
    } else {
        macEdit_->clear();
        lemacEdit_->clear();
    }
    updating_ = false;

    clearResults();
    statusBar()->showMessage("Cargado: " + QDir::toNativeSeparators(path), 5000);
}

// ======================= Exportar informe PDF =======================

void MainWindow::onExportPdf()
{
    // Se recalcula con los datos actuales; el botón solo está visible
    // mientras el resultado en pantalla coincide con estos datos.
    const wb::GearConfig g = readGear();
    const wb::WeighingData w = readWeighing();
    const std::vector<wb::Station> extras = readExtras();
    const wb::Result empty = wb::emptyFromWeighing(g, w);
    const wb::Result total = wb::compute(empty, extras);
    const MacInput mac = readMac();

    if (empty.weight_kg <= 0 || total.weight_kg <= 0) {
        QMessageBox::warning(this, "Exportar PDF",
                             "Presione Calcular con datos válidos antes de exportar.");
        return;
    }

    // --- Elegir dónde guardar ---
    QString base = registrationEdit_->text().trimmed();
    base.replace(QRegularExpression("[^A-Za-z0-9_-]"), "_");
    if (base.isEmpty())
        base = "pesaje";
    const QString dir = lastDir_.isEmpty() ? QDir::homePath() : lastDir_;
    const QString suggested = QDir(dir).filePath(
        "informe_" + base + "_" + dateEdit_->date().toString("yyyy-MM-dd") + ".pdf");

    QString path = QFileDialog::getSaveFileName(
        this, "Exportar informe PDF", suggested, "Archivos PDF (*.pdf)");
    if (path.isEmpty())
        return;   // el usuario canceló
    if (!path.endsWith(".pdf", Qt::CaseInsensitive))
        path += ".pdf";

    // --- Armar el contenido (HTML simple) ---
    const QString dash = QString::fromUtf8("—");
    auto esc = [](const QString &s) { return s.toHtmlEscaped(); };
    auto orDash = [&](const QString &s) {
        const QString t = s.trimmed();
        return t.isEmpty() ? dash : esc(t);
    };
    auto num = [](double v, int dec) { return QString::number(v, 'f', dec); };
    auto th = [](const QString &t) {
        return "<th bgcolor=\"#e6e6e6\" align=\"left\">" + t + "</th>";
    };
    auto td = [](const QString &t, bool right = false) {
        return QString(right ? "<td align=\"right\">" : "<td>") + t + "</td>";
    };
    const QString tableOpen =
        "<table border=\"1\" cellspacing=\"0\" cellpadding=\"4\" width=\"100%\">";

    const GearInfo &gi = infoFor(currentType_);
    const QString thirdWheel = QString::fromUtf8(gi.thirdWheel);

    QString h;
    h += "<h2 align=\"center\">Informe de Peso y Balance</h2>";
    h += "<p align=\"center\">Configuración: <b>" + esc(QString::fromUtf8(gi.name))
         + "</b><br>Generado el "
         + QDateTime::currentDateTime().toString("dd/MM/yyyy HH:mm") + "</p>";

    // --- Información general del pesado ---
    auto infoRow = [&](const QString &label, const QString &value) {
        return "<tr><td width=\"38%\" bgcolor=\"#f2f2f2\"><b>" + label + "</b></td><td>"
               + value + "</td></tr>";
    };
    h += "<h3>Información general del pesado</h3>" + tableOpen;
    h += infoRow("Modelo de balanza", orDash(scaleModelEdit_->text()));
    h += infoRow("Fecha de pesado", dateEdit_->date().toString("dd/MM/yyyy"));
    h += infoRow("Modelo de aeronave", orDash(aircraftModelEdit_->text()));
    h += infoRow("Matrícula", orDash(registrationEdit_->text()));
    h += infoRow("Persona a cargo del pesado", orDash(operatorEdit_->text()));
    h += "</table>";

    // --- Pesaje ---
    auto wheelRow = [&](const QString &name, double kg, double mm) {
        return "<tr>" + td(esc(name)) + td(num(kg, 1), true)
        + td(num(wb::kgToLb(kg), 1), true) + td(num(mm, 1), true)
            + td(num(wb::mmToIn(mm), 2), true) + "</tr>";
    };
    h += "<h3>Pesaje</h3>" + tableOpen;
    h += "<tr>" + th("Rueda") + th("Peso (kg)") + th("Peso (lb)")
         + th("Brazo (mm)") + th("Brazo (in)") + "</tr>";
    h += wheelRow("Principal izquierda", w.leftMain_kg, g.mainArm_mm);
    h += wheelRow("Principal derecha", w.rightMain_kg, g.mainArm_mm);
    h += wheelRow(thirdWheel, w.nose_kg, g.nosArm_mm);
    h += "</table>";
    if (mac.present) {
        h += "<br>" + tableOpen;
        h += "<tr>" + th("Dato") + th("Valor (mm)") + th("Valor (in)") + "</tr>";
        h += "<tr>" + td("<b>MAC</b>") + td(num(mac.mac_mm, 1), true)
             + td(num(wb::mmToIn(mac.mac_mm), 2), true) + "</tr>";
        h += "<tr>" + td("<b>LEMAC</b>") + td(num(mac.lemac_mm, 1), true)
             + td(num(wb::mmToIn(mac.lemac_mm), 2), true) + "</tr>";
        h += "</table>";
    }

    // --- Elementos adicionales ---
    h += "<h3>Elementos adicionales</h3>";
    if (extras.empty()) {
        h += "<p>Sin elementos adicionales.</p>";
    } else {
        h += tableOpen;
        h += "<tr>" + th("Descripción") + th("Peso (kg)") + th("Peso (lb)")
             + th("Brazo (mm)") + th("Brazo (in)") + "</tr>";
        for (const wb::Station &s : extras) {
            const QString name = QString::fromStdString(s.name);
            h += wheelRow(name.isEmpty() ? QString("(sin descripción)") : name,
                          s.weight_kg, s.arm_mm);
        }
        h += "</table>";
    }

    // --- Resultado ---
    auto resRow = [&](const QString &label, const QString &metric, const QString &imperial) {
        return "<tr>" + td("<b>" + label + "</b>") + td(metric, true)
        + td(imperial, true) + "</tr>";
    };
    h += "<h3>Resultado</h3>" + tableOpen;
    h += "<tr>" + th("Concepto") + th("Sistema métrico") + th("Sistema imperial") + "</tr>";
    h += resRow("Peso vacío", num(empty.weight_kg, 1) + " kg",
                num(wb::kgToLb(empty.weight_kg), 1) + " lb");
    h += resRow("CG vacío", num(empty.cg_mm, 1) + " mm",
                num(wb::mmToIn(empty.cg_mm), 2) + " in");
    h += resRow("Peso final", num(total.weight_kg, 1) + " kg",
                num(wb::kgToLb(total.weight_kg), 1) + " lb");
    h += resRow("CG final", num(total.cg_mm, 1) + " mm",
                num(wb::mmToIn(total.cg_mm), 2) + " in");
    h += resRow("Momento final", num(total.moment_kgmm, 0) + " kg.mm",
                num(wb::momentToLbIn(total.moment_kgmm), 0) + " lb.in");
    if (mac.present) {
        auto pctRow = [&](const QString &label, double cg) {
            return "<tr>" + td("<b>" + label + "</b>")
            + "<td colspan=\"2\" align=\"right\">"
                + num(wb::percentMac(cg, mac.lemac_mm, mac.mac_mm), 1) + " %</td></tr>";
        };
        h += pctRow("%MAC vacío", empty.cg_mm);
        h += pctRow("%MAC final", total.cg_mm);
    }
    h += "</table>";
    h += QString("<p>Incluye %1 elemento(s) adicional(es).</p>").arg(extras.size());

    // --- Declaración y firmas ---
    h += "<br>"
         "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tr>"
         "<td width=\"50%\" align=\"center\"><br><br><br>"
         "______________________________<br>Firma de mecánico que lo realizó</td>"
         "<td width=\"50%\" align=\"center\"><br><br><br>"
         "______________________________<br>Firma de ingeniero</td>"
         "</tr></table>";

    h += "<br>" + tableOpen + "<tr><td><i>"
                              "Firmando este documento me aseguro que los cálculos fueron verificados "
                              "debidamente y que la aplicación no es responsable ante cualquier falla de "
                              "cálculo, la seguridad del vuelo debe ser responsabilidad de el personal de "
                              "mantenimiento o ingeniería."
                              "</i></td></tr></table>";

    // --- Escribir el PDF ---
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Exportar PDF",
                             "No se pudo abrir el archivo para escribir:\n" + file.errorString());
        return;
    }
    {
        QPdfWriter writer(&file);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
        writer.setTitle("Informe de Peso y Balance");
        writer.setCreator("Peso y Balance");

        // Espacio reservado abajo para el pie de página (8 mm)
        const qreal footerReserve = 8.0 / 25.4 * writer.resolution();
        const qreal pageW = writer.width();
        const qreal pageH = writer.height() - footerReserve;

        QTextDocument doc;
        doc.setDefaultFont(QFont("Arial", 10));
        doc.documentLayout()->setPaintDevice(&writer);
        doc.setHtml(h);
        doc.setPageSize(QSizeF(pageW, pageH));

        QPainter painter(&writer);
        const int pages = std::max(1, doc.pageCount());
        for (int p = 0; p < pages; ++p) {
            if (p > 0)
                writer.newPage();

            // Contenido de la página p
            painter.save();
            painter.translate(0, -p * pageH);
            doc.drawContents(&painter, QRectF(0, p * pageH, pageW, pageH));
            painter.restore();

            // Pie de página: chico y discreto
            painter.save();
            QFont footerFont("Arial", 6);
            painter.setFont(footerFont);
            painter.setPen(QColor(140, 140, 140));
            painter.drawText(QRectF(0, writer.height() - footerReserve, pageW, footerReserve),
                             Qt::AlignHCenter | Qt::AlignBottom,
                             "Desarrollado por Lobotomy Dynamics, Uruguay  |  Licencia GNU 3.0");
            painter.restore();
        }
        painter.end();
    }   // el writer termina de escribir acá
    if (!file.commit()) {
        QMessageBox::warning(this, "Exportar PDF",
                             "No se pudo guardar el archivo:\n" + file.errorString());
        return;
    }

    lastDir_ = QFileInfo(path).absolutePath();
    statusBar()->showMessage("Informe exportado: " + QDir::toNativeSeparators(path), 5000);
}