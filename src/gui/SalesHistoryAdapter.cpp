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

bool matches(const QString& value, const QString& query)
{
    return value.contains(query.trimmed(), Qt::CaseInsensitive);
}
}

InvoiceResult history(InvoiceService& service, const AuthService& auth, const InvoiceFilter& filter, bool preview)
{
    if (preview) { return {{State::Error, "Dữ liệu minh họa không còn được hỗ trợ."}, {}}; }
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

Report report(ReportService& service, const AuthService& auth, const Period& period, bool preview)
{
    if (preview) { return {{State::Error, "Dữ liệu minh họa không còn được hỗ trợ."}}; }
    if (!auth.hasPermission("REPORT_VIEW")) { return {denied()}; }
    if (!period.valid()) { return {invalidDates()}; }
    if (!period.from.isValid() || !period.until.isValid()) {
        return {{State::Error, "Chọn ngày bắt đầu và ngày kết thúc để tải báo cáo thật."}};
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
