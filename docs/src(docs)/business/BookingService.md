
# BookingService

> **Trạng thái: DRAFT – CHƯA CHỐT MARKDOWN.**
>
> Cơ sở: `BookingService.h/.cpp` trên nhánh `refactor/hoang-backend`, các Repository/Model hiện tại, `AGENTS.md`, `validation_rules.md` và `business_rules.md`.
>
> Đây là mã nguồn **đề xuất sau refactor**, chưa thay thế code thật và chưa kiểm thử.

## 1. Tổng quan

`BookingService` thuộc tầng Business Logic, chịu trách nhiệm điều phối nghiệp vụ bán vé và hủy vé tại quầy.

Service cung cấp bốn chức năng:

- Lấy danh sách ghế còn trống của một suất chiếu.
- Kiểm tra danh sách ghế được chọn và tính tiền.
- Tạo hóa đơn, tạo vé và cộng điểm thành viên.
- Hủy vé, ghi nhận hoàn tiền và thu hồi điểm.

`BookingService` không trực tiếp đọc hoặc ghi file TXT. Việc quản lý dữ liệu, liên kết đối tượng và lưu trữ được thực hiện thông qua Repository.

### Quy tắc nghiệp vụ

**Bán vé:**

- Suất chiếu phải ở trạng thái `SCHEDULED`, chưa bắt đầu.
- Phòng chiếu phải hoạt động.
- Ghế phải thuộc phòng và chưa có Ticket `SOLD` trong suất đó.
- Không được chọn trùng ghế trong cùng giao dịch.
- Một hóa đơn chứa ít nhất một vé, tất cả cùng suất chiếu.
- Loại vé là `REGULAR` hoặc `STUDENT`.
- Giá, giảm giá, tiền thực trả và điểm được tính qua `PricingService`.
- Có thể gắn một thành viên vào hóa đơn.
- Phải xác nhận độ tuổi và đã thu tiền.
- Chỉ thông báo thành công khi các lần lưu TXT liên quan đều thành công.

**Hủy vé:**

- Yêu cầu Permission `TICKET_CANCEL`.
- Chỉ hủy vé `SOLD` trước giờ bắt đầu suất.
- Phải xác nhận hoàn tiền và cung cấp lý do hợp lệ.
- Hoàn toàn bộ `paidAmount`.
- Thu hồi đúng `pointsEarned` của vé.
- Không xóa Ticket hoặc Invoice.
- Không thay đổi `Invoice::totalAmount`.
- Vé `CANCELLED` không còn chiếm ghế.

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

Service chỉ phụ thuộc vào `IRepository<T>`, không phụ thuộc trực tiếp các Concrete Repository.

Các Repository vẫn thực hiện validation, link/unlink, CRUD và lưu TXT.

### 2.2. Dependency Injection

Các dependency được truyền vào constructor bằng tham chiếu.

Service không tự tạo, không sở hữu và không giải phóng Repository.

### 2.3. Permission-only

- `getAvailableSeats()`: `TICKET_SELL`.
- `calculateBooking()`: `TICKET_SELL`; các phép tính giá còn yêu cầu `PRICING_VIEW` thông qua PricingService.
- `createBooking()`: `TICKET_SELL` và quyền tính giá tương ứng.
- `cancelTicket()`: `TICKET_CANCEL`.

Không dùng `requireAdmin()` hoặc kiểm tra role trực tiếp.

### 2.4. Quản lý bộ nhớ

Repository sở hữu Model sau khi `add()` thành công.

Nếu `add()` trả `false`, caller vẫn sở hữu đối tượng và phải giải phóng.

Các con trỏ lấy từ `findById()` hoặc `getAt()` là con trỏ mượn.

### 2.5. Lưu giao dịch

Bán vé:

```text
Kiem tra nghiep vu
        |
        v
Them Invoice vao RAM
        |
        v
Them Tickets vao RAM
        |
        v
Cong diem Member
        |
        v
Save Invoice
        |
        v
Save Ticket
        |
        v
Save Member (neu co)
        |
        v
Thanh cong
```

Hủy vé:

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
Save Ticket
        |
        v
Save Member (neu co)
        |
        v
