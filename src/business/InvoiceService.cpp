#include "InvoiceService.h"
#include "../utils/DateTime.h"
#include "../utils/Validator.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
using namespace std;

InvoiceService::InvoiceService(IRepository<Invoice>& invoiceRepo,
                               IRepository<Ticket>& ticketRepo,
                               AuthService& authService)
    : invoiceRepo(invoiceRepo),
      ticketRepo(ticketRepo),
      authService(authService)
{
}

const User& InvoiceService::requireViewPermission() const
{
    if (authService.hasPermission("INVOICE_VIEW_ALL"))
    {
        return authService.requirePermission("INVOICE_VIEW_ALL");
    }
    return authService.requirePermission("INVOICE_VIEW_OWN");
}

bool InvoiceService::canViewInvoice(const Invoice* invoice) const
{
    const User* user = authService.getCurrentUser();
    if (invoice == nullptr || user == nullptr)
    {
        return false;
    }
    if (authService.hasPermission("INVOICE_VIEW_ALL"))
    {
        return true;
    }
    return authService.hasPermission("INVOICE_VIEW_OWN") &&
           invoice->getStaffId() == user->getUserId();
}

Invoice* InvoiceService::findAccessibleInvoice(const string& invoiceId)
{
    requireViewPermission();
    if (!invoiceRepo.isLoaded())
    {
        throw runtime_error("Chua nap du lieu hoa don");
    }
    Invoice* invoice = invoiceRepo.findById(invoiceId);
    if (invoice == nullptr)
    {
        return nullptr;
    }
    if (!canViewInvoice(invoice))
    {
        throw runtime_error("Khong duoc xem hoa don cua nhan vien khac");
    }
    return invoice;
}

Invoice* InvoiceService::requireInvoice(const string& invoiceId)
{
    Invoice* invoice = findAccessibleInvoice(invoiceId);
    if (invoice == nullptr)
    {
        throw invalid_argument("Khong tim thay hoa don: " + invoiceId);
    }
    return invoice;
}

vector<const Ticket*> InvoiceService::getValidTickets(Invoice* invoice)
{
    if (!ticketRepo.isLoaded())
    {
        throw runtime_error("Chua nap du lieu ve");
    }
    vector<const Ticket*> tickets;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket == nullptr)
        {
            throw runtime_error("Du lieu ve khong nhat quan");
        }
        if (ticket->getInvoiceId() == invoice->getInvoiceId())
        {
            tickets.push_back(ticket);
        }
    }
    if (tickets.empty() || invoice->getTicketCount() != static_cast<int>(tickets.size()))
    {
        throw runtime_error("Hoa don khong co ve hoac lien ket ve khong nhat quan");
    }
    double paidTotal = 0;
    for (const Ticket* ticket : tickets)
    {
        if (ticket->getInvoice() != invoice ||
            ticket->getInvoiceId() != invoice->getInvoiceId() ||
            ticket->getShowtimeId() != invoice->getShowtimeId() ||
            !isfinite(ticket->getPaidAmount()) || ticket->getPaidAmount() < 0 ||
            !isfinite(ticket->getRefundAmount()) || ticket->getRefundAmount() < 0)
        {
            throw runtime_error("Du lieu ve khong nhat quan");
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
            throw runtime_error("Ve khong nam trong danh sach cua hoa don");
        }
        if (ticket->getStatus() == TicketStatus::SOLD)
        {
            if (ticket->getRefundAmount() != 0)
            {
                throw runtime_error("Ve dang ban co tien hoan");
            }
        }
        else if (ticket->getStatus() == TicketStatus::CANCELLED)
        {
            if (fabs(ticket->getRefundAmount() - ticket->getPaidAmount()) > 0.000001)
            {
                throw runtime_error("Tien hoan ve khong nhat quan");
            }
        }
        else
        {
            throw runtime_error("Trang thai ve khong hop le");
        }
        paidTotal += ticket->getPaidAmount();
    }
    if (!isfinite(invoice->getTotalAmount()) || invoice->getTotalAmount() < 0 ||
        !isfinite(paidTotal) ||
        fabs(paidTotal - invoice->getTotalAmount()) > 0.00001)
    {
        throw runtime_error("Tong tien hoa don khong khop voi cac ve");
    }
    return tickets;
}

