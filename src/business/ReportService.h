#ifndef REPORT_SERVICE_H
#define REPORT_SERVICE_H

#include <string>
#include <vector>
#include "../data_access/IRepository.h"
#include "../models/Invoice.h"
#include "../models/Ticket.h"
#include "../models/Movie.h"
#include "../models/Showtime.h"
#include "AuthService.h"

class ReportService
{
private:
    IRepository<Invoice>& invoiceRepo;
    IRepository<Ticket>& ticketRepo;
    IRepository<Movie>& movieRepo;
    IRepository<Showtime>& showtimeRepo;
    AuthService& authService;

    void validateRange(const std::string& from,
                       const std::string& to) const;
    void requireLoadedData(bool requireMovie);
    void validateTicket(const Ticket* ticket);
    void validateReportData(bool requireMovie);
    double calculateMovieRevenue(const std::string& movieId,
                                 const std::string& from,
                                 const std::string& to,
                                 bool& hasSoldTicket);

public:
    ReportService(IRepository<Invoice>& invoiceRepo,
                  IRepository<Ticket>& ticketRepo,
                  IRepository<Movie>& movieRepo,
                  IRepository<Showtime>& showtimeRepo,
                  AuthService& authService);

    double getTotalSales(const std::string& from,
                         const std::string& to); //Tổng tiền bán theo hóa đơn
    double getTotalRefund(const std::string& from,
                          const std::string& to);
    double getActualRevenue(const std::string& from,
                            const std::string& to); //	Doanh thu thực tế
    int getSoldTicketCount(const std::string& from,
                           const std::string& to);
    int getCancelledTicketCount(const std::string& from,
                                const std::string& to);
    double getMovieRevenue(const std::string& movieId,
                           const std::string& from,
                           const std::string& to);
    int getMovieSoldTicketCount(const std::string& movieId,
                                const std::string& from,
                                const std::string& to);
    std::vector<const Movie*> getTopMovies(const std::string& from,
                                          const std::string& to,
                                          int limit);
};

#endif