Thanh cong
```

Các lần lưu TXT không tạo thành một transaction nguyên tử.

Nếu lưu thất bại, `storageFailed` được bật để ngăn các giao dịch bán/hủy tiếp theo trên cùng instance Service.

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

`TicketCalculation` là struct private, chỉ dùng để lưu kết quả tính giá trong giao dịch.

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
| storageFailed | Ngăn giao dịch sau lỗi lưu/rollback nghiêm trọng |

### 3.3. Hàm private

| Hàm | Trách nhiệm |
|---|---|
| isSeatSold | Kiểm tra ghế đã bán |
| calculateBookingDetails | Kiểm tra và tính giá dùng chung |
| rollbackBooking | Hoàn tác giao dịch bán trong RAM |
| saveBookingData | Lưu dữ liệu giao dịch |

### 3.4. Hàm public

| Hàm | Kết quả |
|---|---|
| getAvailableSeats | vector<const Seat*> |
| calculateBooking | bool |
| createBooking | bool |
| cancelTicket | bool |

Giữ nguyên tên, số lượng và các tham số đầu vào của bốn hàm public. Riêng kết quả `getAvailableSeats()` đổi sang con trỏ const để hạn chế sửa Model từ GUI.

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

    bool storageFailed = false;

    bool isSeatSold(const std::string& showtimeId, const std::string& seatId);

    bool calculateBookingDetails(const std::string& showtimeId,
                                 const std::vector<BookingItem>& items,
                                 const std::string& memberId,
                                 BookingSummary& summary,
                                 std::vector<TicketCalculation>& details);

    void rollbackBooking(const std::vector<std::string>& addedTicketIds,
                         const std::string& invoiceId,
                         bool invoiceAdded,
                         Member* member,
                         int oldPoints);

    void saveBookingData(bool saveInvoice, bool saveMember);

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

    if (!showtimeRepo.isLoaded() || !seatRepo.isLoaded() ||
        !ticketRepo.isLoaded() || !memberRepo.isLoaded())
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

    if (room == nullptr || !room->isActive() || items.empty())
    {
        return false;
    }

    bool isMember = !memberId.empty();

    if (isMember && memberRepo.findById(memberId) == nullptr)
    {
        return false;
    }

    BookingSummary calculated;
    vector<TicketCalculation> calculatedDetails;

    for (int i = 0; i < static_cast<int>(items.size()); i++)
    {
        const BookingItem& item = items[i];

        Seat* seat = seatRepo.findById(showtime->getRoomId() + "|" + item.seatId);

        if (seat == nullptr)
        {
            return false;
        }

        if (isSeatSold(showtimeId, item.seatId))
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

        if (!isfinite(basePrice) ||
            !isfinite(discount) ||
            !isfinite(paidAmount) ||
            basePrice < 0 ||
            discount < 0 ||
            discount > basePrice ||
            paidAmount < 0 ||
            !isfinite(calculated.totalAmount + paidAmount) ||)
        {
            return false;
        }
        int points = pricingService.calculatePoints(paidAmount, isMember);
        if (points < 0 ||
            points > numeric_limits<int>::max() - calculated.earnedPoints)
        {
            return false;
        }
        calculated.ticketPrices.push_back(paidAmount);
        calculated.totalAmount += paidAmount;
        calculated.earnedPoints += points;

        calculatedDetails.push_back({
            basePrice,
            discount,
            paidAmount,
            points
        });
    }

    summary = calculated;
    details = calculatedDetails;

    return true;
}

vector<const Seat*> BookingService::getAvailableSeats(const string& showtimeId)
{
    authService.requirePermission("TICKET_SELL");

    vector<const Seat*> result;

    if (!showtimeRepo.isLoaded() || !seatRepo.isLoaded() || !ticketRepo.isLoaded())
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

        if (seat != nullptr && !isSeatSold(showtimeId, seat->getSeatId()))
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

void BookingService::rollbackBooking(const vector<string>& addedTicketIds,
                                     const string& invoiceId,
                                     bool invoiceAdded,
                                     Member* member,
                                     int oldPoints)
{
    try
    {
        if (member != nullptr)
        {
            member->setPoints(oldPoints);
        }

        for (int i = static_cast<int>(addedTicketIds.size()) - 1;
             i >= 0; i--)
        {
            if (!ticketRepo.removeById(addedTicketIds[i]))
            {
                throw runtime_error("Khong the rollback Ticket");
            }
        }

        if (invoiceAdded && !invoiceRepo.removeById(invoiceId))
        {
            throw runtime_error("Khong the rollback Invoice");
        }
    }
    catch (...)
    {
        storageFailed = true;
        throw;
    }
}

void BookingService::saveBookingData(bool saveInvoice, bool saveMember)
{
    try
    {
        if (saveInvoice && !invoiceRepo.save())
        {
            throw runtime_error("Khong the luu Invoice");
        }

        if (!ticketRepo.save())
        {
            throw runtime_error("Khong the luu Ticket");
        }

        if (saveMember && !memberRepo.save())
        {
            throw runtime_error("Khong the luu Member");
        }
    }
    catch (...)
    {
        storageFailed = true;
        throw;
    }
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

    if (storageFailed)
    {
        throw runtime_error("Can kiem tra du lieu truoc khi ban tiep");
    }

    if (!ageConfirmed || !paymentConfirmed || !invoiceRepo.isLoaded())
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
    int oldPoints = member == nullptr ? 0 : member->getPoints();
    if (member != nullptr && summary.earnedPoints > numeric_limits<int>::max() - oldPoints)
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
    if (showtime == nullptr || !DateTime::isBefore(createdAt, showtime->getStartAt()))
    {
        return false;
    }

    vector<string> addedTicketIds;
    addedTicketIds.reserve(items.size());

    bool invoiceAdded = false;
    bool ticketAddFailed = false;

    try
    {
        Invoice* invoice = new Invoice(
            newInvoiceId,
            showtimeId,
            staff.getUserId(),
            memberId,
            createdAt,
            summary.totalAmount
        );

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

        invoiceAdded = true;

        for (int i = 0; i < static_cast<int>(items.size()); i++)
        {
            const TicketCalculation& price = details[i];
            addedTicketIds.push_back(newTicketIds[i]);
            Ticket* ticket = nullptr;
            try
            {
                ticket = new Ticket(
                    newTicketIds[i],
                    newInvoiceId,
                    showtimeId,
                    items[i].seatId,
                    items[i].ticketType,
                    price.basePrice,
                    price.discountAmount,
                    price.paidAmount,
                    price.pointsEarned,
                    TicketStatus::SOLD,
                    "", "", "", 0
                );

                if (!ticketRepo.add(ticket))
                {
                    addedTicketIds.pop_back();
                    delete ticket;
                    ticketAddFailed = true;
                    break;
                }
            }
            catch (...)
            {
                addedTicketIds.pop_back();
                delete ticket;
                throw;
            }
        }

        if (!ticketAddFailed && member != nullptr)
        {
            member->setPoints(oldPoints + summary.earnedPoints);
        }
    }
    catch (...)
    {
        rollbackBooking(addedTicketIds, newInvoiceId, invoiceAdded, member, oldPoints);
        throw;
    }

    if (ticketAddFailed)
    {
        rollbackBooking(addedTicketIds, newInvoiceId, invoiceAdded, member, oldPoints);

        return false;
    }

    saveBookingData(true, member != nullptr);

    invoiceId = newInvoiceId;
    return true;
}

bool BookingService::cancelTicket(const string& ticketId,
                                  const string& reason,
                                  bool refundConfirmed)
{
    const User& user = authService.requirePermission("TICKET_CANCEL");

    if (storageFailed)
    {
        throw runtime_error("Can kiem tra du lieu truoc khi huy tiep");
    }

    if (!showtimeRepo.isLoaded() ||
        !seatRepo.isLoaded() ||
        !ticketRepo.isLoaded() ||
        !invoiceRepo.isLoaded() ||
        !memberRepo.isLoaded())
    {
        return false;
    }

    if (!refundConfirmed || !Validator::isValidText(reason))
    {
        return false;
    }

    Ticket* ticket = ticketRepo.findById(ticketId);

    if (ticket == nullptr || ticket->getStatus() != TicketStatus::SOLD)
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

        if (member == nullptr || invoice->getMember() != member ||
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

    try
    {
        if (!ticketRepo.update(cancelled))
        {
            return false;
        }

        if (member != nullptr)
        {
            member->setPoints(member->getPoints() - ticket->getPointsEarned());
        }
    }
    catch (...)
    {
        storageFailed = true;
        throw;
    }

    saveBookingData(false, member != nullptr);

    return true;
}
```

