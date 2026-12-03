#include "../../src/gui/ApplicationContext.h"
#include "../../src/gui/BookingAdapter.h"
#include "../../src/gui/BookingView.h"
#include "../../src/gui/PricingManagementView.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableView>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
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
QPushButton* button(QWidget& view, const QString& text)
{
    for (auto* item : view.findChildren<QPushButton*>()) {
        if (item->text() == text) { return item; }
    }
    return nullptr;
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QTemporaryDir data;
    if (!data.isValid()) { return 2; }
    bool ready = true;
    for (const QString name : {"rooms", "seats", "members", "pricing"}) {
        ready &= QFile::copy(QString(PBL2_GUI_FIXTURES) + "/" + name + ".txt",
                             data.filePath(name + ".txt"));
    }
    const QByteArray future = QDate::currentDate().addDays(5).toString(Qt::ISODate).toUtf8();
    const QByteArray today = QDate::currentDate().toString(Qt::ISODate).toUtf8();
    ready &= write(data.filePath("users.txt"), "USR0001|cashier|pass123|Cashier|STAFF|1\n");
    ready &= write(data.filePath("role_permissions.txt"),
                   "STAFF|TICKET_SELL\nSTAFF|MOVIE_VIEW\nSTAFF|SHOWTIME_VIEW\n"
                   "STAFF|ROOM_VIEW\nSTAFF|SEAT_VIEW\nSTAFF|MEMBER_VIEW\n"
                   "STAFF|PRICING_VIEW\nSTAFF|INVOICE_VIEW_ALL\nSTAFF|REPORT_VIEW\n");
    ready &= write(data.filePath("movies.txt"),
                   "MOV0001|Chuyen tau dem|Drama|90|13|2000-01-01|2099-12-31|1\n");
    ready &= write(data.filePath("showtimes.txt"),
                   "SHW0001|MOV0001|ROM0001|" + future + "T09:00:00|" + future + "T10:30:00|SCHEDULED\n");
    ready &= write(data.filePath("invoices.txt"),
                   "INV0001|SHW0001|USR0001||" + today + "T09:00:00|75000\n");
    ready &= write(data.filePath("tickets.txt"),
                   "TKT0001|INV0001|SHW0001|A02|REGULAR|75000|0|75000|0|SOLD||||0\n");
    if (!ready) { return 2; }
    const QByteArray oldInvoices = read(data.filePath("invoices.txt"));
    const QByteArray oldTickets = read(data.filePath("tickets.txt"));
    const QByteArray oldMembers = read(data.filePath("members.txt"));
    ApplicationContext ctx(data.path());
    check(ctx.load().isEmpty() && ctx.transactionError.isEmpty(), "Booking fixture loads");
    check(ctx.auth.login("cashier", "pass123"), "Permission-only cashier logs in");
    BookingView view(ctx);
    view.resize(1100, 750);
    view.show();
    view.refresh();
    auto* movies = view.findChild<QComboBox*>("bookingMovie");
    auto* shows = view.findChild<QComboBox*>("bookingShow");
    auto* grid = view.findChild<QTableView*>("bookingGrid");
    auto* types = view.findChild<QTableWidget*>("ticketTypes");
    auto* quote = view.findChild<QTableWidget*>("quoteLines");
    auto* member = view.findChild<QComboBox*>("bookingMember");
    auto* query = view.findChild<QLineEdit*>("memberLookup");
    auto* notice = view.findChild<QLabel*>("catalogStatus");
    auto* total = view.findChild<QLabel*>("quoteTotal");
    auto* selectedSeats = view.findChild<QLabel*>("bookingSelectedSeats");
    check(movies && shows && grid && types && quote && member && query && total,
          "Booking controls are present");
    if (!movies || !shows || !grid || !types || !quote || !member || !query || !total) { return 2; }
    movies->setCurrentIndex(movies->findData("MOV0001"));
    shows->setCurrentIndex(shows->findData("SHW0001"));
    button(view, "Tiếp tục →")->click();
    auto availability = BookingAdapter::loadAvailability(ctx.booking, "SHW0001");
    check(availability.verified && availability.status("A02") == BookingAdapter::SeatStatus::Sold &&
          availability.status("A01") == BookingAdapter::SeatStatus::Available,
          "Service availability marks sold and free seats");
    check(!BookingAdapter::loadAvailability(ctx.booking, "SHW9999").verified,
          "Empty availability is not mislabelled as sold out");
    auto cell = [&](int row, int col) {
        const QModelIndex index = grid->model()->index(row, col);
        grid->scrollTo(index);
        app.processEvents();
        QTest::mouseClick(grid->viewport(), Qt::LeftButton, Qt::NoModifier,
                          grid->visualRect(index).center());
    };
    auto color = [&](int row, int col) {
        return grid->model()->index(row, col).data(Qt::BackgroundRole).value<QColor>();
    };
    check(color(0, 0) == QColor("#DBEAFE") && color(1, 0) == QColor("#FEF3C7") &&
          color(4, 3) == QColor("#F3E8FF") &&
          color(0, 1) == QColor("#EF4444") && color(0, 3) == QColor("#F1F5F9"),
          "Seat map colors distinguish standard, couple, sold and empty positions");
    const auto bookingLegend = view.findChildren<QLabel*>("seatLegend");
    check(grid->model()->headerData(0, Qt::Vertical) == "A" &&
          grid->model()->headerData(0, Qt::Horizontal) == "1" &&
          !grid->verticalHeader()->isHidden() && !grid->horizontalHeader()->isHidden() &&
          grid->horizontalHeader()->defaultSectionSize() == 88 &&
          grid->verticalHeader()->defaultSectionSize() == 62 && bookingLegend.size() == 6 &&
          bookingLegend[0]->text() == QString::fromUtf8("Ghế thường") &&
          bookingLegend[2]->text() == QString::fromUtf8("Ghế đôi") &&
          bookingLegend[0]->styleSheet().contains("#DBEAFE"),
          "Booking map shows shared row, column, size and Vietnamese legend");
    cell(0, 1);
    check(types->rowCount() == 0, "Already sold seat cannot be selected");
    cell(0, 3);
    check(types->rowCount() == 0, "Empty position cannot be selected");
    cell(0, 0);
    cell(4, 3);
    check(types->rowCount() == 2 && color(0, 0) == QColor("#16A34A") &&
          color(4, 3) == QColor("#16A34A") &&
          grid->model()->index(4, 3).data().toString().contains(QString::fromUtf8("✓")) &&
          selectedSeats && selectedSeats->text().contains("A01") && selectedSeats->text().contains("E04"),
          "Selection turns seats green with ticks and updates selected list");
    button(view, "Hoàn tác chọn ghế")->click();
    check(types->rowCount() == 1 && types->item(0, 0)->text() == "A01" &&
          color(4, 3) == QColor("#F3E8FF"), "Undo restores the couple seat color");
    button(view, "Quay lại")->click();
    cell(0, 0);
    check(types->rowCount() == 0 && color(0, 0) == QColor("#DBEAFE") &&
          selectedSeats->text().contains(QString::fromUtf8("Chưa có")),
          "Clicking a selected seat restores its own type color");
    cell(0, 0);
    cell(4, 3);
    button(view, "Bỏ chọn tất cả ghế")->click();
    check(types->rowCount() == 0 && color(0, 0) == QColor("#DBEAFE") &&
          color(4, 3) == QColor("#F3E8FF"), "Clear all restores each seat type color");
    button(view, "Quay lại")->click();
    cell(0, 0);
    cell(4, 3);
    shows->setCurrentIndex(0);
    check(grid->model()->rowCount() == 0 && selectedSeats->text().contains(QString::fromUtf8("Chưa có")),
          "Changing showtime clears seat colors and selected list");
    shows->setCurrentIndex(shows->findData("SHW0001"));
    button(view, "Tiếp tục →")->click();
    cell(0, 0);
    cell(4, 3);
    button(view, "Tiếp tục →")->click();
    auto* studentType = qobject_cast<QComboBox*>(types->cellWidget(1, 2));
    studentType->setCurrentIndex(1);
    query->setText("MEM0001");
    member->setCurrentIndex(member->findData("MEM0001"));
    button(view, "Tiếp tục →")->click();
    BookingSummary expected;
    check(ctx.booking.calculateBooking("SHW0001", {{"A01", TicketType::REGULAR},
          {"E04", TicketType::STUDENT}}, "MEM0001", expected) &&
          quote->rowCount() == 2 && quote->item(0, 5)->text() == formatVnd(expected.ticketPrices[0]) &&
          quote->item(1, 5)->text() == formatVnd(expected.ticketPrices[1]) &&
          total->text().contains(formatVnd(expected.totalAmount)),
          "Quote displays Service ticket prices and total");
    auto* finish = button(view, "Hoàn tất giao dịch");
    check(finish && !finish->isEnabled(), "Checkout requires age, student and payment confirmations");
    for (auto* box : view.findChildren<QCheckBox*>()) { box->setChecked(true); }
    check(finish->isEnabled(), "Explicit confirmations enable checkout");
    const int oldPoints = ctx.members.findMemberById("MEM0001")->getPoints();
    finish->click();
    app.processEvents();
    check(ctx.invoices.findInvoiceById("INV0002") != nullptr &&
          ctx.members.findMemberById("MEM0001")->getPoints() == oldPoints + expected.earnedPoints &&
          ctx.booking.getAvailableSeats("SHW0001").size() == availability.availableIds.size() - 2,
          "Sale creates invoice, awards points and refreshes availability in RAM");
    check(notice && notice->text().contains("INV0002") && notice->text().contains("RAM"),
          "Confirmation identifies invoice and pending application save");
    check(read(data.filePath("invoices.txt")) == oldInvoices &&
          read(data.filePath("tickets.txt")) == oldTickets &&
          read(data.filePath("members.txt")) == oldMembers,
          "Sale does not write TXT before application save");
    finish->click();
    check(ctx.invoices.getInvoiceHistory(today.toStdString() + "T00:00:00",
          QDate::currentDate().addDays(1).toString(Qt::ISODate).toStdString() + "T00:00:00").size() == 2,
          "Repeated checkout click cannot create another invoice");
    check(ctx.saveAll().isEmpty(), "Application save persists completed RAM transaction");
    ApplicationContext reopened(data.path());
    check(reopened.load().isEmpty() && reopened.auth.login("cashier", "pass123") &&
          reopened.invoices.findInvoiceById("INV0002") != nullptr,
          "Restart reloads saved invoice");
    movies->setCurrentIndex(movies->findData("MOV0001"));
    shows->setCurrentIndex(shows->findData("SHW0001"));
    button(view, "Tiếp tục →")->click();
    cell(0, 2);
    check(types->rowCount() == 1, "Another free seat can be selected");
    std::string outsideInvoice;
    check(ctx.booking.createBooking("SHW0001", {{"A03", TicketType::REGULAR}}, "", true, true,
                                    outsideInvoice), "External sale fixture updates RAM");
    view.refresh();
    check(types->rowCount() == 0 &&
          grid->model()->index(0, 2).data(Qt::ToolTipRole).toString().contains("đã bán"),
          "Refresh drops stale selection and re-reads sold seats");
    ctx.auth.logout();
    view.refresh();
    check(movies->count() == 1 && !button(view, "Tiếp tục →")->isEnabled(),
          "Logged-out user cannot continue booking");
    check(ctx.auth.login("cashier", "pass123"), "Seller can reopen booking session");
    view.refresh();
    ctx.blockSaving();
    view.refresh();
    check(!button(view, "Tiếp tục →")->isEnabled() && !ctx.saveAll().isEmpty(),
          "Suspect RAM blocks booking and saveAll");
    cout << "Passed: " << passed << "\nFailed: " << failed << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
