#include "Member.h"
#include "Invoice.h"
using namespace std;

Member::Member(const string& memberId,
			   const string& fullName,
			   const string& phone,
			   int points)
	: memberId(memberId),
	  fullName(fullName),
	  phone(phone),
	  points(points)
{}

const string& Member::getMemberId() const {
	return this->memberId;
}
const string& Member::getFullName() const {
	return this->fullName;
}
const string& Member::getPhone() const {
	return this->phone;
}
int Member::getPoints() const {
	return this->points;
}
int Member::getInvoiceCount() const {
	return this->invoices.nodeCount();
}
Invoice* Member::getInvoiceAt(int index) {
	ListNode<Invoice*>* node = this->invoices.getAt(index);
	return node == nullptr ? nullptr : node->data;
}

bool Member::linkInvoice(Invoice* invoice)
{
    if (invoice == nullptr || invoice->getMemberId().empty() ||
        invoice->getMemberId() != memberId ||
        (invoice->member != nullptr && invoice->member != this))
    {
        return false;
    }
    for (int i = 0; i < invoices.nodeCount(); i++)
    {
        Invoice* current = invoices.getAt(i)->data;
        if (current == invoice)
        {
            return invoice->member == this;
        }
        if (current->getInvoiceId() == invoice->getInvoiceId())
        {
            return false;
        }
    }
    if (invoice->member == this)
    {
        return false;
    }
    invoices.pushBack(invoice);
    invoice->member = this;
    return true;
}

void Member::setFullName(const string& fullName) {
	this->fullName = fullName;
}
void Member::setPhone(const string& phone) {
	this->phone = phone;
}
void Member::setPoints(const int& points) {
	this->points = points;
}
bool Member::unlinkInvoice(Invoice* invoice)
{
    if (invoice == nullptr || invoice->member != this)
    {
        return false;
    }
    for (int i = 0; i < invoices.nodeCount(); i++)
    {
        ListNode<Invoice*>* node = invoices.getAt(i);
        if (node != nullptr && node->data == invoice)
        {
            invoices.erase(i);
            invoice->member = nullptr;
            return true;
        }
    }
    return false;
}