## 5. Giải thích từng hàm

### 5.1. Constructor

**Tổng quan**

Khởi tạo BookingService bằng bảy dependency.

Tham số gồm năm `IRepository<T>&`, một `PricingService&` và một `AuthService&`.

Không trả kết quả, không yêu cầu Permission.

**Luồng hoạt động chi tiết**

```text
Nhan 7 dependency
        |
        v
Khoi tao cac thuoc tinh tham chieu
        |
        v
storageFailed = false
        |
        v
Ket thuc
```

**Giải thích chi tiết từng đoạn code**

Danh sách khởi tạo sau dấu `:` gắn từng thuộc tính tham chiếu với đối tượng được truyền vào.

Ví dụ:

```cpp
: showtimeRepo(showtimeRepo),
  seatRepo(seatRepo)
```

Tên bên trái là thuộc tính của lớp, tên trong ngoặc là tham số constructor.

Service không tạo bản sao Repository, không gọi `new` và không quản lý vòng đời dependency.

`storageFailed` được khởi tạo bằng `false` ngay trong khai báo thuộc tính.

### 5.2. isSeatSold()

**Tổng quan**

Kiểm tra một ghế có Ticket `SOLD` trong suất chiếu hay không.

Tham số:

- `showtimeId`: mã suất chiếu.
- `seatId`: mã ghế.

Trả `true` nếu đã bán, `false` nếu chưa bán.

**Luồng hoạt động chi tiết**

```text
Duyet Ticket trong Repository
        |
        v
Ticket nullptr?
   |           |
  Co         Khong
   |           |
Exception      v
        Trung showtimeId?
                |
                v
           Trung seatId?
                |
                v
          Trang thai SOLD?
             |       |
            Co      Khong
             |       |
           true    Tiep tuc
                       |
                       v
                Het Ticket?
                       |
                       v
                     false
```

**Giải thích chi tiết từng đoạn code**

Vòng lặp:

```cpp
for (int i = 0; i < ticketRepo.count(); i++)
```

duyệt tất cả Ticket trong RAM.

`ticketRepo.getAt(i)` trả về con trỏ đến Ticket tại vị trí `i`.

Nếu con trỏ `nullptr`, hàm ném exception vì danh sách đang duyệt có dữ liệu không nhất quán.

Ba điều kiện `showtimeId`, `seatId` và `status` phải cùng đúng.

Ticket `CANCELLED` không chiếm ghế nên không làm hàm trả `true`.

