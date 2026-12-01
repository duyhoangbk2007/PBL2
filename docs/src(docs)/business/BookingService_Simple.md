# BookingService_Simple

> **Trạng thái: CHỐT MARKDOWN.**
>
> Cơ sở: `BookingService.md` trên nhánh `refactor/hoang-backend`, các Repository, Model, `AuthService`, `PricingService` và quy tắc nghiệp vụ hiện tại.
>
> Phiên bản Simple đã được tích hợp vào `BookingService.h/.cpp`, biên dịch C++17 và kiểm thử ngày 01/12/2026. [BookingService.md](BookingService.md) là tài liệu phiên bản cũ để tham chiếu, không mô tả code chính thức hiện tại.

## 1. Tổng quan

`BookingService` thuộc tầng Business Logic, chịu trách nhiệm xử lý nghiệp vụ bán vé và hủy vé tại quầy.

Service cung cấp bốn chức năng:

- Lấy danh sách ghế còn trống của một suất chiếu.
- Kiểm tra danh sách ghế được chọn và tính tiền.
- Tạo hóa đơn, tạo vé và cộng điểm thành viên.
- Hủy vé, ghi nhận hoàn tiền và thu hồi điểm.

Phiên bản Simple chỉ thao tác dữ liệu trong RAM thông qua Repository.

**Việc lưu dữ liệu xuống TXT được thực hiện khi thoát chương trình, không nằm trong BookingService.**

### Quy tắc nghiệp vụ

**Bán vé:**

- Suất chiếu phải ở trạng thái `SCHEDULED`, chưa bắt đầu.
- Phòng chiếu phải hoạt động.
- Ghế phải thuộc phòng chiếu của suất chiếu.
- Ghế chưa có Ticket `SOLD` trong suất chiếu đó.
- Không được chọn trùng ghế trong cùng giao dịch.
- Một Invoice chứa ít nhất một Ticket, tất cả thuộc cùng Showtime.
- Loại vé là `REGULAR` hoặc `STUDENT`.
- Giá vé, giảm giá, tiền thực trả và điểm được tính qua `PricingService`.
- Có thể gắn Member vào Invoice.
- Phải xác nhận độ tuổi và đã thu tiền.
- Khi tạo đủ Invoice và Ticket trong RAM, trả về thành công.

**Hủy vé:**

- Yêu cầu Permission `TICKET_CANCEL`.
- Chỉ hủy Ticket `SOLD` trước giờ bắt đầu suất chiếu.
- Phải xác nhận hoàn tiền và cung cấp lý do hợp lệ.
- Hoàn toàn bộ `paidAmount`.
- Thu hồi đúng `pointsEarned` của Ticket.
- Không xóa Ticket hoặc Invoice.
- Không thay đổi `Invoice::totalAmount`.
- Ticket `CANCELLED` không còn chiếm ghế.

### Giới hạn của phiên bản Simple

- `createBooking()` rollback Invoice và các Ticket đã thêm trong RAM nếu thêm Ticket thất bại.
- Nếu rollback RAM thất bại, hàm ném lỗi rõ ràng; dữ liệu RAM có thể không nhất quán.
- Không bảo đảm tính nguyên tử giữa các file TXT.
- Không lưu TXT ngay sau khi bán hoặc hủy vé.
- Dữ liệu chưa lưu có thể mất nếu chương trình đóng bất thường.
- `cancelTicket()` không có rollback giao dịch; không lưu TXT ngay sau thao tác.

Đây là những giới hạn được chấp nhận khi lựa chọn phiên bản tối giản. Phiên bản này không đáp ứng đầy đủ yêu cầu giao dịch nguyên tử của `business_rules.md`.

### File liên quan

- `src/business/BookingService.h`
- `src/business/BookingService.cpp`
- `src/business/PricingService.h`
- `src/business/AuthService.h`
- `src/data_access/IRepository.h`
- `src/data_access/TicketRepository.h`
- `src/data_access/InvoiceRepository.h`
- `src/models/Showtime.h`
- `src/models/Seat.h`
- `src/models/Ticket.h`
- `src/models/Invoice.h`
- `src/models/Member.h`
- `src/utils/DateTime.h`
- `src/utils/IdGenerator.h`
- `src/utils/Validator.h`

## 2. Kiến trúc

```text
GUI
 |
 v
BookingService --------> AuthService
 |
 +---------------------> PricingService
 |
 +----> IRepository<Showtime> <-- ShowtimeRepository
 |
 +----> IRepository<Seat>     <-- SeatRepository
 |
 +----> IRepository<Ticket>   <-- TicketRepository
 |
 +----> IRepository<Invoice>  <-- InvoiceRepository
 |
 +----> IRepository<Member>   <-- MemberRepository
```

### 2.1. Dependency Inversion Principle

`BookingService` phụ thuộc vào `IRepository<T>` thay vì phụ thuộc trực tiếp vào các Repository cụ thể.

Các Repository chịu trách nhiệm quản lý dữ liệu, kiểm tra hợp lệ và liên kết đối tượng.

### 2.2. Dependency Injection

Các dependency được truyền vào constructor bằng tham chiếu.

Service không tự tạo, không sở hữu và không giải phóng Repository.

### 2.3. Permission-only

| Hàm | Permission |
|---|---|
| `getAvailableSeats()` | `TICKET_SELL` |
| `calculateBooking()` | `TICKET_SELL` |
| `createBooking()` | `TICKET_SELL` |
| `cancelTicket()` | `TICKET_CANCEL` |

Các thao tác tính giá còn chịu kiểm tra `PRICING_VIEW` thông qua `PricingService`.

Không sử dụng `requireAdmin()` hoặc kiểm tra role trực tiếp.

### 2.4. Quản lý bộ nhớ

- Repository sở hữu Model sau khi `add()` thành công.
- Nếu `add()` trả `false`, caller vẫn sở hữu đối tượng và phải giải phóng.
- Con trỏ trả về từ `findById()` hoặc `getAt()` là con trỏ mượn.
- Không gọi `delete` đối với Model đã được Repository nhận sở hữu.

