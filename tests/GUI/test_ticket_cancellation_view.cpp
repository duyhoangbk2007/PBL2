#include "../../src/gui/ApplicationContext.h"
#include "../../src/gui/TicketCancellationView.h"
#include "../../src/gui/SalesHistoryAdapter.h"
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
                   "STAFF|TICKET_CANCEL\nSTAFF|TICKET_SELL\nSTAFF|INVOICE_VIEW_ALL\nSTAFF|REPORT_VIEW\nADMIN|INVOICE_VIEW_ALL\n");
    ready &= write(data.filePath("showtimes.txt"),
                   "SHW0001|MOV0002|ROM0002|" + future + "T10:00:00|" + future + "T12:00:00|SCHEDULED\n"
                   "SHW0002|MOV0002|ROM0002|" + past + "T10:00:00|" + past + "T12:00:00|SCHEDULED\n");
    ready &= write(data.filePath("invoices.txt"),
                   "INV0001|SHW0001|USR0001||" + created + "T09:00:00|75000\n"
                   "INV0002|SHW0002|USR0001||" + created + "T09:00:00|75000\n"
                   "INV0003|SHW0001|USR0001||" + created + "T09:00:00|75000\n"
                   "INV0004|SHW0001|USR0001||" + created + "T09:00:00|75000\n");
    ready &= write(data.filePath("tickets.txt"),
                   "TKT0001|INV0001|SHW0001|A01|REGULAR|75000|0|75000|0|SOLD||||0\n"
                   "TKT0002|INV0002|SHW0002|A02|REGULAR|75000|0|75000|0|SOLD||||0\n"
                   "TKT0003|INV0003|SHW0001|A02|REGULAR|75000|0|75000|0|SOLD||||0\n"
                   "TKT0004|INV0004|SHW0001|C04|REGULAR|75000|0|75000|0|SOLD||||0\n");
    if (!ready) { return 2; }
    const QByteArray before = read(data.filePath("tickets.txt"));
    ApplicationContext ctx(data.path());
    check(ctx.load().isEmpty() && ctx.transactionError.isEmpty(), "Cancellation fixture loads");
    check(ctx.auth.login("staff", "pass123"), "Custom TICKET_CANCEL user logs in");
    TicketCancellationView view(ctx.booking, ctx.invoices, ctx.auth, &ctx);
    view.resize(850, 540);
    view.show();
    auto* query = view.findChild<QLineEdit*>("cancellationCode");
    auto* reason = view.findChild<QPlainTextEdit*>("cancellationReason");
    auto* submit = view.findChild<QPushButton*>("cancellationSubmit");
    auto* status = view.findChild<QLabel*>("catalogStatus");
    auto* summary = view.findChild<QLabel*>("cancellationInvoiceInfo");
    check(query && reason && submit && status && summary && !submit->isEnabled() && reason->isEnabled(),
          "Cancellation controls require a verified preview");
    if (!query || !submit || !status || !summary) { return 2; }
    query->setText("TKT0001");
    check(summary->text().contains("TKT0001") && summary->text().contains("75") && !submit->isEnabled(),
          "Preview shows ticket and refund from BookingService");
    reason->setPlainText("Doi lich");
    check(!submit->isEnabled(), "Refund confirmation is required");
    auto* confirmed = view.findChild<QCheckBox*>("cancellationRefundConfirmed");
    confirmed->setChecked(true);
    check(submit->isEnabled(), "Valid preview, reason and confirmation enable cancellation");
    reason->setPlainText("Invalid|reason");
    check(!submit->isEnabled(), "Invalid TXT delimiter in reason cannot be submitted");
    reason->setPlainText("Doi lich");
    query->setText("TKT9999");
    check(summary->text().isEmpty() && status->text().contains("Không tìm thấy") &&
          reason->toPlainText().isEmpty() && !confirmed->isChecked() && !submit->isEnabled(),
          "Unknown ticket clears preview, reason and refund confirmation");
    query->setText("TKT0002");
    check(summary->text().contains("TKT0002") && !submit->isEnabled(),
          "Started showtime cannot be cancelled");
    check(read(data.filePath("tickets.txt")) == before,
          "Preview does not write TXT");

    check(!ctx.booking.cancelTicket("TKT9999", "Doi lich", true),
          "BookingService rejects nonexistent ticket");
    check(!ctx.booking.cancelTicket("TKT0001", "Doi lich", false),
          "BookingService requires refund confirmation");
    check(!ctx.booking.cancelTicket("TKT0001", "", true),
          "BookingService rejects invalid reason");
    check(!ctx.booking.cancelTicket("TKT0002", "Doi lich", true),
          "BookingService rejects showtime already started");
    query->setText("TKT0001");
    check(reason->toPlainText().isEmpty() && !confirmed->isChecked() && !submit->isEnabled(),
          "Changing ticket requires new reason and refund confirmation");
    reason->setPlainText("Doi lich");
    confirmed->setChecked(true);
    check(submit->isEnabled(), "Eligible ticket can be submitted after fresh preview");
    submit->click();
    check(status->text().contains("Đã hủy") && !submit->isEnabled(),
          "GUI cancels eligible SOLD ticket once and clears submit state");
    check(!ctx.booking.cancelTicket("TKT0001", "Doi lich", true),
          "BookingService rejects duplicate cancellation");
    check(ctx.invoices.getRefundAmount("INV0001") == 75000 &&
          read(data.filePath("tickets.txt")) == before,
          "Refund snapshot changes RAM only until application save");
    const auto invoice = SalesHistory::history(ctx.invoices, ctx.auth,
        {{}, "INV0001", {}, {}, {}}, false);
    const QDate today = QDate::currentDate();
    const auto report = SalesHistory::report(ctx.reports, ctx.auth,
        {today.startOfDay(), today.addDays(1).startOfDay()}, false);
    bool seatAvailable = false;
    for (const Seat* seat : ctx.booking.getAvailableSeats("SHW0001")) {
        seatAvailable |= seat && seat->getSeatId() == "A01";
    }
    check(invoice.status.state == SalesHistory::State::Available && invoice.invoices.size() == 1 &&
          invoice.invoices.first().tickets.size() == 1 &&
          invoice.invoices.first().tickets.first().status == "CANCELLED" &&
          report.status.state == SalesHistory::State::Available && report.refunded == 75000 &&
          report.cancelled == 1 && seatAvailable,
          "Invoice, report and seat availability re-read cancellation from RAM");
    view.refresh();
    check(summary->text().contains("CANCELLED") && !submit->isEnabled(),
          "Cancellation preview refreshes to CANCELLED after Service update");
    ctx.auth.logout();
    check(ctx.auth.login("admin", "pass123"), "Role without TICKET_CANCEL logs in");
    view.refresh();
    check(status->text().contains("không có quyền") && summary->text().isEmpty(),
          "Permission-only hides cancellation information after role change");
    bool denied = false;
    try { ctx.booking.cancelTicket("TKT0002", "Doi lich", true); }
    catch (const std::exception&) { denied = true; }
    check(denied, "BookingService rejects missing TICKET_CANCEL despite ADMIN role");
    ctx.auth.logout();
    check(ctx.auth.login("staff", "pass123"), "Seller can reopen cancellation session");
    query->setText("TKT0003");
    confirmed->setChecked(true);
    reason->setPlainText("Doi lich");
    check(submit->isEnabled(), "Second valid ticket is writable before external change");
    check(ctx.booking.cancelTicket("TKT0003", "Doi lich", true),
          "External cancellation changes eligibility after preview");
    submit->click();
    check(!status->text().contains("Đã hủy vé trong RAM") &&
          summary->text().contains("CANCELLED") && !submit->isEnabled(),
          "GUI respects Service recheck and does not report success from stale preview");
    query->setText("TKT0004");
    reason->setPlainText("Doi lich");
    confirmed->setChecked(true);
    check(submit->isEnabled(), "Another valid ticket is writable before lock");
    ctx.blockSaving();
    view.refresh();
    check(!submit->isEnabled() && !ctx.saveAll().isEmpty(),
          "Suspect RAM blocks cancellation and saveAll in the same session");

    cout << "Passed: " << passed << "\nFailed: " << failed
         << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