**Lý do thêm helper:** `IRepository<Ticket>` không có `isSeatSold()`. Helper thay thế lời gọi trực tiếp đến Concrete Repository trong code cũ.

### 5.3. calculateBookingDetails()

**Tổng quan**

Đây là helper xử lý kiểm tra nghiệp vụ và tính giá dùng chung.

Tham số:

- `showtimeId`: suất chiếu.
- `items`: danh sách ghế và loại vé.
- `memberId`: mã thành viên, có thể rỗng.
- `summary`: kết quả tổng hợp.
- `details`: giá và điểm chi tiết từng vé.

Trả `true` khi toàn bộ lựa chọn hợp lệ.

Không thêm, sửa hoặc xóa dữ liệu Repository.

**Luồng hoạt động chi tiết**

```text
Reset summary va details
          |
          v
Kiem tra Repository loaded
          |
          v
Tim Showtime
          |
          v
Kiem tra SCHEDULED va thoi gian
          |
          v
Kiem tra Room active
          |
          v
Kiem tra items va Member
          |
          v
Duyet tung BookingItem
          |
          v
Tim Seat bang khoa ghep
          |
          v
Kiem tra ghe da ban
          |
          v
Kiem tra ghe trung
          |
          v
Kiem tra TicketType
          |
          v
PricingService tinh gia va diem
          |
          v
Kiem tra ket qua tinh toan
          |
          v
Luu ket qua vao bien tam
          |
          v
Con BookingItem?
     |          |
    Co        Khong
     |          |
  Lap lai       v
           Gan output
                |
                v
              true
```

Mỗi nhánh kiểm tra không hợp lệ trả `false`.

**Giải thích chi tiết từng đoạn code**

Đầu tiên:

```cpp
summary = BookingSummary{};
details.clear();
```

xóa kết quả cũ. `BookingSummary{}` tạo một struct với các giá trị mặc định.

Kiểm tra `isLoaded()` nhằm tránh xử lý khi dữ liệu chưa được nạp.

`showtimeRepo.findById()` tìm suất chiếu.

`DateTime::isBefore()` xác nhận thời điểm hiện tại đứng trước thời gian bắt đầu.

`showtime->getRoom()` lấy phòng đã liên kết. Nếu phòng không tồn tại hoặc không hoạt động, giao dịch không hợp lệ.

`items.empty()` ngăn bán hóa đơn không có vé.

`isMember` được xác định bằng:

```cpp
bool isMember = !memberId.empty();
```

Nếu có mã thành viên thì phải tìm được Member.

Trong vòng lặp, `const BookingItem& item = items[i]` lấy tham chiếu chỉ đọc đến lựa chọn hiện tại, không tạo bản sao.

Ghế được tìm bằng:

```cpp
showtime->getRoomId() + "|" + item.seatId
```

Đây là khóa ghép được `SeatRepository` sử dụng. `IRepository<Seat>` chỉ có `findById(const string&)`, nên không thể gọi overload hai tham số của Concrete Repository.

`isSeatSold()` kiểm tra ghế đã bán.

Vòng lặp `j` duyệt các lựa chọn trước `i` để phát hiện chọn trùng ghế.

TicketType phải là `REGULAR` hoặc `STUDENT`.

Bốn hàm PricingService được gọi lần lượt:

```cpp
getBasePrice()
calculateDiscount()
calculatePaidAmount()
calculatePoints()
```

Các hàm này có trách nhiệm tính giá và kiểm tra quyền `PRICING_VIEW` theo hợp đồng PricingService.

`isfinite()` kiểm tra số thực hữu hạn.

`numeric_limits<int>::max()` lấy giá trị lớn nhất của `int`, giúp tránh tràn số khi cộng điểm.

`calculated` và `calculatedDetails` là các biến tạm. Chỉ khi tất cả vé hợp lệ mới gán kết quả ra ngoài.

Điểm khác code cũ: `createBooking()` không cần tính lại giá gốc và điểm của từng vé.

### 5.4. getAvailableSeats()

**Tổng quan**

Lấy các ghế còn trống của một suất chiếu.

Tham số: `showtimeId`.

Trả `vector<const Seat*>`.

**Luồng hoạt động chi tiết**

```text
requirePermission(TICKET_SELL)
          |
          v
Kiem tra Repository
          |
          v
Tim Showtime
          |
          v
Kiem tra thoi gian va trang thai
          |
          v
Lay Room
          |
          v
Duyet cac Seat trong Room
          |
          v
Seat nullptr?
   |           |
  Co         Khong
   |           |
Bo qua         v
          isSeatSold?
           |      |
          Co    Khong
           |      |
         Bo qua  push_back
                    |
                    v
               Duyet tiep
                    |
                    v
               return result
```

**Giải thích chi tiết từng đoạn code**

`requirePermission("TICKET_SELL")` kiểm tra quyền trước khi truy vấn.

`result` là vector kết quả, ban đầu rỗng.

Nếu dữ liệu chưa load, suất không hợp lệ hoặc phòng không hoạt động, hàm trả vector rỗng.

`room->getSeatCount()` trả số ghế được liên kết với phòng.

`room->getSeatAt(i)` lấy từng Seat.

