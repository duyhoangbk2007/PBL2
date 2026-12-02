#include "../../src/gui/ApplicationContext.h"
#include "../../src/gui/InvoiceHistoryView.h"
#include "../../src/gui/SalesHistoryAdapter.h"
#include <QApplication>
#include <QDateEdit>
#include <QDialog>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>

using namespace std;
int passed = 0, failed = 0;
void check(bool ok, const char* name)
{
    cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    (ok ? passed : failed)++;
}
bool write(const QString& path, const QByteArray& content)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}
QPushButton* button(QWidget& view, const QString& caption)
{
    for (auto* item : view.findChildren<QPushButton*>()) {
        if (item->text() == caption) { return item; }
    }
    return nullptr;
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QTemporaryDir data;
    if (!data.isValid()) { return 2; }
    bool ready = true;
    for (const QString name : {"movies", "rooms", "seats", "pricing", "members"}) {
        ready &= QFile::copy(QString(PBL2_GUI_FIXTURES) + "/" + name + ".txt",
                             data.filePath(name + ".txt"));
    }
    const QByteArray today = QDate::currentDate().toString(Qt::ISODate).toUtf8();
    const QByteArray yesterday = QDate::currentDate().addDays(-1).toString(Qt::ISODate).toUtf8();
    const QByteArray future = QDate::currentDate().addDays(5).toString(Qt::ISODate).toUtf8();
    ready &= write(data.filePath("users.txt"),
                   "USR0001|owner|pass123|Owner|ADMIN|1\nUSR0002|all|pass123|All User|STAFF|1\n");
    ready &= write(data.filePath("role_permissions.txt"),
                   "ADMIN|INVOICE_VIEW_OWN\nSTAFF|INVOICE_VIEW_ALL\n");
    ready &= write(data.filePath("showtimes.txt"),
                   "SHW0001|MOV0002|ROM0002|" + future + "T10:00:00|" + future + "T12:00:00|SCHEDULED\n");
    ready &= write(data.filePath("invoices.txt"),
                   "INV0001|SHW0001|USR0001||" + today + "T09:00:00|150000\n"
                   "INV0002|SHW0001|USR0002||" + today + "T08:00:00|75000\n"
                   "INV0003|SHW0001|USR0002||" + yesterday + "T08:00:00|75000\n");
    ready &= write(data.filePath("tickets.txt"),
                   "TKT0001|INV0001|SHW0001|A01|REGULAR|75000|0|75000|0|SOLD||||0\n"
                   "TKT0002|INV0001|SHW0001|A02|REGULAR|75000|0|75000|0|CANCELLED|" + today + "T10:00:00|USR0001|Doi lich|75000\n"
                   "TKT0003|INV0002|SHW0001|C04|REGULAR|75000|0|75000|0|CANCELLED|" + today + "T10:00:00|USR0001|Doi lich|75000\n"
                   "TKT0004|INV0003|SHW0001|A02|REGULAR|75000|0|75000|0|SOLD||||0\n");
    if (!ready) { return 2; }
    ApplicationContext context(data.path());
    check(context.load().isEmpty(), "Fixture loads without changing real data");
    check(context.auth.login("all", "pass123"), "Custom ALL permission logs in");
    InvoiceHistoryView all(context.invoices, context.auth);
    all.resize(1200, 650);
    static_cast<QWidget&>(all).show();
    auto* table = all.findChild<QTableWidget*>();
    check(table && table->rowCount() == 3, "ALL lists invoices from all staff and dates");
    check(table && table->item(0, 0)->text() == "INV0001" &&
          table->item(0, 11)->text() == "PARTIALLY_CANCELLED" &&
          table->item(0, 9)->text().contains("75") && table->item(0, 10)->text().contains("75"),
          "Partial cancellation uses Service status and amounts");
    check(table && table->item(1, 11)->text() == "CANCELLED" &&
          table->item(1, 10)->text().startsWith("0"), "Fully cancelled invoice remains in history");
    auto* code = all.findChild<QLineEdit*>("invoiceCode");
    code->setText("INV9999");
    button(all, "Tra cứu")->click();
    check(table->rowCount() == 0, "Unknown invoice shows no row");
    button(all, "Xóa bộ lọc")->click();
    all.findChild<QDateEdit*>("fromDate")->setDate(QDate::currentDate());
    all.findChild<QDateEdit*>("toDate")->setDate(QDate::currentDate());
    button(all, "Tra cứu")->click();
    check(table->rowCount() == 2, "Date filter uses exclusive next-day boundary");
    button(all, "Xóa bộ lọc")->click();
    all.findChildren<QLineEdit*>().at(1)->setText("USR0002");
    button(all, "Tra cứu")->click();
    check(table->rowCount() == 2, "Staff ID filter is delegated to Service");
    button(all, "Xóa bộ lọc")->click();

    table->selectRow(0);
    bool sawTickets = false;
    QTimer::singleShot(0, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (!dialog) { return; }
        auto* details = dialog->findChild<QTableWidget*>("invoiceTicketDetails");
        sawTickets = details && details->rowCount() == 2 &&
            details->item(0, 0)->text() == "TKT0001" &&
            details->item(1, 4)->text() == "CANCELLED";
        dialog->reject();
    });
    button(all, "Xem chi tiết")->click();
    check(sawTickets, "Detail shows SOLD and CANCELLED tickets through InvoiceService");

    context.auth.logout();
    check(context.auth.login("owner", "pass123"), "Custom OWN permission logs in");
    InvoiceHistoryView own(context.invoices, context.auth);
    static_cast<QWidget&>(own).show();
    auto* ownTable = own.findChild<QTableWidget*>();
    check(ownTable->rowCount() == 1 && ownTable->item(0, 0)->text() == "INV0001",
          "OWN lists only today's own invoice even for ADMIN role");
    ownTable->selectRow(0);
    bool ownTickets = false;
    QTimer::singleShot(0, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (!dialog) { return; }
        auto* details = dialog->findChild<QTableWidget*>("invoiceTicketDetails");
        ownTickets = details && details->rowCount() == 2;
        dialog->reject();
    });
    button(own, "Xem chi tiết")->click();
    check(ownTickets, "OWN can read only own invoice ticket details");
    own.findChild<QLineEdit*>("invoiceCode")->setText("INV0002");
    button(own, "Tra cứu")->click();
    check(ownTable->rowCount() == 0, "OWN cannot read another employee's invoice");
    context.auth.logout();
    auto denied = SalesHistory::history(context.invoices, context.auth, {}, false);
    check(denied.status.state == SalesHistory::State::Error && denied.invoices.isEmpty(),
          "Logged out access is denied");

    write(data.filePath("tickets.txt"), "invalid ticket data\n");
    ApplicationContext broken(data.path());
    broken.load();
    check(!broken.transactionError.isEmpty() && broken.auth.login("all", "pass123"),
          "Invalid ticket fixture is detected during load");
    const auto invalid = SalesHistory::history(broken.invoices, broken.auth, {}, false);
    check(invalid.status.state == SalesHistory::State::Error && invalid.invoices.isEmpty(),
          "Ticket load error is not presented as zero-valued history");

    cout << "Passed: " << passed << "\nFailed: " << failed
         << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