Các Repository hiện tại chỉ nhận quyền sở hữu sau khi `add()` thành công. Service giải phóng con trỏ mới tạo nếu `add()` trả `false` hoặc ném exception; exception được ném lại cho caller.

### 2.5. Cơ chế lưu dữ liệu

**Bán vé:**

```text
Kiem tra nghiep vu
        |
        v
Tinh gia va sinh ID
        |
        v
Them Invoice vao RAM
        |
        v
Them tung Ticket vao RAM
        |
        +-- Them that bai --> Rollback Ticket theo thu tu nguoc
        |                         |
        |                         v
        |                    Xoa Invoice; kiem tra ket qua
        |                         |
        |                         v
        |                    Tra false / nem loi
        v
Them du Ticket
        |
        v
Cong tong diem Member neu co
        |
        v
Thanh cong
```

**Hủy vé:**

```text
Kiem tra nghiep vu
        |
        v
TicketRepository.update()
        |
        v
Tru diem Member (neu co)
        |
        v
Thanh cong
```

**Thoát chương trình:**

```text
Yeu cau thoat
        |
        v
Luu cac Repository xuong TXT
        |
        v
Kiem tra ket qua luu
        |
        v
Dong chuong trinh
```

`BookingService` không trực tiếp gọi `save()`.

Việc lưu TXT khi thoát thuộc trách nhiệm của tầng quản lý ứng dụng và cần được triển khai riêng.

## 3. Thuộc tính và API

### 3.1. Struct

| Struct | Thuộc tính | Ý nghĩa |
|---|---|---|
| BookingItem | seatId | Mã ghế được chọn |
| BookingItem | ticketType | Loại vé |
| BookingSummary | ticketPrices | Giá thực trả từng vé |
| BookingSummary | totalAmount | Tổng tiền |
| BookingSummary | earnedPoints | Tổng điểm |
| TicketCalculation | basePrice | Giá gốc |
| TicketCalculation | discountAmount | Tiền giảm |
| TicketCalculation | paidAmount | Tiền thực trả |
| TicketCalculation | pointsEarned | Điểm của vé |

`TicketCalculation` là struct private, lưu kết quả tính giá chi tiết của từng Ticket.

### 3.2. Thuộc tính

| Thuộc tính | Trách nhiệm |
|---|---|
| showtimeRepo | Tra cứu suất chiếu |
| seatRepo | Tra cứu ghế |
| ticketRepo | Tra cứu và quản lý vé |
| invoiceRepo | Quản lý hóa đơn |
| memberRepo | Tra cứu và cập nhật thành viên |
| pricingService | Tính giá và điểm |
| authService | Kiểm tra Permission |

Không còn `storageFailed`.

### 3.3. Hàm private

| Hàm | Trách nhiệm |
|---|---|
| isSeatSold | Kiểm tra ghế đã bán |
| calculateBookingDetails | Kiểm tra và tính giá dùng chung |
| rollbackBooking | Xóa các Ticket đã thêm theo thứ tự ngược, rồi xóa Invoice trong RAM |

Không còn `saveBookingData()`.

### 3.4. Hàm public

| Hàm | Kết quả |
|---|---|
| getAvailableSeats | `vector<const Seat*>` |
| calculateBooking | `bool` |
| createBooking | `bool` |
| cancelTicket | `bool` |

Giữ nguyên bốn hàm public và các tham số của bản đầy đủ.

## 4. Mã nguồn đề xuất

### 4.1. BookingService.h

```cpp
#ifndef BOOKING_SERVICE_H
#define BOOKING_SERVICE_H

#include <string>
#include <vector>

#include "../data_access/IRepository.h"

#include "../models/Showtime.h"
#include "../models/Seat.h"
#include "../models/Ticket.h"
#include "../models/Invoice.h"
#include "../models/Member.h"

#include "PricingService.h"
#include "AuthService.h"

struct BookingItem
{
    std::string seatId;
    TicketType ticketType;
};

struct BookingSummary
{
    std::vector<double> ticketPrices;
    double totalAmount = 0;
    int earnedPoints = 0;
};

class BookingService
{
private:
    struct TicketCalculation
    {
        double basePrice;
        double discountAmount;
        double paidAmount;
        int pointsEarned;
    };

    IRepository<Showtime>& showtimeRepo;
    IRepository<Seat>& seatRepo;
    IRepository<Ticket>& ticketRepo;
    IRepository<Invoice>& invoiceRepo;
    IRepository<Member>& memberRepo;

    PricingService& pricingService;
    AuthService& authService;

    bool isSeatSold(const std::string& showtimeId, const std::string& seatId);

    bool calculateBookingDetails(const std::string& showtimeId,
                                 const std::vector<BookingItem>& items,
                                 const std::string& memberId,
                                 BookingSummary& summary,
                                 std::vector<TicketCalculation>& details);

    void rollbackBooking(const std::vector<std::string>& ticketIds,
                         int addedCount,
                         const std::string& invoiceId);

public:
    BookingService(IRepository<Showtime>& showtimeRepo,
                   IRepository<Seat>& seatRepo,
                   IRepository<Ticket>& ticketRepo,
                   IRepository<Invoice>& invoiceRepo,
                   IRepository<Member>& memberRepo,
                   PricingService& pricingService,
                   AuthService& authService);

    std::vector<const Seat*> getAvailableSeats(const std::string& showtimeId);

    bool calculateBooking(const std::string& showtimeId,
                          const std::vector<BookingItem>& items,
                          const std::string& memberId,
                          BookingSummary& summary);

    bool createBooking(const std::string& showtimeId,
                       const std::vector<BookingItem>& items,
                       const std::string& memberId,
                       bool ageConfirmed,
                       bool paymentConfirmed,
                       std::string& invoiceId);

    bool cancelTicket(const std::string& ticketId,
                      const std::string& reason,
                      bool refundConfirmed);
};

#endif
```