Nếu Seat tồn tại và chưa bán, `push_back()` thêm con trỏ vào vector.

Sử dụng `const Seat*` để bên gọi không thể sửa Seat qua con trỏ kết quả.

### 5.5. calculateBooking()

**Tổng quan**

Kiểm tra lựa chọn ghế và trả thông tin tính tiền.

Không thay đổi dữ liệu.

**Luồng hoạt động chi tiết**

```text
requirePermission(TICKET_SELL)
          |
          v
Tao vector details
          |
          v
calculateBookingDetails()
          |
          v
Tra ket qua bool
```

**Giải thích chi tiết từng đoạn code**

Hàm kiểm tra Permission `TICKET_SELL`.

`details` là vector tạm dùng để nhận thông tin tính giá từng vé.

Hàm gọi helper chung và trả trực tiếp giá trị `bool`.

`summary` được truyền bằng tham chiếu để nhận tổng tiền, điểm và danh sách giá.

Không tạo Invoice, Ticket hoặc ghi TXT.

### 5.6. rollbackBooking()

**Tổng quan**

Hoàn tác những thay đổi RAM đã thực hiện khi tạo Booking thất bại trước giai đoạn lưu file.

Tham số:

- `addedTicketIds`: ID các Ticket đã thêm thành công.
- `invoiceId`: mã Invoice mới.
- `invoiceAdded`: Invoice đã thêm hay chưa.
- `member`: thành viên liên quan.
- `oldPoints`: điểm trước giao dịch.

Không trả kết quả.

**Luồng hoạt động chi tiết**

```text
Bat dau rollback
       |
       v
Member != nullptr?
       |
       +-- Co --> Khoi phuc oldPoints
       |
       v
Duyet addedTicketIds nguoc
       |
       v
ticketRepo.removeById()
       |
       +-- false --> exception
       |
       v
invoiceAdded?
       |
       +-- Co --> invoiceRepo.removeById()
       |                  |
       |                  +-- false --> exception
       |
       v
Ket thuc
```

Khi exception:

```text
catch (...)
    |
    v
storageFailed = true
    |
    v
throw
```

**Giải thích chi tiết từng đoạn code**

Nếu `member != nullptr`, `setPoints(oldPoints)` phục hồi số điểm cũ.

Vòng lặp đi ngược danh sách Ticket:

```cpp
for (int i = static_cast<int>(addedTicketIds.size()) - 1;
     i >= 0; i--)
```

`static_cast<int>` chuyển kích thước vector từ kiểu số nguyên không dấu sang `int` để vòng lặp có thể giảm xuống `-1`.

`ticketRepo.removeById()` thực hiện unlink và xóa Ticket.

Sau khi xóa các Ticket mới, Invoice không còn tham chiếu đến chúng nên có thể xóa bằng `invoiceRepo.removeById()`.

Nếu một thao tác rollback thất bại, `catch (...)` bật `storageFailed` và ném lại lỗi.

**Giới hạn:** Hàm chỉ rollback những Ticket được ghi nhận trong `addedTicketIds`. Trường hợp exception xảy ra bên trong thao tác thêm hoặc cập nhật liên kết vẫn cần kiểm thử riêng.

### 5.7. saveBookingData()

**Tổng quan**

Lưu các Repository liên quan sau khi dữ liệu RAM đã được cập nhật.

Tham số:

- `saveInvoice`: có lưu Invoice không.
- `saveMember`: có lưu Member không.

Không trả kết quả; lỗi lưu được báo bằng exception.

**Luồng hoạt động chi tiết**

```text
saveInvoice?
    |
    +-- Co --> invoiceRepo.save()
    |
    v
ticketRepo.save()
    |
    v
saveMember?
    |
    +-- Co --> memberRepo.save()
    |
    v
Ket thuc
```

Bất kỳ `save()` trả `false` hoặc ném exception:

```text
Loi save
    |
    v
storageFailed = true
    |
    v
Nem lai exception
```

**Giải thích chi tiết từng đoạn code**

`saveInvoice` và `saveMember` điều khiển các bước lưu cần thiết.

Khi bán vé, Service gọi:

```cpp
saveBookingData(true, member != nullptr);
```

Khi hủy vé:

```cpp
saveBookingData(false, member != nullptr);
```

Trong trường hợp hủy, Invoice không bị sửa nên không cần lưu lại.

Nếu `save()` trả `false`, hàm chủ động ném `runtime_error`.

`catch (...)` bắt lỗi để đặt `storageFailed = true`.

`throw;` ném lại exception đang được xử lý.

Không rollback RAM sau khi bắt đầu ghi vì một hoặc nhiều file TXT có thể đã thay đổi.

### 5.8. createBooking()

**Tổng quan**

Tạo một hóa đơn và các Ticket tương ứng, cộng điểm thành viên và lưu TXT.

Tham số:

- `showtimeId`: mã suất chiếu.
- `items`: các ghế và loại vé.
- `memberId`: thành viên, có thể rỗng.
- `ageConfirmed`: xác nhận đủ tuổi.
- `paymentConfirmed`: xác nhận thu tiền.
- `invoiceId`: mã hóa đơn đầu ra.

