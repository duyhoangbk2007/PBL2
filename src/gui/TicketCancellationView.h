#pragma once

#include <QWidget>

class AuthService;
class BookingService;
class InvoiceService;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

class TicketCancellationView : public QWidget
{
public:
    explicit TicketCancellationView(BookingService& booking, InvoiceService& invoices, AuthService& auth);
    void refresh();

private:
    void lookup();

    AuthService& auth;
    InvoiceService& invoices;
    QLineEdit* query;
    QPlainTextEdit* reason;
    QPushButton* submit;
    QLabel* status;
    QLabel* invoiceInfo;
};