### 4.2. BookingService.cpp

```cpp
#include "BookingService.h"

#include "../models/User.h"
#include "../models/Room.h"

#include "../utils/DateTime.h"
#include "../utils/IdGenerator.h"
#include "../utils/Validator.h"

#include <cmath>
#include <limits>
#include <stdexcept>

using namespace std;

BookingService::BookingService(IRepository<Showtime>& showtimeRepo,
                               IRepository<Seat>& seatRepo,
                               IRepository<Ticket>& ticketRepo,
                               IRepository<Invoice>& invoiceRepo,
                               IRepository<Member>& memberRepo,
                               PricingService& pricingService,
                               AuthService& authService)
    : showtimeRepo(showtimeRepo),
      seatRepo(seatRepo),
      ticketRepo(ticketRepo),
      invoiceRepo(invoiceRepo),
      memberRepo(memberRepo),
      pricingService(pricingService),
      authService(authService)
{
}

bool BookingService::isSeatSold(const string& showtimeId, const string& seatId)
{
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);

        if (ticket == nullptr)
        {
            throw runtime_error("Du lieu Ticket khong nhat quan");
        }
        if (ticket->getShowtimeId() == showtimeId &&
            ticket->getSeatId() == seatId &&
            ticket->getStatus() == TicketStatus::SOLD)
        {
            return true;
        }
    }
    return false;
}

bool BookingService::calculateBookingDetails(const string& showtimeId,
                                             const vector<BookingItem>& items,
                                             const string& memberId,
                                             BookingSummary& summary,
                                             vector<TicketCalculation>& details)
{
    summary = BookingSummary{};
    details.clear();

    if (!showtimeRepo.isLoaded() ||
        !seatRepo.isLoaded() ||
        !ticketRepo.isLoaded() ||
        !memberRepo.isLoaded())
    {
        return false;
    }

    Showtime* showtime = showtimeRepo.findById(showtimeId);

    if (showtime == nullptr ||
        showtime->getStatus() != ShowtimeStatus::SCHEDULED ||
        !DateTime::isBefore(DateTime::getCurrentDateTime(), showtime->getStartAt()))
    {
        return false;
    }

    Room* room = showtime->getRoom();

    if (room == nullptr ||
        !room->isActive() ||
        items.empty())
    {
        return false;
    }

    bool isMember = !memberId.empty();

    if (isMember &&
        memberRepo.findById(memberId) == nullptr)
    {
        return false;
    }

    BookingSummary calculated;
    vector<TicketCalculation> calculatedDetails;

    for (int i = 0; i < static_cast<int>(items.size()); i++)
    {
        const BookingItem& item = items[i];

        Seat* seat = seatRepo.findById(showtime->getRoomId() + "|" + item.seatId);

        if (seat == nullptr ||
            isSeatSold(showtimeId, item.seatId))
        {
            return false;
        }

        for (int j = 0; j < i; j++)
        {
            if (items[j].seatId == item.seatId)
            {
                return false;
            }
        }

        if (item.ticketType != TicketType::REGULAR &&
            item.ticketType != TicketType::STUDENT)
        {
            return false;
        }

        double basePrice = pricingService.getBasePrice(seat->getSeatType());

        double discount = pricingService.calculateDiscount(basePrice, item.ticketType, isMember);

        double paidAmount = pricingService.calculatePaidAmount(basePrice, discount);

        if (!isfinite(calculated.totalAmount + paidAmount))
        {
            return false;
        }

        int points = pricingService.calculatePoints(paidAmount, isMember);

        if (points > numeric_limits<int>::max() - calculated.earnedPoints)
        {
            return false;
        }

        calculated.ticketPrices.push_back(paidAmount);
        calculated.totalAmount += paidAmount;
        calculated.earnedPoints += points;

        calculatedDetails.push_back({basePrice, discount, paidAmount, points});
    }

    summary = calculated;
    details = calculatedDetails;

    return true;
}

void BookingService::rollbackBooking(const vector<string>& ticketIds,
                                     int addedCount,
                                     const string& invoiceId)
{
    for (int i = addedCount - 1; i >= 0; i--)
    {
        if (!ticketRepo.removeById(ticketIds[i]))
        {
            throw runtime_error("Khong the rollback Ticket trong RAM: " + ticketIds[i]);
        }
    }

    if (!invoiceRepo.removeById(invoiceId))
    {
        throw runtime_error("Khong the rollback Invoice trong RAM: " + invoiceId);
    }
}

vector<const Seat*> BookingService::getAvailableSeats(const string& showtimeId)
{
    authService.requirePermission("TICKET_SELL");

    vector<const Seat*> result;

    if (!showtimeRepo.isLoaded() ||
        !seatRepo.isLoaded() ||
        !ticketRepo.isLoaded())
    {
        return result;
    }

    Showtime* showtime = showtimeRepo.findById(showtimeId);

    if (showtime == nullptr ||
        showtime->getStatus() != ShowtimeStatus::SCHEDULED ||
        !DateTime::isBefore(DateTime::getCurrentDateTime(), showtime->getStartAt()))
    {
        return result;
    }

    Room* room = showtime->getRoom();

    if (room == nullptr || !room->isActive())
    {
        return result;
    }

    for (int i = 0; i < room->getSeatCount(); i++)
    {
        Seat* seat = room->getSeatAt(i);

        if (seat != nullptr &&
            !isSeatSold(showtimeId, seat->getSeatId()))
        {
            result.push_back(seat);
        }
    }

    return result;
}

bool BookingService::calculateBooking(const string& showtimeId,
                                      const vector<BookingItem>& items,
                                      const string& memberId,
                                      BookingSummary& summary)
{
    authService.requirePermission("TICKET_SELL");
    vector<TicketCalculation> details;
    return calculateBookingDetails(showtimeId, items, memberId, summary, details);
}

bool BookingService::createBooking(const string& showtimeId,
                                   const vector<BookingItem>& items,
                                   const string& memberId,
                                   bool ageConfirmed,
                                   bool paymentConfirmed,
                                   string& invoiceId)
{
    invoiceId = "";

    const User& staff = authService.requirePermission("TICKET_SELL");

    if (!ageConfirmed ||
        !paymentConfirmed ||
        !invoiceRepo.isLoaded())
    {
        return false;
    }

    BookingSummary summary;
    vector<TicketCalculation> details;

    if (!calculateBookingDetails(showtimeId, items, memberId, summary, details))
    {
        return false;
    }

    Member* member = nullptr;

    if (!memberId.empty())
    {
        member = memberRepo.findById(memberId);
    }

    if (member != nullptr &&
        summary.earnedPoints >
        numeric_limits<int>::max() - member->getPoints())
    {
        return false;
    }

    vector<string> invoiceIds;

    for (int i = 0; i < invoiceRepo.count(); i++)
    {
        const Invoice* invoice = invoiceRepo.getAt(i);

        if (invoice == nullptr)
        {
            throw runtime_error("Du lieu Invoice khong nhat quan");
        }

        invoiceIds.push_back(invoice->getInvoiceId());
    }

    string newInvoiceId = IdGenerator::generateNextId("INV", invoiceIds);

    vector<string> ticketIds;

    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);

        if (ticket == nullptr)
        {
            throw runtime_error("Du lieu Ticket khong nhat quan");
        }

        ticketIds.push_back(ticket->getTicketId());
    }

    vector<string> newTicketIds;

    for (int i = 0; i < static_cast<int>(items.size()); i++)
    {
        string id = IdGenerator::generateNextId("TKT", ticketIds);

        newTicketIds.push_back(id);
        ticketIds.push_back(id);
    }

    string createdAt = DateTime::getCurrentDateTime();

    Showtime* showtime = showtimeRepo.findById(showtimeId);

    if (showtime == nullptr ||
        !DateTime::isBefore(createdAt, showtime->getStartAt()))
    {
        return false;
    }

    Invoice* invoice = new Invoice(newInvoiceId, showtimeId, staff.getUserId(),
                                   memberId, createdAt, summary.totalAmount);

    try
    {
        if (!invoiceRepo.add(invoice))
        {
            delete invoice;
            return false;
        }
    }
    catch (...)
    {
        delete invoice;
        throw;
    }

    int addedCount = 0;

    for (int i = 0; i < static_cast<int>(items.size()); i++)
    {
        const TicketCalculation& price = details[i];
        bool added = false;
        try
        {
            Ticket* ticket = new Ticket(newTicketIds[i], newInvoiceId, showtimeId,
                                        items[i].seatId, items[i].ticketType,
                                        price.basePrice, price.discountAmount,
                                        price.paidAmount, price.pointsEarned,
                                        TicketStatus::SOLD, "", "", "", 0);
            try
            {
                added = ticketRepo.add(ticket);
            }
            catch (...)
            {
                delete ticket;
                throw;
            }
            if (!added)
            {
                delete ticket;
            }
        }
        catch (...)
        {
            rollbackBooking(newTicketIds, addedCount, newInvoiceId);
            throw;
        }
        if (!added)
        {
            rollbackBooking(newTicketIds, addedCount, newInvoiceId);
            return false;
        }
        addedCount++;
    }

    if (member != nullptr)
    {
        member->setPoints(member->getPoints() + summary.earnedPoints);
    }

    invoiceId = newInvoiceId;

    return true;
}

bool BookingService::cancelTicket(const string& ticketId,
                                  const string& reason,
                                  bool refundConfirmed)
{
    const User& user = authService.requirePermission("TICKET_CANCEL");

    if (!showtimeRepo.isLoaded() ||
        !seatRepo.isLoaded() ||
        !ticketRepo.isLoaded() ||
        !invoiceRepo.isLoaded() ||
        !memberRepo.isLoaded())
    {
        return false;
    }

    if (!refundConfirmed ||
        !Validator::isValidText(reason))
    {
        return false;
    }

    Ticket* ticket = ticketRepo.findById(ticketId);

    if (ticket == nullptr ||
        ticket->getStatus() != TicketStatus::SOLD)
    {
        return false;
    }

    Invoice* invoice = ticket->getInvoice();
    const Showtime* showtime = ticket->getShowtime();

    if (invoice == nullptr ||
        showtime == nullptr ||
        ticket->getSeat() == nullptr ||
        invoiceRepo.findById(ticket->getInvoiceId()) != invoice ||
        showtimeRepo.findById(ticket->getShowtimeId()) != showtime ||
        invoice->getShowtimeId() != ticket->getShowtimeId())
    {
        return false;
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
        return false;
    }

    string cancelledAt = DateTime::getCurrentDateTime();

    if (!DateTime::isBefore(cancelledAt, showtime->getStartAt()) ||
        DateTime::isBefore(cancelledAt, invoice->getCreatedAt()))
    {
        return false;
    }

    Member* member = nullptr;

    if (!invoice->getMemberId().empty())
    {
        member = memberRepo.findById(invoice->getMemberId());

        if (member == nullptr ||
            invoice->getMember() != member ||
            member->getPoints() < ticket->getPointsEarned())
        {
            return false;
        }
    }
    else if (invoice->getMember() != nullptr)
    {
        return false;
    }

    Ticket cancelled(
        ticket->getTicketId(),
        ticket->getInvoiceId(),
        ticket->getShowtimeId(),
        ticket->getSeatId(),
        ticket->getTicketType(),
        ticket->getBasePrice(),
        ticket->getDiscountAmount(),
        ticket->getPaidAmount(),
        ticket->getPointsEarned(),
        TicketStatus::CANCELLED,
        cancelledAt,
        user.getUserId(),
        reason,
        ticket->getPaidAmount()
    );

    if (!ticketRepo.update(cancelled))
    {
        return false;
    }

    if (member != nullptr)
    {
        member->setPoints(member->getPoints() - ticket->getPointsEarned());
    }

    return true;
}
```

