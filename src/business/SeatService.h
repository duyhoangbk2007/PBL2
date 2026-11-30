#ifndef SEAT_SERVICE_H
#define SEAT_SERVICE_H

#include <string>
#include "../data_access/IRepository.h"
#include "../models/Seat.h"
#include "../models/Showtime.h"
#include "../models/Ticket.h"
#include "AuthService.h"

class SeatService
{
private:
    IRepository<Seat>& seatRepo;
    IRepository<Showtime>& showtimeRepo;
    IRepository<Ticket>& ticketRepo;
    AuthService& authService;

    bool isRoomLayoutLocked(const std::string& roomId);
    bool hasSeatTicketHistory(const std::string& roomId,
                              const std::string& seatId);

public:
    SeatService(IRepository<Seat>& seatRepo,
                IRepository<Showtime>& showtimeRepo,
                IRepository<Ticket>& ticketRepo,
                AuthService& authService);

    bool load();
    bool save();
    bool addSeat(Seat* seat);
    bool updateSeat(const Seat& newValues);
    bool removeSeat(const std::string& roomId,
                    const std::string& seatId);
    const Seat* findSeatById(const std::string& roomId,
                             const std::string& seatId);
    const Seat* getSeatAt(int index);
    int getSeatCount();
};

#endif
