#pragma once
#include <QMainWindow>
#include <vector>
#include "wb_core.hpp"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QPushButton;
class QStackedWidget;
class QDateEdit;
class QLineEdit;
class QScrollArea;
class QVBoxLayout;
class QFormLayout;
class GearView;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onExportPdf();
    void onSave();
    void onLoad();
    void onAddExtra();
    void onGearSelectionChanged();
    void onNext();
    void onBack();
    void onCalculate();
    void onUnitsChanged(int index);

private:
    static constexpr int kMaxWheels = 5;
    struct MacInput {
        bool present = false;   // ambos completos y MAC > 0
        bool invalid = false;   // ambos completos pero MAC <= 0
        double mac_mm = 0;
        double lemac_mm = 0;
    };
    MacInput readMac() const;
    void removeExtraRow(QWidget *row);
    std::vector<wb::Station> readExtras() const;   // devuelve kg y mm
    QWidget *buildSelectionPage();
    QWidget *buildDataPage();

    wb::GearType selectedType() const;
    QDoubleSpinBox *makeSpin(double min, double max, int decimals);
    std::vector<wb::WheelPoint> readWheels() const;   // devuelve kg y mm
    void writeWheels(const std::vector<wb::WheelPoint> &points);
    void applyGearLayout();   // filas visibles, nombres y brazos compartidos
    void syncArms();
    void loadDefaults(wb::GearType type);
    void updateSuffixes();
    void clearResults();

    wb::GearType currentType_ = wb::GearType::Tricycle;
    bool imperial_ = false;
    bool updating_ = false;
    QString lastDir_;   // última carpeta usada en los diálogos de archivos

    QStackedWidget *stack_ = nullptr;

    // Página 1: selección
    QListWidget *gearList_ = nullptr;
    QLabel *gearDescLabel_ = nullptr;
    QPushButton *nextButton_ = nullptr;
    GearView *gearView_ = nullptr;

    // Página 2: datos y cálculo
    QLineEdit *scaleModelEdit_ = nullptr;
    QDateEdit *dateEdit_ = nullptr;
    QLineEdit *aircraftModelEdit_ = nullptr;
    QLineEdit *registrationEdit_ = nullptr;
    QLineEdit *operatorEdit_ = nullptr;
    QLabel *gearTitleLabel_ = nullptr;
    QLabel *wheelLabels_[kMaxWheels] = {};
    QComboBox *unitsCombo_ = nullptr;
    QDoubleSpinBox *weights_[kMaxWheels] = {};
    QDoubleSpinBox *arms_[kMaxWheels] = {};
    int wheelCount_ = 3;                           // filas en uso
    int armSource_[kMaxWheels] = {0, 1, 2, 3, 4};  // fila de la que copia el brazo
    QLabel *totalWeightLabel_ = nullptr;
    QLabel *cgLabel_ = nullptr;
    QLabel *momentLabel_ = nullptr;
    QLineEdit *macEdit_ = nullptr;
    QLineEdit *lemacEdit_ = nullptr;
    QLabel *macUnitLabel_ = nullptr;
    QLabel *lemacUnitLabel_ = nullptr;
    QFormLayout *resultForm_ = nullptr;
    QLabel *macEmptyLabel_ = nullptr;
    QLabel *macFinalLabel_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QPushButton *exportButton_ = nullptr;
    QLabel *emptyWeightLabel_ = nullptr;
    QLabel *emptyCgLabel_ = nullptr;

    // Elementos adicionales
    struct ExtraRow {
        QWidget *widget = nullptr;
        QLineEdit *name = nullptr;
        QDoubleSpinBox *weight = nullptr;
        QDoubleSpinBox *arm = nullptr;
    };
    std::vector<ExtraRow> extraRows_;
    QScrollArea *extrasScroll_ = nullptr;
    QVBoxLayout *extrasLayout_ = nullptr;
};