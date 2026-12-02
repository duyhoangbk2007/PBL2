#include "../../src/gui/PricingManagementView.h"
#include "../../src/gui/ApplicationContext.h"
#include "../../src/business/AuthService.h"
#include "../../src/business/PricingService.h"
#include "../../src/data_access/PricingRepository.h"
#include "../../src/data_access/RolePermissionRepository.h"
#include "../../src/data_access/UserRepository.h"

#include <QApplication>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <fstream>
#include <iostream>

using namespace std;

int passed = 0;
int failed = 0;

void check(bool condition, const char* name)
{
    cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
    (condition ? passed : failed)++;
}

void writePricing(const char* path)
{
    ofstream file(path);
    file << "STANDARD|70000.000000\nVIP|100000.000000\nCOUPLE|160000.000000\n"
            "STUDENT_DISCOUNT|10.000000\nMEMBER_DISCOUNT|5.000000\n";
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QTemporaryDir fixture;
    const QString original = QDir::currentPath();
    if (!fixture.isValid() || !QDir::setCurrent(fixture.path())) {
        return 2;
    }
    {
        ofstream users("users.txt");
        users << "USR0001|staff|pass123|Staff Test|STAFF|1\n";
        ofstream permissions("role_permissions.txt");
        permissions << "STAFF|PRICING_VIEW\nSTAFF|PRICING_UPDATE\n";
    }
    writePricing("pricing.txt");

    UserRepository users("users.txt");
    RolePermissionRepository permissions("role_permissions.txt");
    PricingRepository repository("pricing.txt");
    if (!users.load() || !permissions.load() || !repository.load()) {
        QDir::setCurrent(original);
        return 2;
    }
    AuthService auth(users, permissions);
    PricingService service(repository, auth);
    ApplicationContext guard(fixture.path());
    PricingManagementView view(service, auth, &guard);
    view.resize(960, 560);
    view.show();
    auto* apply = view.findChild<QPushButton*>("pricingApply");
    auto* message = view.findChild<QLabel*>("catalogStatus");
    auto* standard = view.findChild<QDoubleSpinBox*>("pricingField0");
    auto* student = view.findChild<QDoubleSpinBox*>("pricingField3");
    check(apply && message && standard && student, "Pricing controls exist");
    if (!apply || !message || !standard || !student) {
        QDir::setCurrent(original);
        return 2;
    }

    view.refresh();
    check(!apply->isEnabled() && !standard->isEnabled(), "Logged out user cannot view or edit");
    check(auth.login("staff", "pass123"), "Fixture login succeeds");
    view.refresh();
    check(apply->isEnabled() && standard->value() == 70000 && student->value() == 10,
          "PRICING_VIEW and PRICING_UPDATE load actual values");

    standard->setValue(72500.25);
    student->setValue(12.5);
    QTest::mouseClick(apply, Qt::LeftButton);
    check(message->text().contains("Ghế thường") && message->text().contains("Học sinh") &&
          message->text().contains("TXT"), "Multiple successful writes are reported by field");
    check(service.getPricing()->getStandardPrice() == 72500.25 &&
          service.getPricing()->getStudentDiscount() == 12.5,
          "Service owns updated values");
    PricingRepository reopened("pricing.txt");
    check(reopened.load() && reopened.getPricing()->getStandardPrice() == 72500.25 &&
          reopened.getPricing()->getStudentDiscount() == 12.5,
          "Updated values persist immediately and reload");

    standard->setValue(0);
    QTest::mouseClick(apply, Qt::LeftButton);
    check(message->text().contains("không hợp lệ") &&
          service.getPricing()->getStandardPrice() == 72500.25,
          "Invalid text is rejected before any write");
    view.refresh();

    auth.logout();
    {
        ofstream permissionsFile("role_permissions.txt");
        permissionsFile << "STAFF|PRICING_VIEW\n";
    }
    check(permissions.load() && auth.login("staff", "pass123"), "Read-only permission fixture loads");
    view.refresh();
    check(!apply->isVisible() && !standard->isEnabled() && standard->value() == 72500.25,
          "PRICING_VIEW without UPDATE is read only");
    auth.logout();
    {
        ofstream permissionsFile("role_permissions.txt");
        permissionsFile << "STAFF|PRICING_UPDATE\n";
    }
    check(permissions.load() && auth.login("staff", "pass123"), "Update-only permission fixture loads");
    view.refresh();
    check(!apply->isEnabled() && message->text().contains("quyền"),
          "PRICING_UPDATE alone cannot bypass PRICING_VIEW");

    auth.logout();
    {
        ofstream permissionsFile("role_permissions.txt");
        permissionsFile << "STAFF|PRICING_VIEW\nSTAFF|PRICING_UPDATE\n";
    }
    check(permissions.load() && auth.login("staff", "pass123"), "Full permission fixture restores");
    view.refresh();
    QFile::remove("pricing.txt");
    QDir().mkdir("pricing.txt");
    standard->setValue(80000);
    QTest::mouseClick(apply, Qt::LeftButton);
    check(message->text().contains("Không ghi được Ghế thường") &&
          service.getPricing()->getStandardPrice() == 72500.25 && standard->value() == 72500.25,
          "Write failure is reported and form reloads actual RAM value");
    check(guard.isSavingBlocked() && !guard.saveAll().isEmpty(),
          "Pricing write failure blocks application save path");
    view.refresh();
    check(!apply->isEnabled() && !standard->isEnabled(),
          "Pricing write failure remains locked after refresh");
    QDir().rmdir("pricing.txt");
    writePricing("pricing.txt");
    check(service.load() && service.getPricing()->getStandardPrice() == 70000,
          "Fixture can reload pricing from TXT");
    view.refresh();
    check(standard->value() == 70000 && !apply->isEnabled(),
          "Refresh shows reloaded data without clearing the storage lock");

    QDir::setCurrent(original);
    cout << "Passed: " << passed << "\nFailed: " << failed
         << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
