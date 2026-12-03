#include "User.h"
#include "Invoice.h"
using namespace std;

User::User(const string& userId,
           const string& username,
           const string& password,
           const string& fullName,
           UserRole role,
           bool active)
    : userId(userId),
      username(username),
      password(password),
      fullName(fullName),
      role(role),
      active(active)
{}

const string& User::getUserId() const {
    return this->userId;
}

const string& User::getUsername() const {
    return this->username;
}

const string& User::getPassword() const {
    return this->password;
}

const string& User::getFullName() const {
    return this->fullName;
}

UserRole User::getRole() const {
    return this->role;
}

bool User::isActive() const {
    return this->active;
}

int User::getInvoiceCount() const {
    return this->invoices.nodeCount();
}

Invoice* User::getInvoiceAt(int index) {
    ListNode<Invoice*>* node = this->invoices.getAt(index);
    return node == nullptr ? nullptr : node->data;
}

bool User::linkInvoice(Invoice* invoice)
{
    if (invoice == nullptr || invoice->getStaffId() != userId ||
        (invoice->seller != nullptr && invoice->seller != this))
    {
        return false;
    }
    for (int i = 0; i < invoices.nodeCount(); i++)
    {
        Invoice* current = invoices.getAt(i)->data;
        if (current == invoice)
        {
            return invoice->seller == this;
        }
        if (current->getInvoiceId() == invoice->getInvoiceId())
        {
            return false;
        }
    }
    if (invoice->seller == this)
    {
        return false;
    }
    invoices.pushBack(invoice);
    invoice->seller = this;
    return true;
}

void User::setUsername(const string& username) {
    this->username = username;
}

void User::setPassword(const string& password) {
    this->password = password;
}

void User::setFullName(const string& fullName) {
    this->fullName = fullName;
}

void User::setActive(bool active) {
    this->active = active;
}
bool User::unlinkInvoice(Invoice* invoice)
{
    if (invoice == nullptr || invoice->seller != this)
    {
        return false;
    }
    for (int i = 0; i < invoices.nodeCount(); i++)
    {
        ListNode<Invoice*>* node = invoices.getAt(i);
        if (node != nullptr && node->data == invoice)
        {
            invoices.erase(i);
            invoice->seller = nullptr;
            return true;
        }
    }
    return false;
}