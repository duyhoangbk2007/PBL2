#include "../../src/gui/ApplicationContext.h"
#include "../../src/gui/TicketCancellationView.h"
#include <QApplication>
#include <QCheckBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <iostream>

using namespace std;
int passed = 0, failed = 0;
void check(bool ok, const char* name)
{
    cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    (ok ? passed : failed)++;
}
bool write(const QString& path, const QByteArray& bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}
QByteArray read(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) { return {}; }
    return file.readAll();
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
    const QByteArray future = QDate::currentDate().addDays(5).toString(Qt::ISODate).toUtf8();
    const QByteArray past = QDate::currentDate().addDays(-5).toString(Qt::ISODate).toUtf8();
    const QByteArray created = QDate::currentDate().addDays(-10).toString(Qt::ISODate).toUtf8();
    ready &= write(data.filePath("users.txt"),
                   "USR0001|staff|pass123|Cashier|STAFF|1\nUSR0002|admin|pass123|Manager|ADMIN|1\n");
    ready &= write(data.filePath("role_permissions.txt"),
                   "STAFF|TICKET_CANCEL\nSTAFF|INVOICE_VIEW_ALL\nADMIN|INVOICE_VIEW_ALL\n");
    ready &= write(data.filePath("showtimes.txt"),
                   "SHW0001|MOV0002|ROM0002|" + future + "T10:00:00|" + future + "T12:00:00|SCHEDULED\n"
                   "SHW0002|MOV0002|ROM0002|" + past + "T10:00:00|" + past + "T12:00:00|SCHEDULED\n");
    ready &= write(data.filePath("invoices.txt"),
                   "INV0001|SHW0001|USR0001||" + created + "T09:00:00|75000\n"
                   "INV0002|SHW0002|USR0001||" + created + "T09:00:00|75000\n");
    ready &= write(data.filePath("tickets.txt"),
                   "TKT0001|INV0001|SHW0001|A01|REGULAR|75000|0|75000|0|SOLD||||0\n"
                   "TKT0002|INV0002|SHW0002|A02|REGULAR|75000|0|75000|0|SOLD||||0\n");
    if (!ready) { return 2; }
    const QByteArray before = read(data.filePath("tickets.txt"));
    ApplicationContext ctx(data.path());
    check(ctx.load().isEmpty() && ctx.transactionError.isEmpty(), "Cancellation fixture loads");
    check(ctx.auth.login("staff", "pass123"), "Custom TICKET_CANCEL user logs in");
    TicketCancellationView view(ctx.booking, ctx.invoices, ctx.auth);
    view.resize(850, 540);
    view.show();
    auto* query = view.findChild<QLineEdit*>("cancellationCode");
    auto* reason = view.findChild<QPlainTextEdit*>("cancellationReason");
    auto* submit = view.findChild<QPushButton*>("cancellationSubmit");
    auto* status = view.findChild<QLabel*>("catalogStatus");
    auto* summary = view.findChild<QLabel*>("cancellationInvoiceInfo");
    check(query && reason && submit && status && summary && !submit->isEnabled() && !reason->isEnabled(),
          "GUI exposes safe blocked state until ticket read API exists");
    if (!query || !submit || !status || !summary) { return 2; }
    query->setText("TKT0001");
    check(status->text().contains("BLOCKED") && summary->text().isEmpty() && !submit->isEnabled(),
          "Ticket code is not falsely resolved from repository or demo data");
    query->setText("INV0001");
    check(summary->text().contains("INV0001") && status->text().contains("BLOCKED"),
          "Invoice summary is read through InvoiceService without ticket details");
    query->setText("INV9999");
    check(summary->text().isEmpty() && status->text().contains("Không tìm thấy"),
          "Missing invoice is reported without fake ticket rows");
    check(read(data.filePath("tickets.txt")) == before,
          "Blocked GUI does not mutate RAM or TXT");

    check(!ctx.booking.cancelTicket("TKT9999", "Doi lich", true),
          "BookingService rejects nonexistent ticket");
    check(!ctx.booking.cancelTicket("TKT0001", "Doi lich", false),
          "BookingService requires refund confirmation");
    check(!ctx.booking.cancelTicket("TKT0001", "", true),
          "BookingService rejects invalid reason");
    check(!ctx.booking.cancelTicket("TKT0002", "Doi lich", true),
          "BookingService rejects showtime already started");
    check(ctx.booking.cancelTicket("TKT0001", "Doi lich", true),
          "BookingService cancels eligible SOLD ticket in RAM");
    check(!ctx.booking.cancelTicket("TKT0001", "Doi lich", true),
          "BookingService rejects duplicate cancellation");
    check(ctx.invoices.getRefundAmount("INV0001") == 75000 &&
          read(data.filePath("tickets.txt")) == before,
          "Refund snapshot changes RAM only until application save");
    query->setText("INV0001");
    view.refresh();
    check(summary->text().contains("CANCELLED") && summary->text().contains("75"),
          "Invoice summary refreshes after Service cancellation");
    ctx.auth.logout();
    check(ctx.auth.login("admin", "pass123"), "Role without TICKET_CANCEL logs in");
    view.refresh();
    check(status->text().contains("không có quyền") && summary->text().isEmpty(),
          "Permission-only hides cancellation information after role change");
    bool denied = false;
    try { ctx.booking.cancelTicket("TKT0002", "Doi lich", true); }
    catch (const std::exception&) { denied = true; }
    check(denied, "BookingService rejects missing TICKET_CANCEL despite ADMIN role");

    cout << "Passed: " << passed << "\nFailed: " << failed
         << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