**Lưu ý về mã nguồn:** `createBooking()` rollback RAM nếu thêm Ticket thất bại; không rollback TXT và không gọi `save()`. `InvoiceRepository::add()` và `TicketRepository::add()` chỉ nhận quyền sở hữu con trỏ khi thêm thành công. Service giải phóng con trỏ chưa được nhận khi `add()` trả `false` hoặc ném exception, rồi rollback các đối tượng đã thêm. Nếu `removeById()` trả `false`, `rollbackBooking()` ném `runtime_error` kèm loại đối tượng và ID. Nếu `removeById()` ném exception, exception được truyền lên nguyên trạng, không bảo đảm chứa ID hoặc bước rollback thất bại. Trong cả hai trường hợp, không được coi rollback đã thành công; nếu lỗi xảy ra giữa chừng, dữ liệu RAM có thể chưa được khôi phục hoàn toàn. Bài test hiện tại đã kiểm tra nhánh `TicketRepository.add()` trả `false` ở vé thứ hai; các nhánh ném exception và rollback thất bại chưa được kiểm chứng.

## 5. Giải thích chi tiết các hàm

### 5.1. Constructor

**Tổng quan**

Khởi tạo `BookingService` bằng bảy dependency.

**Luồng hoạt động**

```text
Nhan 7 dependency
        |
        v
Khoi tao cac thuoc tinh tham chieu
        |
        v
Ket thuc
```

