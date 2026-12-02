#include "../../src/gui/ApplicationContext.h"
#include "../../src/gui/ReportView.h"
#include "../../src/gui/SalesHistoryAdapter.h"
#include <QApplication>
#include <QDateEdit>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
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
SalesHistory::Period day(const QDate& date)
{
    return {date.startOfDay(), date.addDays(1).startOfDay()};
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
    const QDate today = QDate::currentDate();
    const QByteArray d0 = today.toString(Qt::ISODate).toUtf8();
    const QByteArray d1 = today.addDays(-1).toString(Qt::ISODate).toUtf8();
    const QByteArray d2 = today.addDays(-2).toString(Qt::ISODate).toUtf8();
    const QByteArray future = today.addDays(5).toString(Qt::ISODate).toUtf8();
    ready &= write(data.filePath("users.txt"),
                   "USR0001|staff|pass123|Report Staff|STAFF|1\nUSR0002|admin|pass123|No Report|ADMIN|1\n");
    ready &= write(data.filePath("role_permissions.txt"), "STAFF|REPORT_VIEW\nADMIN|INVOICE_VIEW_ALL\n");
    ready &= write(data.filePath("showtimes.txt"),
                   "SHW0001|MOV0001|ROM0001|" + future + "T10:00:00|" + future + "T11:45:00|SCHEDULED\n"
                   "SHW0002|MOV0002|ROM0002|" + future + "T14:00:00|" + future + "T15:58:00|SCHEDULED\n");
    ready &= write(data.filePath("invoices.txt"),
                   "INV0001|SHW0001|USR0001||" + d1 + "T09:00:00|75000\n"
                   "INV0002|SHW0002|USR0001||" + d1 + "T10:00:00|75000\n"
                   "INV0003|SHW0002|USR0001||" + d2 + "T10:00:00|60000\n");
    ready &= write(data.filePath("tickets.txt"),
                   "TKT0001|INV0001|SHW0001|A01|REGULAR|75000|0|75000|0|SOLD||||0\n"
                   "TKT0002|INV0002|SHW0002|A01|REGULAR|75000|0|75000|0|SOLD||||0\n"
                   "TKT0003|INV0003|SHW0002|A02|REGULAR|60000|0|60000|0|CANCELLED|" + d0 + "T08:00:00|USR0001|Doi lich|60000\n");
    if (!ready) { return 2; }
    ApplicationContext context(data.path());
    check(context.load().isEmpty() && context.transactionError.isEmpty(), "Report fixture loads");
    check(context.auth.login("staff", "pass123"), "STAFF with REPORT_VIEW logs in");
    auto yesterday = SalesHistory::report(context.reports, context.auth, day(today.addDays(-1)), false);
    check(yesterday.status.state == SalesHistory::State::Available && yesterday.sold == 150000 &&
          yesterday.refunded == 0 && yesterday.net == 150000 && yesterday.issued == 2 &&
          yesterday.cancelled == 0, "Sales and ticket counts use Service interval APIs");
    check(yesterday.movies.size() == 2 && yesterday.movies[0].amount == 75000 &&
          yesterday.movies[1].amount == 75000 && yesterday.movies[0].tickets == 1 &&
          yesterday.movies[0].label == QString::fromUtf8("Mùa hè bên biển"),
          "Movie ranking handles revenue tie and Service per-movie count");
    auto monthly = SalesHistory::report(context.reports, context.auth,
        {today.addDays(-90).startOfDay(), today.addDays(1).startOfDay()}, false);
    check(monthly.status.state == SalesHistory::State::Available && monthly.daily.size() >= 3 &&
          monthly.sold == 210000 && monthly.refunded == 60000 && monthly.net == 150000,
          "Long intervals group the chart by month using Service values");
    auto negative = SalesHistory::report(context.reports, context.auth, day(today), false);
    check(negative.status.state == SalesHistory::State::Available && negative.sold == 0 &&
          negative.refunded == 60000 && negative.net == -60000 && negative.cancelled == 1,
          "Refund in later period yields negative actual revenue");
    auto empty = SalesHistory::report(context.reports, context.auth, day(today.addDays(2)), false);
    check(empty.status.state == SalesHistory::State::Available && empty.sold == 0 &&
          empty.refunded == 0 && empty.movies.isEmpty(), "Empty period remains valid zero result");
    auto invalid = SalesHistory::report(context.reports, context.auth,
                                        {today.addDays(1).startOfDay(), today.startOfDay()}, false);
    check(invalid.status.state == SalesHistory::State::Error, "Invalid interval is rejected");

    ReportView view(context.reports, context.auth);
    view.resize(1150, 760);
    static_cast<QWidget&>(view).show();
    auto* from = view.findChild<QDateEdit*>("fromDate");
    auto* to = view.findChild<QDateEdit*>("toDate");
    from->setDate(today);
    to->setDate(today);
    for (auto* button : view.findChildren<QPushButton*>()) {
        if (button->text() == "Áp dụng") { button->click(); break; }
    }
    app.processEvents();
    const auto metrics = view.findChildren<QLabel*>("priceValue");
    const auto tables = view.findChildren<QTableWidget*>();
    check(metrics.size() == 5 && metrics[2]->text().contains("60") &&
          metrics[2]->text().startsWith("-") && metrics[4]->text() == "1",
          "ReportView displays negative revenue and cancelled count");
    check(tables.size() == 2 && tables[0]->rowCount() == 1 && tables[1]->rowCount() == 0,
          "ReportView plots service totals without fake movie rows");
    from->setDate(today.addDays(-1));
    to->setDate(today.addDays(-1));
    for (auto* button : view.findChildren<QPushButton*>()) {
        if (button->text() == "Áp dụng") { button->click(); break; }
    }
    app.processEvents();
    check(tables[1]->rowCount() == 2 && tables[1]->item(0, 3)->text() == "1",
          "Movie table shows Service SOLD count for the same interval as revenue");
    to->setDate(today);
    from->setDate(today.addDays(1));
    for (auto* button : view.findChildren<QPushButton*>()) {
        if (button->text() == "Áp dụng") { button->click(); break; }
    }
    app.processEvents();
    check(metrics[2]->text() == "—" && tables[0]->rowCount() == 0,
          "Invalid filter clears stale metrics and chart");

    context.auth.logout();
    check(context.auth.login("admin", "pass123"), "ADMIN without REPORT_VIEW logs in");
    auto denied = SalesHistory::report(context.reports, context.auth, day(today), false);
    check(denied.status.state == SalesHistory::State::Error,
          "Permission-only rejects role without REPORT_VIEW");
    context.auth.logout();
    check(SalesHistory::report(context.reports, context.auth, day(today), false).status.state ==
          SalesHistory::State::Error, "Logged out user is rejected");

    write(data.filePath("tickets.txt"), "invalid ticket data\n");
    ApplicationContext broken(data.path());
    broken.load();
    broken.auth.login("staff", "pass123");
    auto error = SalesHistory::report(broken.reports, broken.auth, day(today.addDays(2)), false);
    check(!broken.transactionError.isEmpty() && error.status.state == SalesHistory::State::Error &&
          error.daily.isEmpty() && error.movies.isEmpty(),
          "Data error outside selected period is reported, not converted to zero");

    cout << "Passed: " << passed << "\nFailed: " << failed
         << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