double InvoiceService::calculateRefundAmount(Invoice* invoice)
{
    vector<const Ticket*> tickets = getValidTickets(invoice);
    double refund = 0;
    for (const Ticket* ticket : tickets)
    {
        if (ticket->getStatus() == TicketStatus::CANCELLED)
        {
            refund += ticket->getRefundAmount();
        }
    }
    if (!isfinite(refund) || refund > invoice->getTotalAmount() + 0.00001)
    {
        throw runtime_error("Tong tien hoan vuot tien hoa don");
    }
    return refund;
}

const Invoice* InvoiceService::findInvoiceById(const string& invoiceId)
{
    return findAccessibleInvoice(invoiceId);
}

vector<const Ticket*> InvoiceService::getInvoiceTickets(const string& invoiceId)
{
    Invoice* invoice = requireInvoice(invoiceId);
    return getValidTickets(invoice);
}

bool compareInvoices(const Invoice* first, const Invoice* second)
{
    if (first->getCreatedAt() != second->getCreatedAt())
    {
        return first->getCreatedAt() > second->getCreatedAt();
    }
    return first->getInvoiceId() < second->getInvoiceId();
}

vector<const Invoice*> InvoiceService::getInvoiceHistory(const string& from,
                                                        const string& to,
                                                        const string& staffId,
                                                        const string& memberId)
{
    const User& user = requireViewPermission();
    if (!invoiceRepo.isLoaded())
    {
        throw runtime_error("Chua nap du lieu hoa don");
    }
    if (!Validator::isValidDateTime(from) ||
        !Validator::isValidDateTime(to) ||
        !DateTime::isBefore(from, to))
    {
        throw invalid_argument("Khoang thoi gian khong hop le");
    }
    if (!authService.hasPermission("INVOICE_VIEW_ALL"))
    {
        string todayStart = DateTime::getCurrentDateTime().substr(0, 10) + "T00:00:00";
        string tomorrowStart = DateTime::addMinutes(todayStart, 24 * 60);
        if (from < todayStart || to > tomorrowStart)
        {
            throw invalid_argument("Chi duoc liet ke hoa don trong ngay hien tai");
        }
        if (!staffId.empty() && staffId != user.getUserId())
        {
            throw runtime_error("Khong duoc loc hoa don cua nhan vien khac");
        }
    }
    vector<const Invoice*> result;
    for (int i = 0; i < invoiceRepo.count(); i++)
    {
        const Invoice* invoice = invoiceRepo.getAt(i);
        if (invoice == nullptr || !Validator::isValidDateTime(invoice->getCreatedAt()))
        {
            throw runtime_error("Du lieu hoa don khong nhat quan");
        }
        if (invoice->getCreatedAt() < from || invoice->getCreatedAt() >= to ||
            !canViewInvoice(invoice) ||
            (!staffId.empty() && invoice->getStaffId() != staffId) ||
            (!memberId.empty() && invoice->getMemberId() != memberId))
        {
            continue;
        }
        result.push_back(invoice);
    }
    sort(result.begin(), result.end(), compareInvoices);
    return result;
}

InvoiceStatus InvoiceService::getInvoiceStatus(const string& invoiceId)
{
    Invoice* invoice = requireInvoice(invoiceId);
    vector<const Ticket*> tickets = getValidTickets(invoice);
    int soldCount = 0;
    int cancelledCount = 0;
    for (const Ticket* ticket : tickets)
    {
        if (ticket->getStatus() == TicketStatus::SOLD)
        {
            soldCount++;
        }
        else
        {
            cancelledCount++;
        }
    }
    if (cancelledCount == 0)
    {
        return InvoiceStatus::ACTIVE;
    }
    if (soldCount == 0)
    {
        return InvoiceStatus::CANCELLED;
    }
    return InvoiceStatus::PARTIALLY_CANCELLED;
}

double InvoiceService::getRefundAmount(const string& invoiceId)
{
    Invoice* invoice = requireInvoice(invoiceId);
    return calculateRefundAmount(invoice);
}

double InvoiceService::getRemainingAmount(const string& invoiceId)
{
    Invoice* invoice = requireInvoice(invoiceId);
    double refund = calculateRefundAmount(invoice);
    double remaining = invoice->getTotalAmount() - refund;
    if (!isfinite(remaining) || remaining < -0.00001)
    {
        throw runtime_error("Tien con lai cua hoa don khong hop le");
    }
    if (remaining < 0)
    {
        remaining = 0;
    }
    return remaining;
}