**Giải thích**

Danh sách khởi tạo sau dấu `:` gắn thuộc tính tham chiếu với đối tượng được truyền vào.

Ví dụ:

```cpp
: showtimeRepo(showtimeRepo),
  seatRepo(seatRepo)
```

Tên bên trái là thuộc tính của lớp; tên trong ngoặc là tham số constructor.

Service không tạo bản sao Repository và không quản lý vòng đời dependency.

### 5.2. isSeatSold()

**Tổng quan**

Kiểm tra một ghế có Ticket `SOLD` trong suất chiếu hay không.

**Tham số**

- `showtimeId`: mã suất chiếu.
- `seatId`: mã ghế.

**Kết quả**

- `true`: ghế đã bán.
- `false`: ghế chưa có Ticket `SOLD`.

**Luồng hoạt động**

```text
Duyet TicketRepository
        |
        v
Kiem tra showtimeId va seatId
        |
        v
Trang thai SOLD?
    /         \
  Co          Khong
  |             |
 true        Tiep tuc
                |
                v
          Het danh sach
                |
               false
```

**Giải thích**

Hàm duyệt từng Ticket bằng `getAt()`.

Nếu Ticket có cùng suất chiếu, cùng ghế và trạng thái `SOLD`, hàm trả `true`.

Ticket `CANCELLED` không chiếm ghế nên không được tính là đã bán.

### 5.3. calculateBookingDetails()

**Tổng quan**

Kiểm tra danh sách ghế và tính giá cho toàn bộ giao dịch.

Đây là hàm dùng chung cho `calculateBooking()` và `createBooking()`.

**Tham số**

- `showtimeId`: mã suất chiếu.
- `items`: danh sách ghế và loại vé.
- `memberId`: mã thành viên, có thể rỗng.
- `summary`: kết quả tổng hợp.
- `details`: kết quả chi tiết từng Ticket.

**Kết quả**

- `true`: toàn bộ danh sách hợp lệ và tính giá thành công.
- `false`: có ít nhất một điều kiện không hợp lệ.

**Luồng hoạt động**

```text
Khoi tao ket qua rong
        |
        v
Kiem tra Repository
        |
        v
Kiem tra Showtime va Room
        |
        v
Kiem tra Member
        |
        v
Duyet tung BookingItem
        |
        +--> Kiem tra ghe
        |
        +--> Kiem tra trung ghe
        |
        +--> Kiem tra TicketType
        |
        +--> Tinh gia
        |
        +--> Tinh diem
        |
        v
Tong hop ket qua
        |
        v
Tra ve true
```

**Giải thích chi tiết**

**1. Kiểm tra dữ liệu**

Hàm kiểm tra Repository đã load, Showtime tồn tại và chưa bắt đầu, Room hoạt động và danh sách ghế không rỗng.

**2. Kiểm tra ghế**

```cpp
Seat* seat = seatRepo.findById(
    showtime->getRoomId() + "|" + item.seatId
);
```

Sử dụng khóa ghép để tìm ghế thuộc đúng phòng chiếu.

Sau đó kiểm tra ghế đã bán và ghế có bị chọn trùng trong cùng giao dịch hay không.

**3. Tính giá**

```cpp
double basePrice = pricingService.getBasePrice(seat->getSeatType());

double discount = pricingService.calculateDiscount(basePrice, item.ticketType, isMember);

double paidAmount = pricingService.calculatePaidAmount(basePrice, discount);
```

`PricingService` chịu trách nhiệm xác định giá gốc, giảm giá và tiền thực trả.

`PricingRepository` chỉ công bố cấu hình khi `Pricing::isValid()` chấp nhận các giá hữu hạn, dương và tỷ lệ giảm trong `[0, 100]`. `calculateDiscount()` kiểm tra giá gốc hữu hạn và dương; `calculatePaidAmount()` kiểm tra giá gốc, tiền giảm hữu hạn, tiền giảm không âm và không vượt giá gốc trước khi trả tiền thực trả. Vì vậy BookingService không kiểm tra lại từng giá trị này. BookingService vẫn kiểm tra `calculated.totalAmount + paidAmount` hữu hạn vì PricingService chỉ xử lý từng vé, không kiểm tra tổng nhiều vé.

**4. Tính điểm**

```cpp
int points = pricingService.calculatePoints(paidAmount, isMember);
```

