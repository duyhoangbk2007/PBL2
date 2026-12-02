#include "BookingService.h"

#include "../models/User.h"
#include "../models/Room.h"

#include "../utils/DateTime.h"
#include "../utils/IdGenerator.h"
#include "../utils/Validator.h"

#include <cmath>
#include <limits>
#include <stdexcept>

using namespace std;

BookingService::BookingService(IRepository<Showtime>& showtimeRepo,
                               IRepository<Seat>& seatRepo,
                               IRepository<Ticket>& ticketRepo,
                               IRepository<Invoice>& invoiceRepo,
                               IRepository<Member>& memberRepo,
                               PricingService& pricingService,
                               AuthService& authService)
    : showtimeRepo(showtimeRepo),
      seatRepo(seatRepo),
      ticketRepo(ticketRepo),
      invoiceRepo(invoiceRepo),
      memberRepo(memberRepo),
      pricingService(pricingService),
      authService(authService)
{
}

bool BookingService::isSeatSold(const string& showtimeId, const string& seatId)
{
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);

        if (ticket == nullptr)
        {
            throw runtime_error("Du lieu Ticket khong nhat quan");
        }
        if (ticket->getShowtimeId() == showtimeId &&
            ticket->getSeatId() == seatId &&
            ticket->getStatus() == TicketStatus::SOLD)
        {
            return true;
        }
    }
    return false;
}

bool BookingService::calculateBookingDetails(const string& showtimeId,
                                             const vector<BookingItem>& items,
                                             const string& memberId,
                                             BookingSummary& summary,
                                             vector<TicketCalculation>& details)
{
    summary = BookingSummary{};
    details.clear();

    if (!showtimeRepo.isLoaded() ||
        !seatRepo.isLoaded() ||
        !ticketRepo.isLoaded() ||
        !memberRepo.isLoaded())
    {
        return false;
    }

    Showtime* showtime = showtimeRepo.findById(showtimeId);

    if (showtime == nullptr ||
        showtime->getStatus() != ShowtimeStatus::SCHEDULED ||
        !DateTime::isBefore(DateTime::getCurrentDateTime(), showtime->getStartAt()))
    {
        return false;
    }

    Room* room = showtime->getRoom();

    if (room == nullptr ||
        !room->isActive() ||
        items.empty())
    {
        return false;
    }

    bool isMember = !memberId.empty();

    if (isMember &&
        memberRepo.findById(memberId) == nullptr)
    {
        return false;
    }

    BookingSummary calculated;
    vector<TicketCalculation> calculatedDetails;

    for (int i = 0; i < static_cast<int>(items.size()); i++)
    {
        const BookingItem& item = items[i];

        Seat* seat = seatRepo.findById(showtime->getRoomId() + "|" + item.seatId);

        if (seat == nullptr ||
            isSeatSold(showtimeId, item.seatId))
        {
            return false;
        }

        for (int j = 0; j < i; j++)
        {
            if (items[j].seatId == item.seatId)
            {
                return false;
            }
        }

        if (item.ticketType != TicketType::REGULAR &&
            item.ticketType != TicketType::STUDENT)
        {
            return false;
        }

        double basePrice = pricingService.getBasePrice(seat->getSeatType());

        double discount = pricingService.calculateDiscount(basePrice, item.ticketType, isMember);

        double paidAmount = pricingService.calculatePaidAmount(basePrice, discount);

        if (!isfinite(calculated.totalAmount + paidAmount))
        {
            return false;
        }

        int points = pricingService.calculatePoints(paidAmount, isMember);

        if (points > numeric_limits<int>::max() - calculated.earnedPoints)
        {
            return false;
        }

        calculated.ticketPrices.push_back(paidAmount);
        calculated.totalAmount += paidAmount;
        calculated.earnedPoints += points;

        calculatedDetails.push_back({basePrice, discount, paidAmount, points});
    }

    summary = calculated;
    details = calculatedDetails;

    return true;
}

void BookingService::rollbackBooking(const vector<string>& ticketIds,
                                     int addedCount,
                                     const string& invoiceId)
{
    for (int i = addedCount - 1; i >= 0; i--)
    {
        if (!ticketRepo.removeById(ticketIds[i]))
        {
            throw runtime_error("Khong the rollback Ticket trong RAM: " + ticketIds[i]);
        }
    }

    if (!invoiceRepo.removeById(invoiceId))
    {
        throw runtime_error("Khong the rollback Invoice trong RAM: " + invoiceId);
    }
}

