#ifndef SHOWTIME_SERVICE_H
#define SHOWTIME_SERVICE_H

#include <string>
#include "../data_access/IRepository.h"
#include "../models/Showtime.h"
#include "../models/Movie.h"
#include "../models/Ticket.h"
#include "../models/Invoice.h"
#include "AuthService.h"

class ShowtimeService
{
private:
    IRepository<Showtime>& showtimeRepo;
    IRepository<Movie>& movieRepo;
    IRepository<Ticket>& ticketRepo;
    IRepository<Invoice>& invoiceRepo;
    AuthService& authService;

    bool isValidSchedule(const Showtime& showtime);
    bool hasTicketHistory(const std::string& showtimeId);
    bool hasSoldTicket(const std::string& showtimeId);
    bool hasInvoiceHistory(const std::string& showtimeId);

public:
    ShowtimeService(IRepository<Showtime>& showtimeRepo,
                    IRepository<Movie>& movieRepo,
                    IRepository<Ticket>& ticketRepo,
                    IRepository<Invoice>& invoiceRepo,
                    AuthService& authService);
    bool load();
    bool save();
    bool addShowtime(Showtime* showtime);
    bool updateShowtime(const Showtime& newValues);
    bool cancelShowtime(const std::string& showtimeId);
    bool removeShowtime(const std::string& showtimeId);
    const Showtime* findShowtimeById(const std::string& showtimeId);
    const Showtime* getShowtimeAt(int index);
    int getShowtimeCount();
};

#endif