Điểm được tính dựa trên số tiền thực trả và trạng thái thành viên.

`PricingService::calculatePoints()` trả điểm không âm cho từng vé hoặc ném lỗi nếu vượt giới hạn `int`, nên BookingService không kiểm tra lại `points < 0`. BookingService vẫn kiểm tra tổng `calculated.earnedPoints` không tràn `int` trước khi cộng điểm của vé vào kết quả tính toán.

**5. Lưu kết quả**

`BookingSummary` lưu tổng tiền và tổng điểm.

`TicketCalculation` lưu chi tiết giá và điểm của từng vé để `createBooking()` không phải tính lại.

### 5.4. rollbackBooking()

**Tổng quan**

Hủy phần Booking đã tạo trong RAM khi thêm một Ticket thất bại. Hàm nhận `ticketIds` (các mã vé đã chuẩn bị), `addedCount` (số vé đã thêm thành công) và `invoiceId` (mã hóa đơn đã thêm). Hàm không trả giá trị. Nếu không xóa được một đối tượng, hàm báo lỗi và dừng; không coi giao dịch đã được khôi phục.

**Luồng hoạt động**

```text
Bat dau voi Ticket duoc them sau cung
        |
        v
Xoa tung Ticket theo thu tu nguoc
        |
        +-- Khong xoa duoc --> Nem loi va dung
        |
        v
Da xoa het Ticket
        |
        v
Xoa Invoice
        |
        +-- Khong xoa duoc --> Nem loi va dung
        |
        v
Rollback RAM thanh cong
```

**Giải thích chi tiết**

1. `addedCount` chỉ tăng khi `ticketRepo.add()` trả `true`. Vì vậy hàm chỉ xóa những Ticket đã được Repository nhận sở hữu.
2. Xóa từ Ticket thêm sau cùng về Ticket thêm đầu tiên. `TicketRepository::removeById()` gỡ Ticket khỏi Invoice rồi xóa Ticket.
3. Khi Invoice không còn Ticket, gọi `InvoiceRepository::removeById()` để gỡ Invoice khỏi User/Member rồi xóa Invoice.
4. Nếu một lệnh xóa trả `false`, ném `runtime_error` kèm ID và dừng. Nếu Repository tự ném exception, lỗi đó được truyền lên. RAM lúc này có thể còn dữ liệu; caller không được hiểu là rollback đã thành công.

Ví dụ: đã thêm Invoice và vé A, B; thêm vé C thất bại. Service giải phóng C nếu C chưa thuộc Repository, rồi rollback theo thứ tự **B → A → Invoice**. Điểm Member chưa được cộng nên không phải trừ lại. Hàm không đọc/ghi TXT.

### 5.5. getAvailableSeats()

**Tổng quan**

Lấy danh sách ghế chưa bán của một suất chiếu.

**Permission:** `TICKET_SELL`.

**Kết quả**

Trả về `vector<const Seat*>`.

**Luồng hoạt động**

```text
Kiem tra Permission
        |
        v
Kiem tra Repository
        |
        v
Tim Showtime
        |
        v
Kiem tra Room
        |
        v
Duyet ghe trong Room
        |
        v
Loai ghe da ban
        |
        v
Tra danh sach ghe
```

**Giải thích**

Hàm duyệt các ghế thuộc Room của Showtime.

Với mỗi ghế, gọi `isSeatSold()`.

Nếu chưa bán, thêm con trỏ ghế vào kết quả.

Sử dụng `const Seat*` để hạn chế GUI thay đổi trực tiếp Model.

### 5.6. calculateBooking()

**Tổng quan**

Tính tiền cho danh sách ghế trước khi nhân viên xác nhận bán vé.

**Permission:** `TICKET_SELL`.

**Luồng hoạt động**

```text
Kiem tra Permission
        |
        v
Tao details tam
        |
        v
calculateBookingDetails()
        |
        v
Tra ket qua
```

**Giải thích**

Hàm chỉ gọi lại `calculateBookingDetails()`.

Không tạo Invoice, Ticket hoặc thay đổi điểm Member.

Không gọi `save()`.

### 5.7. createBooking()

**Tổng quan**

Tạo Invoice và các Ticket trong RAM; chỉ cộng tổng điểm Member sau khi toàn bộ Ticket được thêm thành công.

**Permission:** `TICKET_SELL`.

**Tham số**

- `showtimeId`: mã suất chiếu.
- `items`: danh sách ghế và loại vé.
- `memberId`: mã thành viên, có thể rỗng.
- `ageConfirmed`: xác nhận độ tuổi.
- `paymentConfirmed`: xác nhận đã thu tiền.
- `invoiceId`: mã hóa đơn được tạo.

**Kết quả**

- `true`: đã thêm đủ Invoice và Tickets, đồng thời cập nhật điểm trong RAM.
- `false`: thao tác thất bại.

**Luồng hoạt động**

```text
Kiem tra Permission
        |
        v
Kiem tra xac nhan
        |
        v
calculateBookingDetails()
        |
        v
Kiem tra diem Member
        |
        v
Sinh ID Invoice va Tickets
        |
        v
Tao Invoice
        |
        v
invoiceRepo.add()
        |
        v
Tao va them tung Ticket
        |
        +-- add() tra false/ nem exception
        |              |
        |              v
        |      Giai phong Ticket chua them
        |              |
        |              v
        |      rollbackBooking(): xoa Ticket nguoc, xoa Invoice
        |              |
        |              v
        |      Tra false/ nem lai loi; rollback loi thi bao loi
        v
Them du Ticket
        |
        v
Cong tong diem Member neu co
        |
        v
Gan invoiceId
        |
        v
Tra ve true
```

**Giải thích chi tiết**

**1. Kiểm tra nghiệp vụ**

Hàm kiểm tra Permission, xác nhận độ tuổi, xác nhận thanh toán và gọi `calculateBookingDetails()`.

