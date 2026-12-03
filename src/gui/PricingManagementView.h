#pragma once
#include <QWidget>
#include <array>

class AuthService;
class PricingService;
class ApplicationContext;
class QDoubleSpinBox;
class QLabel;
class QPushButton;

QString formatVnd(double value);

class PricingManagementView : public QWidget
{
    Q_OBJECT
public:
    PricingManagementView(PricingService& pricing, AuthService& auth,
                          ApplicationContext* context = nullptr);
    void refresh();
private:
    void save();
    PricingService& pricing;
    AuthService& auth;
    ApplicationContext* context;
    bool storageSuspect = false;
    std::array<QDoubleSpinBox*, 5> fields{};
    std::array<double, 5> displayed{};
    std::array<bool, 3> fractionalPrice{};
    std::array<QLabel*, 3> cards{};
    QPushButton* reset;
    QPushButton* apply;
    QLabel* message;
};
