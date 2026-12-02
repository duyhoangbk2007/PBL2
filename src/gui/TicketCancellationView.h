#pragma once

#include <QWidget>

class AuthService;
class BookingService;
class ApplicationContext;
class InvoiceService;
class QCheckBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

class TicketCancellationView : public QWidget
{
public:
    explicit TicketCancellationView(BookingService& booking, InvoiceService& invoices, AuthService& auth,
                                    ApplicationContext* context = nullptr);
    void refresh();

private:
    void lookup();
    void updateSubmit();
    void cancel();

    AuthService& auth;
    BookingService& booking;
    InvoiceService& invoices;
    ApplicationContext* context;
    QLineEdit* query;
    QPlainTextEdit* reason;
    QPushButton* submit;
    QLabel* status;
    QLabel* invoiceInfo;
    QCheckBox* refunded;
    QString previewedTicketId;
    bool canCancel = false;
    bool inProgress = false;
    bool locallyBlocked = false;
};
