#pragma once
#include <QWidget>
#include <array>
class AuthService;
class ReportService;
class QLabel;
class QBoxLayout;
class QGridLayout;
class QComboBox;
class QTableWidget;
class QTimer;
namespace HistoryUi { class Dates; }

class ReportView : public QWidget
{
public:
    explicit ReportView(ReportService& service, AuthService& auth);
    void refresh();
private:
    void resizeEvent(QResizeEvent* event) override;
    void load();
    void display();
    AuthService& auth;
    ReportService& service;
    HistoryUi::Dates* dates;
    QLabel* status;
    std::array<QLabel*, 5> metrics;
    QTableWidget *daily, *movies;
    QTimer* timer;
    QGridLayout* cards;
    QBoxLayout* charts;
};