Việc kiểm tra lại là cần thiết vì trạng thái ghế có thể đã thay đổi sau lần GUI gọi `calculateBooking()`.

**2. Sinh ID**

Sử dụng `IdGenerator::generateNextId()` để sinh mã Invoice và Ticket dựa trên các ID đang tồn tại.

Tất cả ID được chuẩn bị trước khi thêm Invoice.

**3. Tạo Invoice**

```cpp
Invoice* invoice = new Invoice(newInvoiceId, showtimeId, staff.getUserId(),
                               memberId, createdAt, summary.totalAmount);
```

Invoice chứa thông tin giao dịch, nhân viên, thành viên và tổng tiền.

Sau đó gọi `invoiceRepo.add()`.

Nếu `add()` trả `false`, Service xóa Invoice mới tạo và trả `false`. Nếu `add()` ném exception, `catch (...)` xóa Invoice rồi `throw;` ném lại lỗi gốc. Invoice chỉ thuộc Repository sau khi `add()` thành công.

**4. Tạo Ticket**

Duyệt từng `BookingItem` và sử dụng kết quả `TicketCalculation` tương ứng.

Mỗi Ticket lưu giá gốc, giảm giá, tiền thực trả và điểm kiếm được.

Sau khi tạo, gọi `ticketRepo.add()` để Repository quản lý Ticket và liên kết với các Model liên quan.

`addedCount` bắt đầu bằng `0` và tăng sau mỗi Ticket thêm thành công. Nếu `ticketRepo.add()` trả `false`, Service xóa Ticket đó vì Repository chưa nhận sở hữu, rollback các Ticket trước và Invoice, rồi trả `false`. Nếu việc tạo hoặc thêm Ticket ném exception, Service giải phóng Ticket chưa được nhận nếu có, rollback, rồi ném lại lỗi ban đầu. Nếu rollback thất bại, lỗi rollback được báo lên thay cho kết quả `false` hoặc lỗi ban đầu, vì RAM chưa chắc đã được khôi phục.

**5. Cộng điểm**

Chỉ sau khi thêm đủ Ticket, nếu có Member, cộng một lần `summary.earnedPoints` vào số điểm hiện tại. Kiểm tra tràn điểm vẫn diễn ra trước khi tạo Invoice. Nếu thêm Ticket thất bại, chưa có điểm nào được cộng nên rollback không cần khôi phục điểm.

**6. Trả kết quả**

Gán `invoiceId` và trả `true`.

**Khác biệt so với bản đầy đủ**

- Không gọi `saveBookingData()`.
- `rollbackBooking()` chỉ xóa dữ liệu RAM, không ghi hoặc phục hồi TXT.
- Không kiểm tra `storageFailed`.
- Không gọi `save()`.

**Giới hạn quan trọng**

Nếu thêm Ticket thứ ba thất bại sau khi đã thêm hai Ticket, Service xóa hai Ticket theo thứ tự ngược rồi xóa Invoice. Member chưa được cộng điểm. Nếu một bước rollback thất bại, Service ném lỗi và RAM có thể còn Invoice hoặc Ticket chưa được xóa.

Rollback chỉ áp dụng cho `createBooking()` trong RAM; không có rollback TXT hoặc rollback mới cho `cancelTicket()`.

### 5.8. cancelTicket()

**Tổng quan**

Hủy một Ticket đã bán và thu hồi điểm thành viên nếu có.

**Permission:** `TICKET_CANCEL`.

**Tham số**

- `ticketId`: mã Ticket.
- `reason`: lý do hủy.
- `refundConfirmed`: xác nhận đã hoàn tiền.

**Kết quả**

- `true`: hủy thành công trong RAM.
- `false`: điều kiện hủy không hợp lệ hoặc cập nhật thất bại.

**Luồng hoạt động**

```text
Kiem tra Permission
        |
        v
Kiem tra ly do va hoan tien
        |
        v
Tim Ticket
        |
        v
Kiem tra Invoice va Showtime
        |
        v
Kiem tra thoi gian
        |
        v
Kiem tra diem Member
        |
        v
Tao Ticket CANCELLED
        |
        v
ticketRepo.update()
        |
        v
Tru diem Member
        |
        v
Tra ve true
```

**Giải thích chi tiết**

**1. Kiểm tra Ticket**

Chỉ chấp nhận Ticket có trạng thái `SOLD`.

Kiểm tra Ticket liên kết đúng với Invoice, Showtime và Seat.

**2. Kiểm tra thời gian**

Chỉ được hủy trước giờ bắt đầu Showtime.

Thời điểm hủy không được trước thời điểm tạo Invoice.

**3. Kiểm tra Member**

Nếu Invoice có Member, kiểm tra Member tồn tại và có đủ điểm để thu hồi.

**4. Cập nhật Ticket**

Tạo đối tượng Ticket tạm với trạng thái `CANCELLED`.

Các thông tin được cập nhật gồm:

- `cancelledAt`
- `cancelledBy`
- `cancelReason`
- `refundAmount`

`refundAmount` bằng `paidAmount` của Ticket.

Sau đó gọi `ticketRepo.update()`.

**5. Thu hồi điểm**

Nếu có Member, trừ `pointsEarned` khỏi điểm hiện tại.

**6. Kết thúc**

Trả `true` khi cập nhật thành công trong RAM.

Không gọi `save()`.

## 6. So sánh với BookingService đầy đủ

| Nội dung | Bản đầy đủ | Bản Simple |
|---|---|---|
| Bốn hàm public | Có | Có |
| Kiểm tra nghiệp vụ | Có | Có |
| Phân quyền | Có | Có |
| Tính giá | Có | Có |
| Tạo Invoice/Ticket | Có | Có |
| Cộng và trừ điểm | Có | Có |
| rollbackBooking | Có | Có, chỉ cho `createBooking()` trong RAM |
| saveBookingData | Có | Không |
| storageFailed | Có | Không |
| Lưu sau giao dịch | Có | Không |
| Lưu khi thoát | Không phải cơ chế chính | Có, tại tầng ứng dụng |
| Giao dịch nguyên tử | Không bảo đảm nguyên tử giữa các file | Không bảo đảm |
| Xử lý lỗi | Nhiều hơn | Ít hơn |

