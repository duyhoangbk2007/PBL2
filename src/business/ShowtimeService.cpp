#include "ShowtimeService.h"
#include "../utils/DateTime.h"
#include "../utils/IdGenerator.h"
#include "../utils/Validator.h"
#include <stdexcept>
#include <vector>
using namespace std;

ShowtimeService::ShowtimeService(IRepository<Showtime>& showtimeRepo,
                                 IRepository<Movie>& movieRepo,
                                 IRepository<Ticket>& ticketRepo,
                                 IRepository<Invoice>& invoiceRepo,
                                 AuthService& authService)
    : showtimeRepo(showtimeRepo),
      movieRepo(movieRepo),
      ticketRepo(ticketRepo),
      invoiceRepo(invoiceRepo),
      authService(authService)
{
}

bool ShowtimeService::isValidSchedule(const Showtime& showtime)
{
    const Movie* movie = movieRepo.findById(showtime.getMovieId());
    if (movie == nullptr)
    {
        return false;
    }
    const string& startAt = showtime.getStartAt();
    if (!Validator::isValidDateTime(startAt) ||
        !DateTime::isBefore(DateTime::getCurrentDateTime(), startAt))
    {
        return false;
    }
    string showDate = startAt.substr(0, 10);
    if (showDate < movie->getReleaseDate() ||
        showDate > movie->getEndDate())
    {
        return false;
    }
    string expectedEnd = DateTime::addMinutes(startAt, movie->getDurationMinutes());
    return showtime.getEndAt() == expectedEnd;
}

bool ShowtimeService::hasTicketHistory(const string& showtimeId)
{
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* item = ticketRepo.getAt(i);
        if (item == nullptr)
        {
            throw runtime_error("Du lieu Ticket khong hop le");
        }
        const Showtime* linked = showtimeRepo.findById(item->getShowtimeId());
        if (linked == nullptr || linked != item->getShowtime())
        {
            throw runtime_error("Lien ket Ticket-Showtime khong hop le");
        }
        if (item->getShowtimeId() == showtimeId)
        {
            return true;
        }
    }
    return false;
}

bool ShowtimeService::hasSoldTicket(const string& showtimeId)
{
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* item = ticketRepo.getAt(i);
        if (item == nullptr)
        {
            throw runtime_error("Du lieu Ticket khong hop le");
        }
        const Showtime* linked = showtimeRepo.findById(item->getShowtimeId());
        if (linked == nullptr || linked != item->getShowtime())
        {
            throw runtime_error("Lien ket Ticket-Showtime khong hop le");
        }
        if (item->getStatus() != TicketStatus::SOLD &&
            item->getStatus() != TicketStatus::CANCELLED)
        {
            throw runtime_error("Trang thai Ticket khong hop le");
        }
        if (item->getShowtimeId() == showtimeId &&
            item->getStatus() == TicketStatus::SOLD)
        {
            return true;
        }
    }
    return false;
}

bool ShowtimeService::hasInvoiceHistory(const string& showtimeId)
{
    for (int i = 0; i < invoiceRepo.count(); i++)
    {
        const Invoice* item = invoiceRepo.getAt(i);
        if (item == nullptr)
        {
            throw runtime_error("Du lieu Invoice khong hop le");
        }
        const Showtime* linked = showtimeRepo.findById(item->getShowtimeId());
        if (linked == nullptr || linked != item->getShowtime())
        {
            throw runtime_error("Lien ket Invoice-Showtime khong hop le");
        }
        if (item->getShowtimeId() == showtimeId)
        {
            return true;
        }
    }
    return false;
}

bool ShowtimeService::load()
{
    return showtimeRepo.load();
}

bool ShowtimeService::save()
{
    return showtimeRepo.save();
}

