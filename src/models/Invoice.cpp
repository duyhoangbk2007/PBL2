#include "Invoice.h"
#include "Member.h"
#include "Showtime.h"
#include "Ticket.h"
#include "User.h"
using namespace std;

Invoice::Invoice(const string& invoiceId,
                 const string& showtimeId,
                 const string& staffId,
                 const string& memberId,
                 const string& createdAt,
                 double totalAmount)
    : invoiceId(invoiceId),
      showtimeId(showtimeId),
      staffId(staffId),
      memberId(memberId),
      createdAt(createdAt),
      totalAmount(totalAmount)
{}

const string& Invoice::getInvoiceId() const {
    return this->invoiceId;
}

const string& Invoice::getShowtimeId() const {
    return this->showtimeId;
}

const string& Invoice::getStaffId() const {
    return this->staffId;
}

const string& Invoice::getMemberId() const {
    return this->memberId;
}

const string& Invoice::getCreatedAt() const {
    return this->createdAt;
}

double Invoice::getTotalAmount() const {
    return this->totalAmount;
}

const Showtime* Invoice::getShowtime() const {
    return this->showtime;
}

const User* Invoice::getSeller() const {
    return this->seller;
}

const Member* Invoice::getMember() const {
    return this->member;
}

bool Invoice::linkShowtime(Showtime* showtime) {
    if (showtime == nullptr)
        return false;

    if (showtime->getShowtimeId() != this->showtimeId)
        return false;

    if (this->showtime != nullptr && this->showtime != showtime)
        return false;

    this->showtime = showtime;
    return true;
}

bool Invoice::linkSeller(User* seller)
{
    if (seller == nullptr)
    {
        return false;
    }
    return seller->linkInvoice(this);
}

bool Invoice::linkMember(Member* member)
{
    if (member == nullptr)
    {
        return memberId.empty() && this->member == nullptr;
    }
    return member->linkInvoice(this);
}

bool Invoice::linkTicket(Ticket* ticket)
{
    if (ticket == nullptr || ticket->getInvoiceId() != invoiceId ||
        ticket->getShowtimeId() != showtimeId ||
        (ticket->invoice != nullptr && ticket->invoice != this))
    {
        return false;
    }
    for (int i = 0; i < tickets.nodeCount(); i++)
    {
        Ticket* current = tickets.getAt(i)->data;
        if (current == ticket)
        {
            return ticket->invoice == this;
        }
        if (current->getTicketId() == ticket->getTicketId())
        {
            return false;
        }
    }
    if (ticket->invoice == this)
    {
        return false;
    }
    tickets.pushBack(ticket);
    ticket->invoice = this;
    return true;
}
bool Invoice::unlinkTicket(Ticket* ticket)
{
    if (ticket == nullptr || ticket->invoice != this)
    {
        return false;
    }
    for (int i = 0; i < tickets.nodeCount(); i++)
    {
        ListNode<Ticket*>* node = tickets.getAt(i);
        if (node != nullptr && node->data == ticket)
        {
            tickets.erase(i);
            ticket->invoice = nullptr;
            return true;
        }
    }
    return false;
}

void Invoice::unlinkReferences()
{
    while (tickets.nodeCount() > 0)
    {
        Ticket* ticket = tickets.getAt(0)->data;
        if (!unlinkTicket(ticket))
        {
            tickets.popFront();
        }
    }
    if (seller != nullptr && !seller->unlinkInvoice(this))
    {
        seller = nullptr;
    }
    if (member != nullptr && !member->unlinkInvoice(this))
    {
        member = nullptr;
    }
    showtime = nullptr;
}

int Invoice::getTicketCount() const {
    return this->tickets.nodeCount();
}

Ticket* Invoice::getTicketAt(int index) {
    ListNode<Ticket*>* node = this->tickets.getAt(index);
    return node == nullptr ? nullptr : node->data;
}
