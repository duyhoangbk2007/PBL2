#include "SeatService.h"
#include "../utils/DateTime.h"
#include <stdexcept>
using namespace std;

SeatService::SeatService(IRepository<Seat>& seatRepo,
                         IRepository<Showtime>& showtimeRepo,
                         IRepository<Ticket>& ticketRepo,
                         AuthService& authService)
    : seatRepo(seatRepo),
      showtimeRepo(showtimeRepo),
      ticketRepo(ticketRepo),
      authService(authService)
{
}

bool SeatService::isRoomLayoutLocked(const string& roomId)
{
    string now = DateTime::getCurrentDateTime();
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket == nullptr)
        {
            throw runtime_error("Ticket khong hop le");
        }
        const Showtime* showtime = showtimeRepo.findById(ticket->getShowtimeId());
        if (showtime == nullptr || ticket->getShowtime() != showtime)
        {
            throw runtime_error("Lien ket Ticket - Showtime khong hop le");
        }
        if (showtime->getRoomId() == roomId &&
            showtime->getStatus() == ShowtimeStatus::SCHEDULED &&
            DateTime::isBefore(now, showtime->getStartAt()))
        {
            return true;
        }
    }
    return false;
}

bool SeatService::hasSeatTicketHistory(const string& roomId,
                                       const string& seatId)
{
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket == nullptr)
        {
            throw runtime_error("Ticket khong hop le");
        }
        const Showtime* showtime = showtimeRepo.findById(ticket->getShowtimeId());
        if (showtime == nullptr || ticket->getShowtime() != showtime)
        {
            throw runtime_error("Lien ket Ticket - Showtime khong hop le");
        }
        if (showtime->getRoomId() == roomId && ticket->getSeatId() == seatId)
        {
            return true;
        }
    }
    return false;
}

bool SeatService::load()
{
    return seatRepo.load();
}

bool SeatService::save()
{
    return seatRepo.save();
}

bool SeatService::addSeat(Seat* seat)
{
    authService.requirePermission("SEAT_ADD");
    if (!seatRepo.isLoaded() || !showtimeRepo.isLoaded() ||
        !ticketRepo.isLoaded() || seat == nullptr)
    {
        return false;
    }
    if (isRoomLayoutLocked(seat->getRoomId()))
    {
        return false;
    }
    return seatRepo.add(seat);
}

bool SeatService::updateSeat(const Seat& newValues)
{
    authService.requirePermission("SEAT_UPDATE");
    if (!seatRepo.isLoaded() || !showtimeRepo.isLoaded() ||
        !ticketRepo.isLoaded())
    {
        return false;
    }
    if (isRoomLayoutLocked(newValues.getRoomId()))
    {
        return false;
    }
    return seatRepo.update(newValues);
}

bool SeatService::removeSeat(const string& roomId,
                             const string& seatId)
{
    authService.requirePermission("SEAT_DELETE");
    if (!seatRepo.isLoaded() || !showtimeRepo.isLoaded() ||
        !ticketRepo.isLoaded())
    {
        return false;
    }
    if (isRoomLayoutLocked(roomId) || hasSeatTicketHistory(roomId, seatId))
    {
        return false;
    }
    return seatRepo.removeById(roomId + "|" + seatId);
}

const Seat* SeatService::findSeatById(const string& roomId,
                                      const string& seatId)
{
    authService.requirePermission("SEAT_VIEW");
    return seatRepo.findById(roomId + "|" + seatId);
}

const Seat* SeatService::getSeatAt(int index)
{
    authService.requirePermission("SEAT_VIEW");
    return seatRepo.getAt(index);
}

int SeatService::getSeatCount()
{
    authService.requirePermission("SEAT_VIEW");
    return seatRepo.count();
}
