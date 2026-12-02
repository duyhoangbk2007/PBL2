#include "ReportService.h"
#include "../utils/DateTime.h"
#include "../utils/Validator.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>
using namespace std;

ReportService::ReportService(IRepository<Invoice>& invoiceRepo,
                             IRepository<Ticket>& ticketRepo,
                             IRepository<Movie>& movieRepo,
                             IRepository<Showtime>& showtimeRepo,
                             AuthService& authService)
    : invoiceRepo(invoiceRepo),
      ticketRepo(ticketRepo),
      movieRepo(movieRepo),
      showtimeRepo(showtimeRepo),
      authService(authService)
{
}

void ReportService::validateRange(const string& from,
                                  const string& to) const
{
    if (!Validator::isValidDateTime(from) ||
        !Validator::isValidDateTime(to) ||
        !DateTime::isBefore(from, to))
    {
        throw invalid_argument("Khoang thoi gian bao cao khong hop le");
    }
}

void ReportService::requireLoadedData(bool requireMovie)
{
    if (!invoiceRepo.isLoaded() || !ticketRepo.isLoaded() ||
        !showtimeRepo.isLoaded())
    {
        throw runtime_error("Chua nap du lieu hoa don, ve hoac suat chieu");
    }
    if (requireMovie && !movieRepo.isLoaded())
    {
        throw runtime_error("Chua nap du lieu phim");
    }
}

void ReportService::validateTicket(const Ticket* ticket)
{
    if (ticket == nullptr ||
        !isfinite(ticket->getPaidAmount()) || ticket->getPaidAmount() < 0 ||
        !isfinite(ticket->getRefundAmount()) || ticket->getRefundAmount() < 0)
    {
        throw runtime_error("Du lieu ve bao cao khong hop le");
    }
    const Invoice* invoice = invoiceRepo.findById(ticket->getInvoiceId());
    const Showtime* showtime = showtimeRepo.findById(ticket->getShowtimeId());
    if (invoice == nullptr || showtime == nullptr ||
        ticket->getInvoice() != invoice || ticket->getShowtime() != showtime ||
        invoice->getShowtimeId() != ticket->getShowtimeId())
    {
        throw runtime_error("Lien ket ve, hoa don hoac suat chieu khong hop le");
    }
    if (ticket->getStatus() == TicketStatus::SOLD)
    {
        if (ticket->getRefundAmount() != 0 ||
            !ticket->getCancelledAt().empty() ||
            !ticket->getCancelledBy().empty() ||
            !ticket->getCancelReason().empty())
        {
            throw runtime_error("Ve dang ban co du lieu huy");
        }
    }
    else if (ticket->getStatus() == TicketStatus::CANCELLED)
    {
        if (!Validator::isValidDateTime(ticket->getCancelledAt()) ||
            !Validator::isValidId(ticket->getCancelledBy(), "USR") ||
            !Validator::isValidText(ticket->getCancelReason()) ||
            !DateTime::isBefore(ticket->getCancelledAt(), showtime->getStartAt()) ||
            DateTime::isBefore(ticket->getCancelledAt(), invoice->getCreatedAt()) ||
            fabs(ticket->getRefundAmount() - ticket->getPaidAmount()) > 0.000001)
        {
            throw runtime_error("Du lieu huy ve khong hop le");
        }
    }
    else
    {
        throw runtime_error("Trang thai ve khong hop le");
    }
}

void ReportService::validateReportData(bool requireMovie)
{
    for (int i = 0; i < invoiceRepo.count(); i++)
    {
        Invoice* invoice = invoiceRepo.getAt(i);
        if (invoice == nullptr ||
            !Validator::isValidDateTime(invoice->getCreatedAt()) ||
            !isfinite(invoice->getTotalAmount()) || invoice->getTotalAmount() < 0)
        {
            throw runtime_error("Du lieu hoa don bao cao khong hop le");
        }
        if (invoice->getTicketCount() <= 0)
        {
            throw runtime_error("So luong ve hoa don khong hop le");
        }
        double totalPaid = 0;
        for (int j = 0; j < invoice->getTicketCount(); j++)
        {
            const Ticket* ticket = invoice->getTicketAt(j);
            if (ticket == nullptr ||
                ticketRepo.findById(ticket->getTicketId()) != ticket ||
                ticket->getInvoiceId() != invoice->getInvoiceId() ||
                ticket->getInvoice() != invoice)
            {
                throw runtime_error("Lien ket ve trong hoa don khong hop le");
            }
            if (!isfinite(ticket->getPaidAmount()) || ticket->getPaidAmount() < 0)
            {
                throw runtime_error("Du lieu ve bao cao khong hop le");
            }
            totalPaid += ticket->getPaidAmount();
        }
        if (!isfinite(totalPaid) ||
            fabs(totalPaid - invoice->getTotalAmount()) > 0.00001)
        {
            throw runtime_error("Tong tien hoa don khong khop voi cac ve");
        }
    }
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        validateTicket(ticket);
        Invoice* invoice = ticket->getInvoice();
        int linkedCount = 0;
        for (int j = 0; j < invoice->getTicketCount(); j++)
        {
            if (invoice->getTicketAt(j) == ticket)
            {
                linkedCount++;
            }
        }
        if (linkedCount != 1)
        {
            throw runtime_error("Lien ket ve trong hoa don khong hop le");
        }
        if (requireMovie)
        {
            const Showtime* showtime = ticket->getShowtime();
            const Movie* movie = movieRepo.findById(showtime->getMovieId());
            if (movie == nullptr || showtime->getMovie() != movie)
            {
                throw runtime_error("Suat chieu khong lien ket phim hop le");
            }
        }
    }
}