## 7. Kiểm thử

File dự kiến: `tests/test_booking_service.cpp`.

### 7.1. Phân quyền

- [ ] Chưa đăng nhập.
- [ ] Thiếu `TICKET_SELL`.
- [ ] Có `TICKET_SELL`.
- [ ] Thiếu quyền tính giá.
- [ ] Thiếu `TICKET_CANCEL`.
- [ ] Có `TICKET_CANCEL`.

### 7.2. Ghế và suất chiếu

- [ ] Showtime không tồn tại.
- [ ] Showtime đã bắt đầu.
- [ ] Showtime không ở trạng thái `SCHEDULED`.
- [ ] Room không hoạt động.
- [ ] Ghế không tồn tại.
- [ ] Ghế không thuộc Room.
- [ ] Ghế đã bán.
- [ ] Ghế có Ticket `CANCELLED`.
- [ ] Chọn trùng ghế.

### 7.3. Tính giá

- [ ] Vé REGULAR.
- [ ] Vé STUDENT.
- [ ] Có Member.
- [ ] Không có Member.
- [ ] Tính giảm giá.
- [ ] Tính tổng tiền nhiều vé.
- [ ] Tính điểm.
- [ ] PricingService từ chối giá gốc, tiền giảm hoặc tiền thực trả không hợp lệ.
- [ ] Tổng tiền nhiều vé vượt giới hạn hữu hạn.
- [ ] Tổng điểm nhiều vé vượt giới hạn `int`.

### 7.4. Tạo Booking

- [ ] Chưa xác nhận độ tuổi.
- [ ] Chưa xác nhận thanh toán.
- [ ] Bán một vé.
- [ ] Bán nhiều vé.
- [ ] Tạo Invoice đúng.
- [ ] Sinh ID không trùng.
- [ ] Liên kết Invoice–Ticket.
- [ ] Cộng điểm Member.
- [ ] Tổng điểm Booking làm tràn số dư điểm Member trước khi tạo Invoice.
- [ ] InvoiceRepository.add() thất bại.
- [ ] TicketRepository.add() trả `false` ở Ticket đầu tiên và sau một số Ticket: xóa Ticket đã thêm và Invoice.
- [ ] TicketRepository.add() ném exception: giải phóng Ticket chưa được nhận, rollback RAM rồi ném lại lỗi.
- [ ] Rollback xóa Ticket theo thứ tự ngược; Invoice chỉ xóa sau khi hết Ticket.
- [ ] Rollback Ticket hoặc Invoice trả `false`/ném exception: báo lỗi, không báo đã khôi phục.
- [ ] Không cộng điểm Member khi thêm Ticket thất bại; cộng đúng tổng điểm khi thêm đủ Ticket.
- [ ] Không gọi `save()`.

### 7.5. Hủy vé

- [ ] Hủy Ticket SOLD.
- [ ] Hủy Ticket CANCELLED.
- [ ] Hủy sau giờ bắt đầu.
- [ ] Lý do không hợp lệ.
- [ ] Chưa xác nhận hoàn tiền.
- [ ] Member không đủ điểm.
- [ ] Hoàn đúng paidAmount.
- [ ] Thu hồi đúng pointsEarned.
- [ ] Không thay đổi Invoice.totalAmount.
- [ ] Ghế được bán lại sau khi hủy.
- [ ] Không gọi `save()`.

### 7.6. Lưu dữ liệu

- [ ] Bán vé không ghi TXT ngay.
- [ ] Hủy vé không ghi TXT ngay.
- [ ] Tầng ứng dụng lưu các Repository khi thoát.
- [ ] Load lại đúng Invoice và Ticket.
- [ ] Load lại đúng điểm Member.
- [ ] Phát hiện lỗi lưu file.
- [ ] Kiểm tra trường hợp đóng ứng dụng bất thường.

### 7.7. Hồi quy

- [ ] TicketRepository.
- [ ] InvoiceRepository.
- [ ] MemberRepository.
- [ ] PricingService.
- [ ] AuthService.
- [ ] Các Service liên quan.

## 8. Kết luận

`BookingService_Simple` giữ nguyên các chức năng bán vé, tính tiền, quản lý ghế và hủy vé của bản đầy đủ.

Phiên bản này đơn giản hóa việc xử lý giao dịch bằng cách:

- Chỉ rollback `createBooking()` trong RAM khi thêm Ticket thất bại.
- Không lưu TXT sau mỗi giao dịch.
- Không quản lý trạng thái lỗi lưu trữ.
- Chỉ thao tác dữ liệu trong RAM.
- Để tầng ứng dụng thực hiện lưu dữ liệu khi thoát.

**Trạng thái:** CHỐT MARKDOWN; đã triển khai và kiểm thử trong phạm vi bài test hiện có. Ngày 01/12/2026, `tests/test_booking_service.cpp` đạt Passed 33, Failed 0, Total 33, exit code 0; hồi quy 10 Service đạt Passed 440, Failed 0, Total 440, mọi exit code 0. Hai khối code `.h/.cpp` ở mục 4 khớp mã nguồn sau khi đồng bộ hai dòng trống dư trong Markdown.

**Giới hạn kiểm thử:** Chưa chạy toàn bộ checklist mục 7, đặc biệt các nhánh Repository ném exception hoặc rollback thất bại, tràn số, thời điểm sát giờ chiếu, lưu khi thoát và load lại dữ liệu. Test xác nhận `BookingService` không tự ghi TXT khi bán/hủy; việc tầng ứng dụng lưu khi thoát chưa được kiểm chứng. Các ô chưa đánh dấu ở mục 7 vẫn là công việc chưa kiểm thử.