bool ShowtimeService::addShowtime(Showtime* showtime)
{
    authService.requirePermission("SHOWTIME_ADD");
    if (!showtimeRepo.isLoaded() || !movieRepo.isLoaded() ||
        showtime == nullptr)
    {
        return false;
    }
    if (showtime->getStatus() != ShowtimeStatus::SCHEDULED ||
        !isValidSchedule(*showtime))
    {
        return false;
    }
    vector<string> existingIds;
    for (int i = 0; i < showtimeRepo.count(); i++)
    {
        const Showtime* current = showtimeRepo.getAt(i);
        if (current == nullptr)
        {
            return false;
        }
        existingIds.push_back(current->getShowtimeId());
    }
    string showtimeId = IdGenerator::generateNextId("SHW", existingIds);
    Showtime* newShowtime = new Showtime(showtimeId,
                                         showtime->getMovieId(),
                                         showtime->getRoomId(),
                                         showtime->getStartAt(),
                                         showtime->getEndAt(),
                                         showtime->getStatus());
    try
    {
        if (!showtimeRepo.add(newShowtime))
        {
            delete newShowtime;
            return false;
        }
    }
    catch (...)
    {
        delete newShowtime;
        throw;
    }
    return true;
}

bool ShowtimeService::updateShowtime(const Showtime& newValues)
{
    authService.requirePermission("SHOWTIME_UPDATE");
    if (!showtimeRepo.isLoaded() || !movieRepo.isLoaded() ||
        !ticketRepo.isLoaded())
    {
        return false;
    }
    const Showtime* current = showtimeRepo.findById(newValues.getShowtimeId());
    if (current == nullptr ||
        current->getStatus() != ShowtimeStatus::SCHEDULED ||
        newValues.getStatus() != ShowtimeStatus::SCHEDULED)
    {
        return false;
    }
    if (!DateTime::isBefore(DateTime::getCurrentDateTime(), current->getStartAt()) ||
        hasTicketHistory(current->getShowtimeId()) ||
        !isValidSchedule(newValues))
    {
        return false;
    }
    return showtimeRepo.update(newValues);
}

bool ShowtimeService::cancelShowtime(const string& showtimeId)
{
    authService.requirePermission("SHOWTIME_CANCEL");
    if (!showtimeRepo.isLoaded() || !ticketRepo.isLoaded())
    {
        return false;
    }
    const Showtime* current = showtimeRepo.findById(showtimeId);
    if (current == nullptr || current->getStatus() != ShowtimeStatus::SCHEDULED)
    {
        return false;
    }
    if (!DateTime::isBefore(DateTime::getCurrentDateTime(), current->getStartAt()) ||
        hasSoldTicket(showtimeId))
    {
        return false;
    }
    Showtime newValues(current->getShowtimeId(),
                       current->getMovieId(),
                       current->getRoomId(),
                       current->getStartAt(),
                       current->getEndAt(),
                       ShowtimeStatus::CANCELLED);
    return showtimeRepo.update(newValues);
}

bool ShowtimeService::removeShowtime(const string& showtimeId)
{
    authService.requirePermission("SHOWTIME_DELETE");
    if (!showtimeRepo.isLoaded() || !ticketRepo.isLoaded() ||
        !invoiceRepo.isLoaded())
    {
        return false;
    }
    if (showtimeRepo.findById(showtimeId) == nullptr ||
        hasTicketHistory(showtimeId) || hasInvoiceHistory(showtimeId))
    {
        return false;
    }
    return showtimeRepo.removeById(showtimeId);
}

const Showtime* ShowtimeService::findShowtimeById(const string& showtimeId)
{
    authService.requirePermission("SHOWTIME_VIEW");
    return showtimeRepo.findById(showtimeId);
}

const Showtime* ShowtimeService::getShowtimeAt(int index)
{
    authService.requirePermission("SHOWTIME_VIEW");
    return showtimeRepo.getAt(index);
}

int ShowtimeService::getShowtimeCount()
{
    authService.requirePermission("SHOWTIME_VIEW");
    return showtimeRepo.count();
}