Trả `true` khi lưu thành công.

**Luồng hoạt động chi tiết**

```text
Reset invoiceId
       |
       v
requirePermission(TICKET_SELL)
       |
       v
Kiem tra storageFailed
       |
       v
Kiem tra ageConfirmed/paymentConfirmed
       |
       v
calculateBookingDetails()
       |
       +-- false --> return false
       |
       v
Lay Member, oldPoints
       |
       v
Kiem tra tran diem
       |
       v
Sinh Invoice ID
       |
       v
Sinh Ticket IDs
       |
       v
Kiem tra lai thoi gian
       |
       v
Tao Invoice
       |
       v
invoiceRepo.add()
       |
       +-- false --> return false
       |
       v
Tao va add tung Ticket
       |
       +-- false --> rollback --> false
       |
       +-- exception --> rollback --> throw
       |
       v
Cong diem Member
       |
       v
saveBookingData()
       |
       v
Gan invoiceId
       |
       v
return true
```

**Giải thích chi tiết từng đoạn code**

`invoiceId = ""` bảo đảm không trả mã hóa đơn mới khi giao dịch thất bại.

`requirePermission()` trả tham chiếu đến User đang thực hiện giao dịch. `staff.getUserId()` được dùng làm mã nhân viên lập hóa đơn.

`storageFailed` ngăn giao dịch tiếp theo nếu trước đó có lỗi nghiêm trọng.

Hai biến xác nhận tuổi và thanh toán phải bằng `true`.

`calculateBookingDetails()` tính giá và kiểm tra lại dữ liệu ngay trước khi bán.

`member` là con trỏ mượn. Nếu không có thành viên, con trỏ bằng `nullptr`.

`oldPoints` lưu điểm ban đầu để có thể rollback.

`numeric_limits<int>::max()` giúp kiểm tra tràn số trước khi cộng điểm.

Hai vòng lặp lấy ID Invoice và Ticket hiện có. `IdGenerator::generateNextId()` cấp mã mới theo quy tắc ID hiện tại.

Mỗi Ticket ID mới được thêm vào `ticketIds` để các lần sinh tiếp theo không bị trùng.

`createdAt` ghi nhận thời điểm lập hóa đơn. Thời gian suất được kiểm tra lại trước khi tạo đối tượng.

`addedTicketIds.reserve(items.size())` chuẩn bị dung lượng vector để giảm khả năng cấp phát lại khi thêm ID.

`invoiceAdded` theo dõi Invoice đã được Repository nhận sở hữu hay chưa.

`ticketAddFailed` theo dõi trường hợp thêm Ticket trả `false`.

Invoice được cấp phát bằng `new`, sau đó truyền cho `invoiceRepo.add()`.

Nếu `add()` trả `false`, caller giải phóng Invoice bằng `delete`.

Khi thêm Ticket, các giá trị `basePrice`, `discountAmount`, `paidAmount` và `pointsEarned` được lấy trực tiếp từ `details`.

Như vậy, không cần gọi PricingService lần thứ hai trong `createBooking()`.

Nếu thêm Ticket thất bại, các đối tượng đã thêm trước đó được rollback.

Nếu thêm tất cả Ticket thành công, Member được cộng tổng điểm.

Sau khi cập nhật RAM, `saveBookingData()` lưu các file liên quan.

`invoiceId` chỉ được gán sau khi tất cả lần lưu thành công.

**Giới hạn cần review trước khi chốt**

Cần xác minh đường exception của `ticketRepo.add()` và thao tác ghi nhận ID. Nếu Repository có thể nhận quyền sở hữu Ticket rồi ném exception, Service không được `delete` con trỏ đó. Hợp đồng hiện tại cần được kiểm thử ở nhánh lỗi này.

Ngoài ra, `storageFailed` mới bảo vệ lỗi lưu hoặc rollback đã phát hiện, chưa bảo đảm an toàn tuyệt đối trước mọi lỗi cấp phát bộ nhớ.

### 5.9. cancelTicket()

**Tổng quan**

Hủy một Ticket đã bán, ghi nhận hoàn tiền và thu hồi điểm.

Tham số:

- `ticketId`: mã vé.
- `reason`: lý do hủy.
- `refundConfirmed`: xác nhận hoàn tiền.

Trả `true` khi xử lý và lưu thành công.

**Luồng hoạt động chi tiết**

```text
requirePermission(TICKET_CANCEL)
        |
        v
Kiem tra storageFailed
        |
        v
Kiem tra Repository loaded
        |
        v
Kiem tra refundConfirmed va reason
        |
        v
Tim Ticket
        |
        v
Kiem tra SOLD
        |
        v
Kiem tra Invoice, Showtime, Seat
        |
        v
Kiem tra lien ket Ticket - Invoice
        |
        v
Kiem tra thoi gian huy
        |
        v
Kiem tra Member va diem
        |
        v
Tao Ticket tam CANCELLED
        |
        v
ticketRepo.update()
        |
        +-- false --> return false
        |
        v
Tru diem Member
        |
        v
saveBookingData()
        |
        v
return true
```

**Giải thích chi tiết từng đoạn code**

