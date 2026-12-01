#include "../../src/gui/CatalogView.h"

#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QFontDatabase>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QTableWidget>
#include <QTest>
#include <QTimer>

#include <iostream>
#include <stdexcept>

using namespace std;

int passed = 0;
int failed = 0;

void check(bool condition, const string& name)
{
    cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
    (condition ? passed : failed)++;
}

class ProbeCatalog : public CatalogView
{
public:
    ProbeCatalog() : CatalogView({"Mã", "Tên", "Liên kết"}) {}
    using CatalogView::action;
    using CatalogView::append;
    using CatalogView::pending;
    using CatalogView::selectedId;
    QTableWidget* grid() const { return table; }
    QLineEdit* searchBox() const { return search; }
    QLabel* message() const { return status; }
};

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
#ifdef Q_OS_WIN
    QFontDatabase::addApplicationFont("C:/Windows/Fonts/segoeui.ttf");
#endif
    QFile theme(":/gui/theme.qss");
    check(theme.open(QIODevice::ReadOnly), "Shared Qt theme resource loads");
    if (theme.isOpen()) {
        app.setStyleSheet(QString::fromUtf8(theme.readAll()));
    }
    ProbeCatalog catalog;
    catalog.resize(900, 450);
    catalog.show();
    QSignalSpy related(&catalog, &CatalogView::openRelated);

    catalog.append({"MOV0001", "Phim A"}, "Xem suất chiếu", "MOV0001");
    catalog.append({"MOV0002", "Phim B"}, {}, {});
    check(catalog.grid()->rowCount() == 2 && catalog.grid()->item(0, 0)->text() == "MOV0001",
          "Rows preserve IDs and values");
    auto* link = qobject_cast<QPushButton*>(catalog.grid()->cellWidget(0, 2));
    check(link != nullptr && catalog.grid()->cellWidget(1, 2) == nullptr,
          "Related link uses reserved column only");
    if (link) {
        QTest::mouseClick(link, Qt::LeftButton);
        check(related.size() == 1 && related.first().at(0).toString() == "MOV0001",
              "Related navigation emits selected ID");
    }

    catalog.searchBox()->setText("phim b");
    check(catalog.grid()->isRowHidden(0) && !catalog.grid()->isRowHidden(1),
          "Search filters case-insensitively");
    catalog.grid()->setCurrentCell(1, 0);
    check(catalog.selectedId() == "MOV0002", "Selected ID follows visible row");
    catalog.searchBox()->setText("missing");
    check(catalog.selectedId().isEmpty(), "Hidden selection cannot be used");

    bool called = false;
    catalog.action("Thêm", true, [&called] { called = true; });
    catalog.action("Không có quyền", false, [] {});
    catalog.pending("Chờ tích hợp", true, "Chưa sẵn sàng");
    auto actions = catalog.findChildren<QPushButton*>("catalogAction");
    check(actions.size() == 2 && !actions.at(1)->isEnabled(),
          "Permission hides action and pending action stays disabled");
    QTest::mouseClick(actions.at(0), Qt::LeftButton);
    check(called, "Allowed action executes");

    CatalogUi::run(catalog.message(), [] { throw runtime_error("internal-secret-path"); });
    check(!catalog.message()->text().contains("internal-secret-path"),
          "Technical exception is not shown to user");
    CatalogUi::result(catalog.message(), true);
    check(catalog.message()->text().contains("bộ nhớ"), "Successful RAM change is described accurately");

    QDialog createDialog;
    QFormLayout createForm(&createDialog);
    QTimer::singleShot(0, &createDialog, &QDialog::accept);
    check(CatalogUi::confirmForm(createDialog, createForm, true),
          "Create form can be confirmed");
    QDialog cancelDialog;
    QFormLayout cancelForm(&cancelDialog);
    QTimer::singleShot(0, &cancelDialog, &QDialog::reject);
    check(!CatalogUi::confirmForm(cancelDialog, cancelForm, false),
          "Cancelled form does not proceed");

    catalog.searchBox()->clear();
    const QString screenshot = qEnvironmentVariable("PBL2_CATALOG_SCREENSHOT");
    if (!screenshot.isEmpty()) {
        app.processEvents();
        catalog.grab().save(screenshot);
    }

    cout << "Passed: " << passed << "\nFailed: " << failed
         << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
