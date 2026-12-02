#pragma once
#include "SalesHistoryAdapter.h"
#include <QWidget>
class AuthService;
class InvoiceService;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
namespace HistoryUi { class Dates; }

class InvoiceHistoryView : public QWidget
{
public:
    explicit InvoiceHistoryView(InvoiceService& service, AuthService& auth);
    void refresh();
private:
    void search();
    void detail();
    AuthService& auth;
    InvoiceService& service;
    HistoryUi::Dates* dates;
    QLineEdit *code, *staff, *movie, *show;
    QTableWidget* invoices;
    QPushButton* details;
    QLabel* status;
    SalesHistory::InvoiceResult result;
};