double ReportService::calculateMovieRevenue(const string& movieId,
                                            const string& from,
                                            const string& to,
                                            bool& hasSoldTicket)
{
    hasSoldTicket = false;
    double revenue = 0;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        const Invoice* invoice = ticket->getInvoice();
        const Showtime* showtime = ticket->getShowtime();
        if (ticket->getStatus() != TicketStatus::SOLD ||
            showtime->getMovieId() != movieId ||
            invoice->getCreatedAt() < from || invoice->getCreatedAt() >= to)
        {
            continue;
        }
        hasSoldTicket = true;
        revenue += ticket->getPaidAmount();
        if (!isfinite(revenue))
        {
            throw runtime_error("Doanh thu phim khong hop le");
        }
    }
    return revenue;
}

bool compareMovieRevenue(const pair<const Movie*, double>& first,
                         const pair<const Movie*, double>& second)
{
    if (first.second != second.second)
    {
        return first.second > second.second;
    }
    return first.first->getMovieId() < second.first->getMovieId();
}

double ReportService::getTotalSales(const string& from,
                                    const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(false);
    validateReportData(false);
    double total = 0;
    for (int i = 0; i < invoiceRepo.count(); i++)
    {
        const Invoice* invoice = invoiceRepo.getAt(i);
        if (invoice->getCreatedAt() >= from && invoice->getCreatedAt() < to)
        {
            total += invoice->getTotalAmount();
            if (!isfinite(total))
            {
                throw runtime_error("Tong tien ban khong hop le");
            }
        }
    }
    return total;
}

double ReportService::getTotalRefund(const string& from,
                                     const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(false);
    validateReportData(false);
    double totalRefund = 0;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket->getStatus() != TicketStatus::CANCELLED ||
            ticket->getCancelledAt() < from || ticket->getCancelledAt() >= to)
        {
            continue;
        }
        totalRefund += ticket->getRefundAmount();
        if (!isfinite(totalRefund))
        {
            throw runtime_error("Tong tien hoan khong hop le");
        }
    }
    return totalRefund;
}

double ReportService::getActualRevenue(const string& from,
                                       const string& to)
{
    double sales = getTotalSales(from, to);
    double refund = getTotalRefund(from, to);
    double revenue = sales - refund;
    if (!isfinite(revenue))
    {
        throw runtime_error("Doanh thu thuc te khong hop le");
    }
    return revenue;
}

int ReportService::getSoldTicketCount(const string& from,
                                      const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(false);
    validateReportData(false);
    int soldCount = 0;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        const Invoice* invoice = ticket->getInvoice();
        if (invoice->getCreatedAt() < from || invoice->getCreatedAt() >= to)
        {
            continue;
        }
        if (soldCount == numeric_limits<int>::max())
        {
            throw runtime_error("So ve ban vuot gioi han");
        }
        soldCount++;
    }
    return soldCount;
}

int ReportService::getCancelledTicketCount(const string& from,
                                           const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(false);
    validateReportData(false);
    int cancelledCount = 0;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket->getStatus() != TicketStatus::CANCELLED ||
            ticket->getCancelledAt() < from || ticket->getCancelledAt() >= to)
        {
            continue;
        }
        if (cancelledCount == numeric_limits<int>::max())
        {
            throw runtime_error("So ve huy vuot gioi han");
        }
        cancelledCount++;
    }
    return cancelledCount;
}

double ReportService::getMovieRevenue(const string& movieId,
                                      const string& from,
                                      const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(true);
    validateReportData(true);
    if (movieRepo.findById(movieId) == nullptr)
    {
        throw invalid_argument("Khong tim thay phim: " + movieId);
    }
    bool hasSoldTicket = false;
    return calculateMovieRevenue(movieId, from, to, hasSoldTicket);
}

int ReportService::getMovieSoldTicketCount(const string& movieId,
                                            const string& from,
                                            const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(true);
    validateReportData(true);
    if (movieRepo.findById(movieId) == nullptr)
    {
        throw invalid_argument("Khong tim thay phim: " + movieId);
    }
    int soldCount = 0;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        const Invoice* invoice = ticket->getInvoice();
        const Showtime* showtime = ticket->getShowtime();
        if (ticket->getStatus() != TicketStatus::SOLD ||
            showtime->getMovieId() != movieId ||
            invoice->getCreatedAt() < from || invoice->getCreatedAt() >= to)
        {
            continue;
        }
        if (soldCount == numeric_limits<int>::max())
        {
            throw runtime_error("So ve ban cua phim vuot gioi han");
        }
        soldCount++;
    }
    return soldCount;
}

vector<const Movie*> ReportService::getTopMovies(const string& from,
                                                const string& to,
                                                int limit)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    if (limit <= 0)
    {
        throw invalid_argument("Gioi han top phim phai duong");
    }
    requireLoadedData(true);
    validateReportData(true);
    vector<pair<const Movie*, double>> ranking;
    for (int i = 0; i < movieRepo.count(); i++)
    {
        const Movie* movie = movieRepo.getAt(i);
        if (movie == nullptr)
        {
            throw runtime_error("Du lieu phim khong hop le");
        }
        bool hasSoldTicket = false;
        double revenue = calculateMovieRevenue(movie->getMovieId(), from, to,
                                               hasSoldTicket);
        if (hasSoldTicket)
        {
            ranking.push_back({movie, revenue});
        }
    }
    sort(ranking.begin(), ranking.end(), compareMovieRevenue);
    vector<const Movie*> result;
    for (int i = 0; i < static_cast<int>(ranking.size()) && i < limit; i++)
    {
        result.push_back(ranking[i].first);
    }
    return result;
}
