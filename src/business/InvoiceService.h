#ifndef INVOICE_SERVICE_H
#define INVOICE_SERVICE_H

#include <string>
#include <vector>
#include "../data_access/IRepository.h"
#include "../models/Invoice.h"
#include "../models/Ticket.h"
#include "AuthService.h"

enum class InvoiceStatus
{
    ACTIVE,
    PARTIALLY_CANCELLED,
    CANCELLED
};

class InvoiceService
{
private:
    IRepository<Invoice>& invoiceRepo;
    IRepository<Ticket>& ticketRepo;
    AuthService& authService;

    const User& requireViewPermission() const;
    bool canViewInvoice(const Invoice* invoice) const;
    Invoice* findAccessibleInvoice(const std::string& invoiceId);
    Invoice* requireInvoice(const std::string& invoiceId);
    std::vector<const Ticket*> getValidTickets(Invoice* invoice);
    double calculateRefundAmount(Invoice* invoice);

public:
    InvoiceService(IRepository<Invoice>& invoiceRepo,
                   IRepository<Ticket>& ticketRepo,
                   AuthService& authService);

    const Invoice* findInvoiceById(const std::string& invoiceId);
    std::vector<const Ticket*> getInvoiceTickets(const std::string& invoiceId);
    std::vector<const Invoice*> getInvoiceHistory(const std::string& from,
                                                  const std::string& to,
                                                  const std::string& staffId = "",
                                                  const std::string& memberId = "");
    InvoiceStatus getInvoiceStatus(const std::string& invoiceId);
    double getRefundAmount(const std::string& invoiceId);
    double getRemainingAmount(const std::string& invoiceId);
};

#endif