`requirePermission("TICKET_CANCEL")` thay thế `requireAdmin()` trong code cũ.

Việc cấp quyền phụ thuộc bảng RBAC đang nạp, không phụ thuộc điều kiện role viết cứng trong Service.

`storageFailed` được kiểm tra trước khi thao tác dữ liệu.

Service kiểm tra trạng thái loaded của các Repository cần thiết.

`Validator::isValidText(reason)` kiểm tra lý do hủy.

Ticket phải tồn tại và có trạng thái `SOLD`.

Service lấy Invoice, Showtime và Seat đã liên kết từ Ticket.

Các phép đối chiếu `findById()` xác nhận đối tượng liên kết tương ứng với ID đang lưu.

Vòng lặp qua `invoice->getTicketAt(i)` kiểm tra Ticket thực sự nằm trong danh sách vé của Invoice.

`cancelledAt` là thời điểm hủy.

Thời điểm này phải trước giờ bắt đầu suất và không được trước thời điểm lập hóa đơn.

Nếu Invoice có thành viên, Service kiểm tra Member tồn tại, liên kết đúng và có đủ điểm để thu hồi.

Đối tượng `Ticket cancelled` là bản dữ liệu tạm dùng cho `ticketRepo.update()`.

Các thuộc tính gốc của Ticket được giữ nguyên; chỉ thay đổi trạng thái và thông tin hủy.

`refundAmount` bằng `paidAmount`.

`ticketRepo.update()` kiểm tra chuyển trạng thái `SOLD` sang `CANCELLED`, giữ nguyên dữ liệu bán ban đầu và cập nhật Ticket thực trong Repository.

Sau đó, nếu có Member, Service trừ `pointsEarned`.

Cuối cùng, `saveBookingData(false, member != nullptr)` lưu Ticket và Member.

**Giới hạn:** Sau khi `update()` thành công, nếu việc trừ điểm hoặc lưu TXT thất bại, Service chưa có cơ chế đảo trạng thái Ticket về `SOLD`. `storageFailed` chỉ giúp ngăn giao dịch tiếp theo; không thay thế transaction.

## 6. Nội dung thay đổi và điểm cần chốt

### 6.1. So sánh với code cũ

| Nội dung | Code cũ | Refactor đề xuất |
|---|---|---|
| Dependency | Concrete Repository | IRepository<T> |
| Kiểm tra ghế bán | TicketRepository::isSeatSold | Helper isSeatSold |
| Tìm ghế | findById(roomId, seatId) | findById(roomId + "\|" + seatId) |
| Phân quyền xem ghế | Chưa kiểm tra | TICKET_SELL |
| Phân quyền tính tiền | PricingService kiểm tra giá | Thêm TICKET_SELL |
| Phân quyền hủy | requireAdmin + TICKET_CANCEL | Chỉ TICKET_CANCEL |
| Tính giá khi bán | Tính một phần hai lần | Helper tính một lần |
| Rollback | rollbackPending | removeById |
| Hủy Ticket | markCancelled trực tiếp | ticketRepo.update |
| Lưu TXT | Viết trong từng hàm | saveBookingData |
| storageFailed | Có | Giữ nguyên |

### 6.2. Những phần giữ nguyên

- Bốn hàm public.
- BookingItem và BookingSummary.
- Quy tắc bán vé và hủy vé.
- Cách sinh ID từ dữ liệu đang nạp.
- Một Invoice có nhiều Ticket.
- Tính giá thông qua PricingService.
- Cộng và thu hồi điểm thành viên.
- Lưu TXT ngay sau mỗi giao dịch.
- Không bổ sung transaction manager.

### 6.3. Những điểm phải review trước khi chốt

**1. Quyền sở hữu con trỏ khi add() ném exception**

Cần xác nhận chắc chắn Repository chưa nhận quyền sở hữu khi ném exception. Đặc biệt phải kiểm tra các trường hợp lỗi phát sinh sau khi đối tượng đã được đưa vào cấu trúc dữ liệu.

**2. Rollback khi thêm Ticket thất bại**

Cần kiểm thử `removeById()` trên Ticket vừa thêm, bao gồm việc gỡ liên kết với Invoice, Showtime và Seat.

**3. Rollback Invoice**

Invoice chỉ được xóa sau khi toàn bộ Ticket vừa thêm đã được xóa.

**4. Lỗi khi lưu nhiều TXT**

Các file có thể bị ghi một phần. Không được báo giao dịch thành công hoặc tự nhận dữ liệu đã được phục hồi.

**5. Hủy vé và thu hồi điểm**

Cần kiểm thử khi `TicketRepository::update()` đã thành công nhưng thao tác tiếp theo thất bại.

**6. Tương thích GUI**

`getAvailableSeats()` đổi từ `vector<Seat*>` sang `vector<const Seat*>`. GUI đang sử dụng kiểu cũ phải được kiểm tra trước khi chốt API.

**7. Trường hợp giá và điểm**

Phải đối chiếu giá từng vé, tổng tiền và điểm khi ghi TXT rồi load lại. Không được để giá Ticket và tổng Invoice khác nhau ngoài sai số được chấp nhận.

