#include "SalesHistoryAdapter.h"
#include "../business/AuthService.h"
#include "../business/InvoiceService.h"
#include "../business/ReportService.h"
#include "../models/Invoice.h"
#include "../models/Ticket.h"
#include "../models/Showtime.h"
#include "../models/Movie.h"
#include "../models/Room.h"
#include "../models/Seat.h"
#include "../models/User.h"
#include "../models/Member.h"
#include <exception>
#include <stdexcept>
#include <limits>

namespace SalesHistory {
bool Period::valid() const
{
    return !from.isValid() || !until.isValid() || from < until;
}

bool Period::contains(const QDateTime& time) const
{
    return (!from.isValid() || time >= from) && (!until.isValid() || time < until);
}

namespace {
Status denied() { return {State::Error, "Tài khoản chưa được cấp quyền cho thao tác này."}; }
Status invalidDates() { return {State::Error, "Ngày kết thúc phải bằng hoặc sau ngày bắt đầu."}; }
Status demo() { return {State::Preview, "DEMO · Dữ liệu minh họa riêng, chỉ dùng để xem giao diện."}; }

Invoice exampleInvoice()
{
    const QDate today = QDate::currentDate();
    return {"DEMO-INV01", "NV mẫu 01", "Hành trình qua miền ký ức", "DEMO-S01", "Phòng 1",
            "Khách vãng lai", "PARTIALLY_CANCELLED", QDateTime(today, QTime(9, 15)),
            QDateTime(today.addDays(1), QTime(19, 30)), 145000, 45000, 100000,
            {{"DEMO-T01", "B02", "VIP", "REGULAR", "SOLD", 100000, 0, 100000,
              {}, {}, {}, 0, true, 100000},
             {"DEMO-T02", "A03", "STANDARD", "STUDENT", "CANCELLED", 50000, 5000, 45000,
              today.toString("dd/MM/yyyy") + " 10:05", "Admin mẫu", "Khách đổi lịch", 45000, false, 0}}};
}

bool matches(const QString& value, const QString& query)
{
    return value.contains(query.trimmed(), Qt::CaseInsensitive);
}

QList<Invoice> previewHistory()
{
    const Invoice mixed = exampleInvoice();
    const auto today = mixed.created.date();
    Invoice active{"DEMO-INV02", "NV mẫu 02", "Bình minh", "DEMO-S02", "Phòng 2", "Khách vãng lai",
                   "ACTIVE", today.addDays(-5).startOfDay(), QDateTime(today.addDays(-3), QTime(18, 0)),
                   70000, 0, 70000, {{"DEMO-T03", "A01", "STANDARD", "REGULAR", "SOLD", 70000, 0,
                   70000, {}, {}, {}, 0, false, 0}}};
    Invoice cancelled{"DEMO-INV03", "NV mẫu 01", "Qua đèo", "DEMO-S03", "Phòng 1", "Khách vãng lai",
                      "CANCELLED", today.addDays(-4).startOfDay(), QDateTime(today, QTime(18, 0)),
                      60000, 60000, 0, {{"DEMO-T04", "A05", "STANDARD", "REGULAR", "CANCELLED",
                      60000, 0, 60000, today.addDays(-1).toString("dd/MM/yyyy") + " 14:30", "Admin mẫu",
                      "Đổi suất chiếu", 60000, false, 0}}};
    return {mixed, active, cancelled};
}
}

InvoiceResult history(const AuthService& auth, const InvoiceFilter& filter, bool preview)
{
    const bool all = auth.hasPermission("INVOICE_VIEW_ALL");
    if (!all && !auth.hasPermission("INVOICE_VIEW_OWN")) {
        return {denied(), {}};
    }
    if (!filter.period.valid()) {
        return {invalidDates(), {}};
    }
    // TODO: BACKEND INTEGRATION — service must scope both list and detail to the session.
    if (!preview || !all) {
        return {{State::NotImplemented, "Đang chờ dịch vụ tra cứu hóa đơn theo quyền người lập."}, {}};
    }
    InvoiceResult result{demo(), {}};
    for (const auto& invoice : previewHistory()) {
        if (filter.period.contains(invoice.created) && matches(invoice.id, filter.code)
            && matches(invoice.staff, filter.staff) && matches(invoice.movie, filter.movie)
            && matches(invoice.show, filter.show)) {
            result.invoices.append(invoice);
        }
    }
    return result;
}

InvoiceResult history(InvoiceService& service, const AuthService& auth, const InvoiceFilter& filter, bool preview)
{
    if (preview) { return history(auth, filter, true); }
    if (!filter.period.valid()) { return {invalidDates(), {}}; }

    InvoiceResult result{{State::Available, {}}, {}};
    try {
        const bool all = auth.hasPermission("INVOICE_VIEW_ALL");
        if (!all && !auth.hasPermission("INVOICE_VIEW_OWN")) { return {denied(), {}}; }
        const QDate today = QDate::currentDate();
        const QDateTime from = filter.period.from.isValid() ? filter.period.from :
            all ? QDate(1900, 1, 1).startOfDay() : today.startOfDay();
        const QDateTime until = filter.period.until.isValid() ? filter.period.until :
            all ? QDate(9999, 12, 31).startOfDay() : today.addDays(1).startOfDay();
        if (from >= until) { return {invalidDates(), {}}; }

        std::vector<const ::Invoice*> source;
        const QString key = filter.code.trimmed();
        if (!all && !key.isEmpty()) {
            const ::Invoice* invoice = service.findInvoiceById(key.toStdString());
            if (invoice) { source.push_back(invoice); }
        } else {
            source = service.getInvoiceHistory(from.toString(Qt::ISODate).toStdString(),
                                               until.toString(Qt::ISODate).toStdString(),
                                               filter.staff.trimmed().toStdString());
        }

        for (const ::Invoice* record : source) {
            const ::Showtime* show = record->getShowtime();
            const ::User* seller = record->getSeller();
            if (!show || !seller || !show->getMovie() || !show->getRoom()) {
                throw std::runtime_error("Lien ket hoa don khong day du");
            }
            Invoice item;
            item.id = QString::fromStdString(record->getInvoiceId());
            item.staff = QString::fromStdString(seller->getFullName());
            item.movie = QString::fromStdString(show->getMovie()->getTitle());
            item.show = QString::fromStdString(show->getShowtimeId());
            item.room = QString::fromStdString(show->getRoom()->getName());
            item.member = record->getMember() ?
                QString::fromStdString(record->getMember()->getFullName()) : "Khách vãng lai";
            item.created = QDateTime::fromString(QString::fromStdString(record->getCreatedAt()), Qt::ISODate);
            item.starts = QDateTime::fromString(QString::fromStdString(show->getStartAt()), Qt::ISODate);
            const auto state = service.getInvoiceStatus(record->getInvoiceId());
            item.status = state == InvoiceStatus::ACTIVE ? "ACTIVE" :
                state == InvoiceStatus::PARTIALLY_CANCELLED ? "PARTIALLY_CANCELLED" : "CANCELLED";
            item.original = record->getTotalAmount();
            item.refunded = service.getRefundAmount(record->getInvoiceId());
            item.remaining = service.getRemainingAmount(record->getInvoiceId());
            item.ticketCount = record->getTicketCount();
            if (filter.period.contains(item.created) && matches(item.id, filter.code) &&
                matches(item.movie, filter.movie) &&
                matches(item.show, filter.show)) {
                for (const ::Ticket* ticket : service.getInvoiceTickets(record->getInvoiceId())) {
                    if (!ticket || !ticket->getSeat()) {
                        throw std::runtime_error("Du lieu ve hoa don khong hop le");
                    }
                    item.tickets.append({QString::fromStdString(ticket->getTicketId()),
                        QString::fromStdString(ticket->getSeat()->getSeatId()),
                        ticket->getSeat()->getSeatType() == SeatType::COUPLE ? "COUPLE" :
                            ticket->getSeat()->getSeatType() == SeatType::VIP ? "VIP" : "STANDARD",
                        ticket->getTicketType() == TicketType::STUDENT ? "STUDENT" : "REGULAR",
                        ticket->getStatus() == TicketStatus::SOLD ? "SOLD" : "CANCELLED",
                        ticket->getBasePrice(), ticket->getDiscountAmount(), ticket->getPaidAmount(),
                        QString::fromStdString(ticket->getCancelledAt()),
                        QString::fromStdString(ticket->getCancelledBy()),
                        QString::fromStdString(ticket->getCancelReason()), ticket->getRefundAmount(), false, 0});
                }
                result.invoices.append(item);
            }
        }
    } catch (const std::exception& error) {
        return {{State::Error, QString::fromUtf8(error.what())}, {}};
    }
    return result;
}

InvoiceResult cancellationLookup(const AuthService& auth, const QString& code, bool preview)
{
    Q_UNUSED(code);
    Q_UNUSED(preview);
    if (!auth.hasPermission("TICKET_CANCEL")) {
        return {denied(), {}};
    }
    return {{State::NotImplemented, "Tra vé và xem trước hoàn tiền thực hiện qua BookingService tại TicketCancellationView."}, {}};
}

InvoiceResult cancellationLookup(InvoiceService& service, const AuthService& auth, const QString& code, bool preview)
{
    Q_UNUSED(preview);
    if (!auth.hasPermission("TICKET_CANCEL")) { return {denied(), {}}; }
    const QString key = code.trimmed();
    if (key.isEmpty()) {
        return {{State::NotImplemented, "Tra mã vé bằng BookingService::previewCancellation() tại TicketCancellationView."}, {}};
    }
    if (!key.startsWith("INV", Qt::CaseInsensitive)) {
        return {{State::NotImplemented, "Tra mã vé bằng BookingService::previewCancellation() tại TicketCancellationView."}, {}};
    }
    try {
        const auto result = history(service, auth, {{}, key, {}, {}, {}}, false);
        if (result.status.state != State::Available) { return result; }
        if (result.invoices.size() != 1 || result.invoices.first().id.compare(key, Qt::CaseInsensitive) != 0) {
            return {{State::Available, "Không tìm thấy hóa đơn."}, {}};
        }
        InvoiceResult visible = result;
        visible.status.message = "Đây là tóm tắt hóa đơn; tra mã vé và xem trước hoàn tiền tại TicketCancellationView.";
        return visible;
    } catch (const std::exception& error) {
        return {{State::Error, QString::fromUtf8(error.what())}, {}};
    }
}

Report report(const AuthService& auth, const Period& period, bool preview)
{
    if (!auth.hasPermission("REPORT_VIEW")) {
        return {denied()};
    }
    if (!period.valid()) {
        return {invalidDates()};
    }
    // TODO: BACKEND INTEGRATION — request cash flow and SOLD rankings, including tie breaks.
    if (!preview) {
        return {{State::NotImplemented, "Đang chờ dịch vụ thống kê doanh thu."}};
    }
    // Independent, precomputed display fixture. Yesterday includes a refund from an older sale.
    Report result{demo()};
    const auto today = QDate::currentDate();
    const bool first = period.contains(today.addDays(-1).startOfDay());
    const bool last = period.contains(today.startOfDay());
    if (first) {
        result.daily.append({today.addDays(-1).toString("dd/MM"), -60000});
    }
    if (last) {
        result.daily.append({today.toString("dd/MM"), 100000});
        result.movies.append({"Hành trình qua miền ký ức và những thành phố bên kia đại dương", 100000, 1});
    }
    result.sold = last ? 145000 : 0;
    result.refunded = first && last ? 105000 : first ? 60000 : last ? 45000 : 0;
    result.net = first && last ? 40000 : first ? -60000 : last ? 100000 : 0;
    result.issued = last ? 2 : 0;
    result.cancelled = int(first) + int(last);
    return result;
}

Report report(ReportService& service, const AuthService& auth, const Period& period, bool preview)
{
    if (preview) { return report(auth, period, true); }
    if (!auth.hasPermission("REPORT_VIEW")) { return {denied()}; }
    if (!period.valid()) { return {invalidDates()}; }
    if (!period.from.isValid() || !period.until.isValid()) {
        return {{State::NotImplemented, "Chọn ngày bắt đầu và ngày kết thúc để tải báo cáo thật."}};
    }
    try {
        const std::string from = period.from.toString(Qt::ISODate).toStdString();
        const std::string until = period.until.toString(Qt::ISODate).toStdString();
        Report result{{State::Available, {}}};
        result.sold = service.getTotalSales(from, until);
        result.refunded = service.getTotalRefund(from, until);
        result.net = service.getActualRevenue(from, until);
        result.issued = service.getSoldTicketCount(from, until);
        result.cancelled = service.getCancelledTicketCount(from, until);
        const bool byMonth = period.from.daysTo(period.until) > 62;
        for (QDateTime day = period.from; day < period.until;) {
            const QDateTime nextBoundary = byMonth
                ? QDate(day.date().year(), day.date().month(), 1).addMonths(1).startOfDay()
                : day.addDays(1);
            const QDateTime next = !nextBoundary.isValid() || nextBoundary >= period.until
                ? period.until : nextBoundary;
            result.daily.append({byMonth ? day.date().toString("MM/yyyy") : day.date().toString("dd/MM/yyyy"),
                service.getActualRevenue(day.toString(Qt::ISODate).toStdString(),
                                         next.toString(Qt::ISODate).toStdString())});
            day = next;
        }
        for (const Movie* movie : service.getTopMovies(from, until, std::numeric_limits<int>::max())) {
            if (!movie) { throw std::runtime_error("Du lieu phim bao cao khong hop le"); }
            result.movies.append({QString::fromStdString(movie->getTitle()),
                service.getMovieRevenue(movie->getMovieId(), from, until),
                service.getMovieSoldTicketCount(movie->getMovieId(), from, until)});
        }
        return result;
    } catch (const std::exception& error) {
        return {{State::Error, QString::fromUtf8(error.what())}};
    }
}
}