vector<const Seat*> BookingService::getAvailableSeats(const string& showtimeId)
{
    authService.requirePermission("TICKET_SELL");

    vector<const Seat*> result;

    if (!showtimeRepo.isLoaded() ||
        !seatRepo.isLoaded() ||
        !ticketRepo.isLoaded())
    {
        return result;
    }

    Showtime* showtime = showtimeRepo.findById(showtimeId);

    if (showtime == nullptr ||
        showtime->getStatus() != ShowtimeStatus::SCHEDULED ||
        !DateTime::isBefore(DateTime::getCurrentDateTime(), showtime->getStartAt()))
    {
        return result;
    }

    Room* room = showtime->getRoom();

    if (room == nullptr || !room->isActive())
    {
        return result;
    }

    for (int i = 0; i < room->getSeatCount(); i++)
    {
        Seat* seat = room->getSeatAt(i);

        if (seat != nullptr &&
            !isSeatSold(showtimeId, seat->getSeatId()))
        {
            result.push_back(seat);
        }
    }

    return result;
}

bool BookingService::calculateBooking(const string& showtimeId,
                                      const vector<BookingItem>& items,
                                      const string& memberId,
                                      BookingSummary& summary)
{
    authService.requirePermission("TICKET_SELL");
    vector<TicketCalculation> details;
    return calculateBookingDetails(showtimeId, items, memberId, summary, details);
}

bool BookingService::createBooking(const string& showtimeId,
                                   const vector<BookingItem>& items,
                                   const string& memberId,
                                   bool ageConfirmed,
                                   bool paymentConfirmed,
                                   string& invoiceId)
{
    invoiceId = "";

    const User& staff = authService.requirePermission("TICKET_SELL");

    if (!ageConfirmed ||
        !paymentConfirmed ||
        !invoiceRepo.isLoaded())
    {
        return false;
    }

    BookingSummary summary;
    vector<TicketCalculation> details;

    if (!calculateBookingDetails(showtimeId, items, memberId, summary, details))
    {
        return false;
    }

    Member* member = nullptr;

    if (!memberId.empty())
    {
        member = memberRepo.findById(memberId);
    }

    if (member != nullptr &&
        summary.earnedPoints >
        numeric_limits<int>::max() - member->getPoints())
    {
        return false;
    }

    vector<string> invoiceIds;

    for (int i = 0; i < invoiceRepo.count(); i++)
    {
        const Invoice* invoice = invoiceRepo.getAt(i);

        if (invoice == nullptr)
        {
            throw runtime_error("Du lieu Invoice khong nhat quan");
        }

        invoiceIds.push_back(invoice->getInvoiceId());
    }

    string newInvoiceId = IdGenerator::generateNextId("INV", invoiceIds);

    vector<string> ticketIds;

    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);

        if (ticket == nullptr)
        {
            throw runtime_error("Du lieu Ticket khong nhat quan");
        }

        ticketIds.push_back(ticket->getTicketId());
    }

    vector<string> newTicketIds;

    for (int i = 0; i < static_cast<int>(items.size()); i++)
    {
        string id = IdGenerator::generateNextId("TKT", ticketIds);

        newTicketIds.push_back(id);
        ticketIds.push_back(id);
    }

    string createdAt = DateTime::getCurrentDateTime();

    Showtime* showtime = showtimeRepo.findById(showtimeId);

    if (showtime == nullptr ||
        !DateTime::isBefore(createdAt, showtime->getStartAt()))
    {
        return false;
    }

    Invoice* invoice = new Invoice(newInvoiceId, showtimeId, staff.getUserId(),
                                   memberId, createdAt, summary.totalAmount);

    try
    {
        if (!invoiceRepo.add(invoice))
        {
            delete invoice;
            return false;
        }
    }
    catch (...)
    {
        delete invoice;
        throw;
    }

    int addedCount = 0;

    for (int i = 0; i < static_cast<int>(items.size()); i++)
    {
        const TicketCalculation& price = details[i];
        bool added = false;
        try
        {
            Ticket* ticket = new Ticket(newTicketIds[i], newInvoiceId, showtimeId,
                                        items[i].seatId, items[i].ticketType,
                                        price.basePrice, price.discountAmount,
                                        price.paidAmount, price.pointsEarned,
                                        TicketStatus::SOLD, "", "", "", 0);
            try
            {
                added = ticketRepo.add(ticket);
            }
            catch (...)
            {
                delete ticket;
                throw;
            }
            if (!added)
            {
                delete ticket;
            }
        }
        catch (...)
        {
            rollbackBooking(newTicketIds, addedCount, newInvoiceId);
            throw;
        }
        if (!added)
        {
            rollbackBooking(newTicketIds, addedCount, newInvoiceId);
            return false;
        }
        addedCount++;
    }

    if (member != nullptr)
    {
        member->setPoints(member->getPoints() + summary.earnedPoints);
    }

    invoiceId = newInvoiceId;

    return true;
}