**8. Đối chiếu API và kiểm thử thực tế**

Mã nguồn đề xuất chưa được biên dịch. Các giả định về exception safety, liên kết và khả năng rollback chưa được xác nhận bằng test.

## 7. Kiểm thử

File dự kiến: `tests/test_booking_service.cpp`.

### 7.1. Phân quyền

- [ ] Chưa đăng nhập.
- [ ] Không có TICKET_SELL.
- [ ] Có TICKET_SELL.
- [ ] Có TICKET_SELL nhưng thiếu PRICING_VIEW.
- [ ] Không có TICKET_CANCEL.
- [ ] Có TICKET_CANCEL.
- [ ] Không dùng role cứng để cấp quyền.

### 7.2. Ghế và suất chiếu

- [ ] Showtime không tồn tại.
- [ ] Showtime CANCELLED.
- [ ] Showtime đã bắt đầu.
- [ ] Room không hoạt động.
- [ ] Ghế không tồn tại.
- [ ] Ghế không thuộc phòng.
- [ ] Ghế đã có Ticket SOLD.
- [ ] Ghế có Ticket CANCELLED.
- [ ] Chọn trùng ghế.
- [ ] Ghế STANDARD, VIP, COUPLE.

### 7.3. Tính giá

- [ ] REGULAR không thành viên.
- [ ] STUDENT không thành viên.
- [ ] REGULAR có thành viên.
- [ ] STUDENT có thành viên.
- [ ] Áp dụng giảm giá cao nhất.
- [ ] Không cộng dồn giảm giá.
- [ ] Tính điểm theo từng vé.
- [ ] Tổng tiền nhiều vé.
- [ ] Giá trị không hợp lệ.
- [ ] Giới hạn tràn điểm.

### 7.4. Tạo Booking

- [ ] Chưa xác nhận độ tuổi.
- [ ] Chưa xác nhận thanh toán.
- [ ] Bán một vé.
- [ ] Bán nhiều vé.
- [ ] Bán có thành viên.
- [ ] Bán không có thành viên.
- [ ] Sinh Invoice ID.
- [ ] Sinh Ticket ID không trùng.
- [ ] Liên kết Invoice–Ticket.
- [ ] Liên kết Invoice–Member.
- [ ] Cộng điểm chính xác.
- [ ] Lưu TXT và load lại.
- [ ] Lỗi thêm Invoice.
- [ ] Lỗi thêm Ticket đầu tiên.
- [ ] Lỗi thêm Ticket sau khi đã thêm vé khác.
- [ ] Rollback thành công.
- [ ] Rollback thất bại.
- [ ] Lỗi save Invoice.
- [ ] Lỗi save Ticket.
- [ ] Lỗi save Member.

### 7.5. Hủy vé

- [ ] Hủy Ticket SOLD hợp lệ.
- [ ] Hủy Ticket CANCELLED.
- [ ] Hủy sau giờ bắt đầu.
- [ ] Lý do không hợp lệ.
- [ ] Chưa xác nhận hoàn tiền.
- [ ] Ticket thiếu Invoice/Showtime/Seat.
- [ ] Member không tồn tại.
- [ ] Member không đủ điểm.
- [ ] Hoàn toàn bộ paidAmount.
- [ ] Thu hồi đúng pointsEarned.
- [ ] Không thay đổi Invoice.totalAmount.
- [ ] Ghế được bán lại sau khi hủy.
- [ ] Lỗi TicketRepository::update.
- [ ] Lỗi save Ticket.
- [ ] Lỗi save Member.
- [ ] Load lại dữ liệu sau khi hủy.

### 7.6. Hồi quy

- [ ] Không làm hỏng TicketRepository.
- [ ] Không làm hỏng InvoiceRepository.
- [ ] Không làm hỏng MemberRepository.
- [ ] Không làm hỏng PricingService.
- [ ] Không làm hỏng InvoiceService.
- [ ] Kiểm tra tích hợp GUI với API mới.

**Kết quả kiểm thử:** Chưa chạy.

Không ghi PASS/FAIL hoặc exit code trước khi biên dịch và thực thi.

## 8. Bàn giao

- [x] Đọc BookingService.h/.cpp cũ.
- [x] Đối chiếu IRepository và Repository liên quan.
- [x] Đối chiếu AGENTS.md.
- [x] Đối chiếu validation_rules.md.
- [x] Đối chiếu business_rules.md.
- [x] Xác định phạm vi refactor.
- [x] Viết mã nguồn `.h/.cpp` đề xuất.
- [x] Viết phần giải thích hàm.
- [ ] Giải quyết các giới hạn exception safety và rollback.
- [ ] Rà soát tương thích API với GUI.
- [ ] CHỐT MARKDOWN.
- [ ] Triển khai BookingService.h.
- [ ] Triển khai BookingService.cpp.
- [ ] Biên dịch.
- [ ] Chạy test.
- [ ] Đối chiếu code với Markdown 100%.
- [ ] Cập nhật tài liệu tiến độ.

**Kết luận:** BookingService đã có bản thiết kế refactor dựa trên code cũ. Chưa chốt, chưa triển khai và chưa hoàn thành kiểm thử.
