
#pragma once

#include "../business/AuthService.h"
#include "../business/MovieService.h"
#include "../business/RoomService.h"
#include "../business/SeatService.h"
#include "../business/ShowtimeService.h"
#include "../business/StaffService.h"
#include "../business/MemberService.h"
#include "../business/PricingService.h"

#include "../business/BookingService.h"
#include "../business/InvoiceService.h"
#include "../business/ReportService.h"
#include "../data_access/UserRepository.h"
#include "../data_access/RolePermissionRepository.h"
#include "../data_access/MovieRepository.h"
#include "../data_access/RoomRepository.h"
#include "../data_access/SeatRepository.h"
#include "../data_access/ShowtimeRepository.h"
#include "../data_access/MemberRepository.h"
#include "../data_access/PricingRepository.h"
#include "../data_access/InvoiceRepository.h"
#include "../data_access/TicketRepository.h"

#include <QString>
#include <functional>

class ApplicationContext
{
private:
    UserRepository users;
    RolePermissionRepository permissions;

    MovieRepository movieRepo;
    RoomRepository roomRepo;
    SeatRepository seatRepo;
    ShowtimeRepository showtimeRepo;
    MemberRepository memberRepo;
    PricingRepository pricingRepo;

    InvoiceRepository invoiceRepo;
    TicketRepository ticketRepo;
    bool loadAttempted = false; //Đánh dấu đã từng thực hiện nạp dữ liệu hay chưa
    bool savingBlocked = false; //Đánh dấu việc lưu dữ liệu có bị chặn không.
    std::function<void()> writeBlockedHandler; //Lưu hàm xử lý được gọi khi việc lưu bị chặn.

public:
    explicit ApplicationContext(const QString& dataDirectory);

    QString load();
    // Empty on success; otherwise describes the file that blocked saving.
    QString saveAll();
    void blockSaving();
    bool isSavingBlocked() const;
    void setWriteBlockedHandler(std::function<void()> handler);

    AuthService auth;
    MovieService movies;
    RoomService rooms;
    SeatService seats;
    ShowtimeService showtimes;
    StaffService staff;
    MemberService members;
    PricingService pricing;

    BookingService booking;
    InvoiceService invoices;
    ReportService reports;

    QString pricingError;
    QString memberError;
    QString catalogError;
    QString transactionError;
};
