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
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <cmath>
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
    auto* vip = view.findChild<QDoubleSpinBox*>("pricingField1");
    auto* couple = view.findChild<QDoubleSpinBox*>("pricingField2");
    auto* student = view.findChild<QDoubleSpinBox*>("pricingField3");
    auto* member = view.findChild<QDoubleSpinBox*>("pricingField4");
    auto* reset = view.findChild<QPushButton*>("pricingReset");
    const auto cards = view.findChildren<QLabel*>("priceValue");
    check(apply && message && standard && vip && couple && student && member && reset && cards.size() == 3,
          "Pricing controls exist");
    if (!apply || !message || !standard || !vip || !couple || !student || !member || !reset || cards.size() != 3) {
        QDir::setCurrent(original);
        return 2;
    }

    view.refresh();
    check(!apply->isEnabled() && !standard->isEnabled(), "Logged out user cannot view or edit");
    check(auth.login("staff", "pass123"), "Fixture login succeeds");
    view.refresh();
    check(apply->isEnabled() && standard->value() == 70000 && student->value() == 10,
          "PRICING_VIEW and PRICING_UPDATE load actual values");
    check(standard->decimals() == 0 && vip->decimals() == 0 && couple->decimals() == 0 &&
          standard->singleStep() == 1000 && standard->text() == QString::fromUtf8("70.000 đ") &&
          vip->text() == QString::fromUtf8("100.000 đ") &&
          couple->text() == QString::fromUtf8("160.000 đ") &&
          cards[0]->text() == standard->text(), "Integer VND fields and cards use Vietnamese grouping");
    check(student->text() == "10 %" && member->text() == "5 %",
          "Whole discount rates omit trailing decimal zeroes");
    student->setValue(7.123456);
    check(student->text() == QString::fromUtf8("7,123456 %") && student->value() == 7.123456,
          "Discount field retains six supported decimal places");
    reset->click();
    auto* priceInput = standard->findChild<QLineEdit*>();
    if (!priceInput) { QDir::setCurrent(original); return 2; }
    priceInput->setFocus();
    priceInput->selectAll();
    QTest::keyClicks(priceInput, "80001");
    QTest::keyClick(priceInput, Qt::Key_Return);
    check(standard->value() == 80001 && standard->text() == QString::fromUtf8("80.001 đ"),
          "Direct entry accepts integer VND down to the unit");
    priceInput->selectAll();
    QTest::keyClicks(priceInput, "80001,5");
    QTest::keyClick(priceInput, Qt::Key_Return);
    check(std::trunc(standard->value()) == standard->value() && !standard->text().contains(','),
          "Price input does not accept decimal VND");
    reset->click();
    standard->setValue(70001);
    standard->stepUp();
    check(standard->value() == 71001 && standard->text() == QString::fromUtf8("71.001 đ"),
          "Price buttons step by 1000 while direct input keeps unit precision");
    reset->click();
    check(standard->value() == 70000 && standard->text() == QString::fromUtf8("70.000 đ"),
          "Reset restores saved integer price");

    standard->setValue(72501);
    student->setValue(12.5);
    check(student->text() == QString::fromUtf8("12,5 %"), "Fractional discount uses comma without extra zeroes");
    QTest::mouseClick(apply, Qt::LeftButton);
    check(message->text().contains("Ghế thường") && message->text().contains("Học sinh") &&
          message->text().contains("TXT"), "Multiple successful writes are reported by field");
    check(service.getPricing()->getStandardPrice() == 72501 &&
          service.getPricing()->getStudentDiscount() == 12.5,
          "Service owns updated values");
    PricingRepository reopened("pricing.txt");
    check(reopened.load() && reopened.getPricing()->getStandardPrice() == 72501 &&
          reopened.getPricing()->getStudentDiscount() == 12.5,
          "Updated values persist immediately and reload");

    standard->setValue(0);
    QTest::mouseClick(apply, Qt::LeftButton);
    check(message->text().contains("không hợp lệ") &&
          service.getPricing()->getStandardPrice() == 72501,
          "Invalid text is rejected before any write");
    view.refresh();

    auth.logout();
    {
        ofstream permissionsFile("role_permissions.txt");
        permissionsFile << "STAFF|PRICING_VIEW\n";
    }
    check(permissions.load() && auth.login("staff", "pass123"), "Read-only permission fixture loads");
    view.refresh();
    check(!apply->isVisible() && !standard->isEnabled() && standard->value() == 72501,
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
    {
        ofstream precise("pricing.txt");
        precise << "STANDARD|72500.1234567\nVIP|100000\nCOUPLE|160000\n"
                   "STUDENT_DISCOUNT|12.5\nMEMBER_DISCOUNT|5\n";
    }
    check(service.load(), "High precision legacy fixture loads");
    view.refresh();
    check(!apply->isEnabled() && message->text().contains(QString::fromUtf8("độ chính xác")),
          "More than six legacy decimals lock edits rather than rounding old data");
    {
        ofstream legacy("pricing.txt");
        legacy << "STANDARD|72500.250000\nVIP|100000.000000\nCOUPLE|160000.000000\n"
                  "STUDENT_DISCOUNT|12.500000\nMEMBER_DISCOUNT|5.000000\n";
    }
    check(service.load(), "Legacy fractional price fixture loads");
    view.refresh();
    check(standard->value() == 0 && standard->text() == QString::fromUtf8("Nhập giá nguyên mới") &&
          cards[0]->text() == QString::fromUtf8("72.500,25 đ") &&
          message->text().contains(QString::fromUtf8("có phần lẻ")) && apply->isEnabled(),
          "Legacy fractional price is shown exactly and requires explicit new integer");
    member->setValue(7.5);
    QTest::mouseClick(apply, Qt::LeftButton);
    check(service.getPricing()->getStandardPrice() == 72500.25 &&
          service.getPricing()->getMemberDiscount() == 7.5 &&
          standard->text() == QString::fromUtf8("Nhập giá nguyên mới"),
          "Saving another field preserves legacy fractional price");
    PricingRepository legacyReload("pricing.txt");
    check(legacyReload.load() && legacyReload.getPricing()->getStandardPrice() == 72500.25,
          "Other field save leaves fractional TXT price intact");
    standard->setValue(80001);
    QTimer::singleShot(0, [] {
        if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
            dialog->button(QMessageBox::No)->click();
        }
    });
    QTest::mouseClick(apply, Qt::LeftButton);
    check(service.getPricing()->getStandardPrice() == 72500.25 &&
          message->text().contains(QString::fromUtf8("Chưa ghi thay đổi")),
          "Declining legacy price replacement keeps old value");
    QTimer::singleShot(0, [] {
        if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
            dialog->button(QMessageBox::Yes)->click();
        }
    });
    QTest::mouseClick(apply, Qt::LeftButton);
    check(service.getPricing()->getStandardPrice() == 80001 &&
          standard->text() == QString::fromUtf8("80.001 đ"),
          "Confirmed legacy replacement saves exact integer VND");
    reset->click();
    check(standard->value() == 80001 && member->value() == 7.5,
          "Reset restores last saved integer price and discount");
    QFile::remove("pricing.txt");
    QDir().mkdir("pricing.txt");
    standard->setValue(80000);
    QTest::mouseClick(apply, Qt::LeftButton);
    check(message->text().contains("Không ghi được Ghế thường") &&
          service.getPricing()->getStandardPrice() == 80001 && standard->value() == 80001,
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
