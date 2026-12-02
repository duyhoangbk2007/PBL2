#ifndef BOOKING_SERVICE_H
#define BOOKING_SERVICE_H

#include <string>
#include <vector>

#include "../data_access/IRepository.h"

#include "../models/Showtime.h"
#include "../models/Seat.h"
#include "../models/Ticket.h"
#include "../models/Invoice.h"
#include "../models/Member.h"

#include "PricingService.h"
#include "AuthService.h"

struct BookingItem
{
    std::string seatId;
    TicketType ticketType;
};

struct BookingSummary
{
    std::vector<double> ticketPrices;
    double totalAmount = 0;
    int earnedPoints = 0;
};

struct CancellationSummary
{
    const Ticket* ticket = nullptr;
    bool canCancel = false;
    double refundAmount = 0;
    int revokedPoints = 0;
};

class BookingService
{
private:
    struct TicketCalculation
    {
        double basePrice;
        double discountAmount;
        double paidAmount;
        int pointsEarned;
    };

    IRepository<Showtime>& showtimeRepo;
    IRepository<Seat>& seatRepo;
    IRepository<Ticket>& ticketRepo;
    IRepository<Invoice>& invoiceRepo;
    IRepository<Member>& memberRepo;

    PricingService& pricingService;
    AuthService& authService;

    bool isSeatSold(const std::string& showtimeId, const std::string& seatId);

    bool calculateBookingDetails(const std::string& showtimeId,
                                 const std::vector<BookingItem>& items,
                                 const std::string& memberId,
                                 BookingSummary& summary,
                                 std::vector<TicketCalculation>& details);

    void rollbackBooking(const std::vector<std::string>& ticketIds,
                         int addedCount,
                         const std::string& invoiceId);

    bool canCancelTicket(Ticket* ticket, const std::string& cancelledAt,
                         bool& validData);

public:
    BookingService(IRepository<Showtime>& showtimeRepo,
                   IRepository<Seat>& seatRepo,
                   IRepository<Ticket>& ticketRepo,
                   IRepository<Invoice>& invoiceRepo,
                   IRepository<Member>& memberRepo,
                   PricingService& pricingService,
                   AuthService& authService);

    std::vector<const Seat*> getAvailableSeats(const std::string& showtimeId);

    bool calculateBooking(const std::string& showtimeId,
                          const std::vector<BookingItem>& items,
                          const std::string& memberId,
                          BookingSummary& summary);

    bool createBooking(const std::string& showtimeId,
                       const std::vector<BookingItem>& items,
                       const std::string& memberId,
                       bool ageConfirmed,
                       bool paymentConfirmed,
                       std::string& invoiceId);

    bool cancelTicket(const std::string& ticketId,
                      const std::string& reason,
                      bool refundConfirmed);

    bool previewCancellation(const std::string& ticketId,
                             CancellationSummary& summary);
};

#endif