bool BookingService::canCancelTicket(Ticket* ticket, const string& cancelledAt,
                                     bool& validData)
{
    validData = false;
    if (ticket == nullptr)
    {
        return false;
    }
    Invoice* invoice = ticket->getInvoice();
    const Showtime* showtime = ticket->getShowtime();

    if (invoice == nullptr ||
        showtime == nullptr ||
        ticket->getSeat() == nullptr ||
        invoiceRepo.findById(ticket->getInvoiceId()) != invoice ||
        showtimeRepo.findById(ticket->getShowtimeId()) != showtime ||
        invoice->getShowtimeId() != ticket->getShowtimeId())
    {
        return false;
    }

    bool linked = false;

    for (int i = 0; i < invoice->getTicketCount(); i++)
    {
        if (invoice->getTicketAt(i) == ticket)
        {
            linked = true;
            break;
        }
    }

    if (!linked)
    {
        return false;
    }

    Member* member = nullptr;

    if (!invoice->getMemberId().empty())
    {
        member = memberRepo.findById(invoice->getMemberId());

        if (member == nullptr || invoice->getMember() != member)
        {
            return false;
        }
    }
    else if (invoice->getMember() != nullptr)
    {
        return false;
    }

    validData = true;
    if (ticket->getStatus() != TicketStatus::SOLD ||
        !DateTime::isBefore(cancelledAt, showtime->getStartAt()) ||
        DateTime::isBefore(cancelledAt, invoice->getCreatedAt()) ||
        (member != nullptr && member->getPoints() < ticket->getPointsEarned()))
    {
        return false;
    }

    return true;
}

bool BookingService::cancelTicket(const string& ticketId,
                                  const string& reason,
                                  bool refundConfirmed)
{
    const User& user = authService.requirePermission("TICKET_CANCEL");

    if (!showtimeRepo.isLoaded() ||
        !seatRepo.isLoaded() ||
        !ticketRepo.isLoaded() ||
        !invoiceRepo.isLoaded() ||
        !memberRepo.isLoaded())
    {
        return false;
    }

    if (!refundConfirmed ||
        !Validator::isValidText(reason))
    {
        return false;
    }

    Ticket* ticket = ticketRepo.findById(ticketId);
    if (ticket == nullptr || ticket->getStatus() != TicketStatus::SOLD)
    {
        return false;
    }
    string cancelledAt = DateTime::getCurrentDateTime();
    bool validData = false;
    if (!canCancelTicket(ticket, cancelledAt, validData))
    {
        return false;
    }

    Invoice* invoice = ticket->getInvoice();
    Member* member = nullptr;
    if (!invoice->getMemberId().empty())
    {
        member = memberRepo.findById(invoice->getMemberId());
    }

    Ticket cancelled(
        ticket->getTicketId(),
        ticket->getInvoiceId(),
        ticket->getShowtimeId(),
        ticket->getSeatId(),
        ticket->getTicketType(),
        ticket->getBasePrice(),
        ticket->getDiscountAmount(),
        ticket->getPaidAmount(),
        ticket->getPointsEarned(),
        TicketStatus::CANCELLED,
        cancelledAt,
        user.getUserId(),
        reason,
        ticket->getPaidAmount()
    );

    if (!ticketRepo.update(cancelled))
    {
        return false;
    }

    if (member != nullptr)
    {
        member->setPoints(member->getPoints() - ticket->getPointsEarned());
    }

    return true;
}

bool BookingService::previewCancellation(const string& ticketId,
                                         CancellationSummary& summary)
{
    summary = CancellationSummary{};
    authService.requirePermission("TICKET_CANCEL");

    if (!showtimeRepo.isLoaded() ||
        !seatRepo.isLoaded() ||
        !ticketRepo.isLoaded() ||
        !invoiceRepo.isLoaded() ||
        !memberRepo.isLoaded())
    {
        return false;
    }

    Ticket* ticket = ticketRepo.findById(ticketId);
    if (ticket == nullptr)
    {
        return false;
    }

    bool validData = false;
    bool eligible = canCancelTicket(ticket, DateTime::getCurrentDateTime(), validData);
    if (!validData)
    {
        return false;
    }
    summary.ticket = ticket;
    summary.canCancel = eligible;
    if (eligible)
    {
        summary.refundAmount = ticket->getPaidAmount();
        summary.revokedPoints = ticket->getPointsEarned();
    }
    return true;
}
