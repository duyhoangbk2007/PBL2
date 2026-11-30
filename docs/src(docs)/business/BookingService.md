# BookingService

> Trạng thái: DRAFT – CHƯA CHỐT MARKDOWN

## 1. Tổng quan

BookingService thuộc tầng Business Logic, điều phối bán vé, tính tiền, hủy vé, điểm thành viên và lưu giao dịch qua Repository. Cơ sở: mã nguồn commit `6d76def` nhánh `refactor/Kiet` và thiết kế bước 2 đã thống nhất. Không sửa Model, Repository, định dạng TXT hoặc Service khác.

## 2. Kiến trúc

```text
GUI --> BookingService --> AuthService
              |          --> PricingService
              +--> IRepository<Showtime>
              +--> IRepository<Seat>
              +--> IRepository<Ticket>
              +--> IRepository<Invoice>
              +--> IRepository<Member>
```

DIP qua interface, DI qua constructor, Permission-only. Repository sở hữu đối tượng sau add thành công; Service chịu trách nhiệm đối tượng chưa được nhận. Con trỏ truy vấn là con trỏ mượn. Service không đọc/ghi TXT trực tiếp.

## 3. Thuộc tính và API

| Thuộc tính | Ý nghĩa |
|---|---|
| showtimeRepo | Suất chiếu |
| seatRepo | Ghế, khóa roomId\|seatId |
| ticketRepo | Vé, trạng thái và rollback |
| invoiceRepo | Hóa đơn và rollback |
| memberRepo | Thành viên và lưu điểm |
| pricingService | Tính giá, giảm giá, điểm |
| authService | Phân quyền |
| storageFailed | Khóa giao dịch khi dữ liệu có thể không nhất quán |

Hai struct public giữ nguyên: BookingItem (ghế, loại vé), BookingSummary (giá thực trả từng vé, tổng tiền, tổng điểm). Struct private TicketCalculation giữ giá gốc, giảm giá, thực trả và điểm của từng vé.

| Private | Trách nhiệm |
|---|---|
| getBookableShowtime | Kiểm tra suất bán được |
| isSeatSold | Kiểm tra vé SOLD |
| calculateBookingDetails | Tính giá dùng chung |
| rollbackBooking | Hoàn tác RAM |
| ensureStorageAvailable | Kiểm tra khóa |
| saveBookingData | Lưu tuần tự |

| Public | Quyền | Kết quả |
|---|---|---|
| getAvailableSeats | TICKET_SELL | vector<const Seat*> |
| calculateBooking | TICKET_SELL + PRICING_VIEW | bool, summary |
| createBooking | TICKET_SELL + PRICING_VIEW | bool, invoiceId |
| cancelTicket | TICKET_CANCEL | bool |

Constructor không yêu cầu quyền. PRICING_VIEW được kiểm tra khi gọi PricingService. Không thêm API reset khóa.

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

    Showtime* getBookableShowtime(const std::string& showtimeId);
    bool isSeatSold(const std::string& showtimeId,
                    const std::string& seatId);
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
    void ensureStorageAvailable() const;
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
#include <limits>
#include <cmath>
#include <stdexcept>
#include <cstddef>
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

Showtime* BookingService::getBookableShowtime(const string& showtimeId)
{
    Showtime* showtime = showtimeRepo.findById(showtimeId);
    if (showtime == nullptr ||
        showtime->getStatus() != ShowtimeStatus::SCHEDULED ||
        !DateTime::isBefore(DateTime::getCurrentDateTime(), showtime->getStartAt()))
    {
        return nullptr;
    }
    Room* room = showtime->getRoom();
    if (room == nullptr || !room->isActive())
    {
        return nullptr;
    }
    return showtime;
}

bool BookingService::isSeatSold(const string& showtimeId,
                                const string& seatId)
{
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket == nullptr)
        {
            throw runtime_error("Du lieu ve khong nhat quan");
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
    Showtime* showtime = getBookableShowtime(showtimeId);
    if (showtime == nullptr || items.empty())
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
    for (size_t i = 0; i < items.size(); i++)
    {
        const BookingItem& item = items[i];
        const Seat* seat = seatRepo.findById(showtime->getRoomId() + "|" + item.seatId);
        if (seat == nullptr || isSeatSold(showtimeId, item.seatId))
        {
            return false;
        }
        for (size_t j = 0; j < i; j++)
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
        int points = pricingService.calculatePoints(paidAmount, isMember);
        if (!isfinite(paidAmount) || paidAmount < 0 ||
            !isfinite(calculated.totalAmount + paidAmount) ||
            points > numeric_limits<int>::max() - calculated.earnedPoints)
        {
            return false;
        }
        calculated.ticketPrices.push_back(paidAmount);
        calculated.totalAmount += paidAmount;
        calculated.earnedPoints += points;
        calculatedDetails.push_back({basePrice, basePrice - paidAmount, paidAmount, points});
    }
    summary.ticketPrices.swap(calculated.ticketPrices);
    summary.totalAmount = calculated.totalAmount;
    summary.earnedPoints = calculated.earnedPoints;
    details.swap(calculatedDetails);
    return true;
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
        for (size_t i = addedTicketIds.size(); i > 0; i--)
        {
            if (!ticketRepo.removeById(addedTicketIds[i - 1]))
            {
                throw runtime_error("Khong the rollback Ticket trong RAM");
            }
        }
        if (invoiceAdded && !invoiceRepo.removeById(invoiceId))
        {
            throw runtime_error("Khong the rollback Invoice trong RAM");
        }
    }
    catch (...)
    {
        storageFailed = true;
        throw;
    }
}

void BookingService::ensureStorageAvailable() const
{
    if (storageFailed)
    {
        throw runtime_error("Giao dich truoc that bai; can kiem tra lai du lieu");
    }
}

void BookingService::saveBookingData(bool saveInvoice, bool saveMember)
{
    try
    {
        if (saveInvoice && !invoiceRepo.save())
        {
            throw runtime_error("Khong the ghi file Invoice");
        }
        if (!ticketRepo.save())
        {
            throw runtime_error("Khong the ghi file Ticket");
        }
        if (saveMember && !memberRepo.save())
        {
            throw runtime_error("Khong the ghi file Member");
        }
    }
    catch (...)
    {
        storageFailed = true;
        throw;
    }
}

vector<const Seat*> BookingService::getAvailableSeats(const string& showtimeId)
{
    authService.requirePermission("TICKET_SELL");
    vector<const Seat*> result;
    if (!showtimeRepo.isLoaded() || !seatRepo.isLoaded() || !ticketRepo.isLoaded())
    {
        return result;
    }
    Showtime* showtime = getBookableShowtime(showtimeId);
    if (showtime == nullptr)
    {
        return result;
    }
    Room* room = showtime->getRoom();
    for (int i = 0; i < room->getSeatCount(); i++)
    {
        const Seat* seat = room->getSeatAt(i);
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
    summary = BookingSummary{};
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
    invoiceId.clear();
    const User& user = authService.requirePermission("TICKET_SELL");
    ensureStorageAvailable();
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
    Member* member = memberId.empty() ? nullptr : memberRepo.findById(memberId);
    if (!memberId.empty() && member == nullptr)
    {
        return false;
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
            return false;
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
            return false;
        }
        ticketIds.push_back(ticket->getTicketId());
    }
    vector<string> newTicketIds;
    for (size_t i = 0; i < items.size(); i++)
    {
        string ticketId = IdGenerator::generateNextId("TKT", ticketIds);
        newTicketIds.push_back(ticketId);
        ticketIds.push_back(ticketId);
    }
    string createdAt = DateTime::getCurrentDateTime();
    vector<string> addedTicketIds;
    addedTicketIds.reserve(items.size());
    bool invoiceAdded = false;
    bool ticketAddFailed = false;
    try
    {
        Invoice* invoice = new Invoice(newInvoiceId, showtimeId, user.getUserId(),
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
        invoiceAdded = true;
        for (size_t i = 0; i < items.size(); i++)
        {
            const TicketCalculation& detail = details[i];
            addedTicketIds.push_back(newTicketIds[i]);
            Ticket* ticket = nullptr;
            try
            {
                ticket = new Ticket(newTicketIds[i], newInvoiceId, showtimeId,
                                    items[i].seatId, items[i].ticketType,
                                    detail.basePrice, detail.discountAmount,
                                    detail.paidAmount, detail.pointsEarned,
                                    TicketStatus::SOLD, "", "", "", 0);
                if (!ticketRepo.add(ticket))
                {
                    delete ticket;
                    addedTicketIds.pop_back();
                    ticketAddFailed = true;
                    break;
                }
            }
            catch (...)
            {
                delete ticket;
                addedTicketIds.pop_back();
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
    invoiceId.swap(newInvoiceId);
    return true;
}

bool BookingService::cancelTicket(const string& ticketId,
                                  const string& reason,
                                  bool refundConfirmed)
{
    const User& user = authService.requirePermission("TICKET_CANCEL");
    ensureStorageAvailable();
    if (!showtimeRepo.isLoaded() || !seatRepo.isLoaded() ||
        !ticketRepo.isLoaded() || !invoiceRepo.isLoaded() || !memberRepo.isLoaded())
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
    if (invoice == nullptr || showtime == nullptr || ticket->getSeat() == nullptr ||
        invoiceRepo.findById(ticket->getInvoiceId()) != invoice ||
        showtimeRepo.findById(ticket->getShowtimeId()) != showtime ||
        invoice->getShowtimeId() != ticket->getShowtimeId())
    {
        return false;
    }
    bool linkedToInvoice = false;
    for (int i = 0; i < invoice->getTicketCount(); i++)
    {
        if (invoice->getTicketAt(i) == ticket)
        {
            linkedToInvoice = true;
            break;
        }
    }
    if (!linkedToInvoice)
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
    Ticket newValues(ticket->getTicketId(), ticket->getInvoiceId(),
                     ticket->getShowtimeId(), ticket->getSeatId(),
                     ticket->getTicketType(), ticket->getBasePrice(),
                     ticket->getDiscountAmount(), ticket->getPaidAmount(),
                     ticket->getPointsEarned(), TicketStatus::CANCELLED,
                     cancelledAt, user.getUserId(), reason, ticket->getPaidAmount());
    try
    {
        if (!ticketRepo.update(newValues))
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

**Tổng quan:**

Nhận 7 dependency bằng tham chiếu, không sở hữu chúng.

**Luồng hoạt động chi tiết:**

```text
Nhận dependency --> Khởi tạo tham chiếu --> Kết thúc
```

**Giải thích chi tiết từng đoạn code:**

`IRepository<T>&` cho phép truyền repo thực hoặc fake. Danh sách sau dấu `:` khởi tạo từng tham chiếu tương ứng, không sao chép repository. Thân rỗng vì không load dữ liệu; storageFailed mặc định false trong header.

### 5.2. getBookableShowtime

**Tổng quan:**

Nhận mã suất, trả con trỏ mượn nếu bán được. Caller kiểm tra load trước.

**Luồng hoạt động chi tiết:**

```text
Tìm suất --> Không tồn tại / sai trạng thái / đã bắt đầu? -- Có --> nullptr
    | Không
    v
Phòng null hoặc inactive? -- Có --> nullptr
    | Không
    v
return showtime
```

**Giải thích chi tiết từng đoạn code:**

findById tìm theo mã. `||` short-circuit tránh dereference null. isBefore kiểm tra nghiêm ngặt trước giờ bắt đầu. getRoom lấy liên kết; phòng không hoạt động bị loại. Trả con trỏ gốc, không cấp phát.

### 5.3. isSeatSold

**Tổng quan:**

Kiểm tra ghế có vé SOLD trong đúng suất; caller kiểm tra load.

**Luồng hoạt động chi tiết:**

```text
Duyệt vé --> null? -- Có --> throw
    | Không
    v
Khớp suất, ghế, SOLD? -- Có --> true
    | Không --> vé tiếp theo
Hết vé --> false
```

**Giải thích chi tiết từng đoạn code:**

count/getAt thuộc interface. const Ticket* chỉ đọc. Null báo lỗi dữ liệu. Ba điều kiện && phải đồng thời đúng; CANCELLED không chiếm ghế. Trả sớm khi thấy SOLD; không phải hàm kiểm tra toàn bộ tính nhất quán.

### 5.4. calculateBookingDetails

**Tổng quan:**

Tính giá và điểm một lần mỗi vé; output mặc định khi thất bại, không ghi dữ liệu.

**Luồng hoạt động chi tiết:**

```text
Reset output --> Repo đã load? -- Không --> false
    | Có
    v
Suất, items, member hợp lệ? -- Không --> false
    | Có
    v
Duyệt items --> Ghế hợp lệ, chưa bán, không trùng, loại hợp lệ? -- Không --> false
    | Có
    v
Tính giá và điểm --> Tràn / không hữu hạn? -- Có --> false
    | Không --> Tích lũy tạm --> item tiếp theo
Hết items --> Chuyển kết quả --> true
```

**Giải thích chi tiết từng đoạn code:**

Reset hai output trước kiểm tra. Kiểm tra bốn repo cần thiết, helper kiểm tra suất; items rỗng bị loại. memberId rỗng nghĩa là khách thường; mã khác rỗng phải tồn tại. Hai biến tạm tránh kết quả dở dang. size_t phù hợp kiểu kích thước vector. Khóa ghế ghép roomId|seatId; kiểm tra SOLD và vòng j chỉ duyệt các lựa chọn trước i. Chỉ chấp nhận REGULAR/STUDENT. Bốn lời gọi PricingService kiểm tra quyền PRICING_VIEW và tính giá, giảm, thực trả, điểm. isfinite loại NaN/vô cực; phép trừ max - tổng điểm tránh tràn int. push_back giữ thứ tự; cộng tổng và điểm. Lưu discountAmount = basePrice - paidAmount như code tạo Ticket cũ để giữ cách làm tròn. swap chuyển vector không cần sao chép/cấp phát, sau đó gán hai số và trả true.

### 5.5. rollbackBooking

**Tổng quan:**

Hoàn tác đúng các đối tượng vừa thêm trước khi ghi TXT.

**Luồng hoạt động chi tiết:**

```text
Khôi phục điểm --> Xóa vé theo thứ tự ngược --> Xóa hóa đơn nếu đã thêm
Bất kỳ lỗi nào --> storageFailed = true --> throw
```

**Giải thích chi tiết từng đoạn code:**

member có thể null. Vòng i từ size về 1 tránh underflow và truy cập i-1. removeById giải phóng đối tượng và liên kết qua repo; không delete lần nữa. Chỉ xóa Invoice sau vé. catch (...) bắt cả false chuyển thành runtime_error và exception từ repo; khóa instance rồi throw lại. Không tự thử rollback lần hai.

### 5.6. ensureStorageAvailable

**Tổng quan:**

Chặn giao dịch thay đổi dữ liệu nếu instance đã bị khóa.

**Luồng hoạt động chi tiết:**

```text
storageFailed? -- Có --> throw
    | Không --> Kết thúc
```

**Giải thích chi tiết từng đoạn code:**

const không sửa thuộc tính. Nếu cờ true thì ném runtime_error; nếu false kết thúc bình thường. Không reset cờ tự động.

### 5.7. saveBookingData

**Tổng quan:**

Lưu Invoice tùy chọn, Ticket bắt buộc, Member tùy chọn.

**Luồng hoạt động chi tiết:**

```text
saveInvoice? -- Có --> save Invoice
    v
save Ticket --> saveMember? -- Có --> save Member
    v
Kết thúc
Bất kỳ save false/throw --> khóa --> throw
```

**Giải thích chi tiết từng đoạn code:**

&& bỏ qua save nếu cờ false. Mỗi save false chuyển thành runtime_error. Thứ tự Invoice, Ticket, Member như cũ. catch khóa khi bất kỳ thao tác ghi thất bại; không rollback vì file có thể đã đổi. Không đảm bảo atomicity.

### 5.8. getAvailableSeats

**Tổng quan:**

Trả danh sách con trỏ ghế chỉ đọc, không sở hữu; quyền TICKET_SELL.

**Luồng hoạt động chi tiết:**

```text
Quyền? -- Không --> throw
Repo load và suất hợp lệ? -- Không --> rỗng
Duyệt ghế --> khác null và chưa bán? -- Có --> thêm
Hết ghế --> return result
```

**Giải thích chi tiết từng đoạn code:**

requirePermission kiểm tra quyền trước. Vector ban đầu rỗng; thiếu load hoặc suất không bán được trả rỗng. Room đã được helper kiểm tra. Duyệt liên kết ghế, bỏ null như code cũ; chỉ thêm ghế chưa SOLD. Không delete con trỏ kết quả.

### 5.9. calculateBooking

**Tổng quan:**

Tính thử giá, không thay đổi RAM nghiệp vụ hay TXT.

**Luồng hoạt động chi tiết:**

```text
Reset summary --> Kiểm tra quyền --> Tính chi tiết --> Trả bool
```

**Giải thích chi tiết từng đoạn code:**

Reset trước kiểm tra quyền để không giữ kết quả cũ. details là vector cục bộ chỉ phục vụ helper. Trả trực tiếp bool của helper; exception truyền ra caller. PRICING_VIEW được PricingService kiểm tra.

### 5.10. createBooking

**Tổng quan:**

Bán vé với xác nhận tuổi/thanh toán; output mã hóa đơn chỉ khi lưu thành công.

**Luồng hoạt động chi tiết:**

```text
Reset ID --> Quyền + khóa --> Xác nhận và load --> Tính chi tiết
    | sai --> false
    v
Kiểm tra điểm --> Sinh ID --> Thêm Invoice --> Thêm Ticket --> Cộng điểm
    | add false/throw --> rollback (nếu đã thêm) --> false/throw
    v
Lưu TXT --> lỗi? -- Có --> khóa + throw (không rollback)
    | Không
    v
Gán ID --> true
```

**Giải thích chi tiết từng đoạn code:**

clear reset output. requirePermission trả User tham chiếu để lấy mã người bán. ensureStorageAvailable chặn giao dịch lỗi trước. Kiểm tra xác nhận và Invoice load; helper kiểm tra bốn repo còn lại và tính giá. Tìm Member nếu có, giữ oldPoints và kiểm tra giới hạn int. Hai vòng thu mã hiện hữu; null trả false. IdGenerator sinh INV và từng TKT, thêm mã mới vào danh sách để không trùng trong cùng giao dịch. createdAt lấy một lần. reserve giảm cấp phát vector; hai cờ theo dõi ownership và lỗi add. new Invoice cấp phát; add false/throw thì delete vì repo chưa nhận ownership. Sau add thành công đặt invoiceAdded. Mỗi vé dùng detail đã tính, ghi ID theo dõi trước new để nếu push_back lỗi chưa tạo vé. ticket khởi tạo null để delete an toàn nếu new ném lỗi. Vé SOLD có thông tin hủy rỗng, hoàn tiền 0. Nếu add false, delete và pop ID chưa được nhận, đặt cờ và break. Nếu exception, delete và pop rồi throw. Chỉ cộng điểm khi mọi vé đã thêm. catch ngoài rollback các ID thành công rồi ném lại; nhánh false rollback ngoài try tránh rollback hai lần. saveBookingData nằm ngoài khối rollback. swap chuyển mã ra output không cấp phát sau khi đã ghi thành công.

### 5.11. cancelTicket

**Tổng quan:**

Hủy vé SOLD trước giờ chiếu, hoàn tiền thực trả, thu hồi điểm; quyền TICKET_CANCEL.

**Luồng hoạt động chi tiết:**

```text
Quyền + khóa --> Repo load --> Xác nhận và lý do --> Vé SOLD
    v
Kiểm tra liên kết --> Kiểm tra thời gian --> Kiểm tra member/điểm
    | sai --> false
    v
Tạo Ticket tạm --> update false? -- Có --> false
    | Không
    v
Trừ điểm --> Lưu Ticket/Member --> true
Exception khi update/trừ điểm/lưu --> khóa + throw
```

**Giải thích chi tiết từng đoạn code:**

requirePermission không xét role; kiểm tra khóa và năm repo. Validator kiểm tra lý do, refundConfirmed bắt buộc. findById và SOLD loại vé không tồn tại/đã hủy. Lấy Invoice, Showtime, Seat liên kết; so sánh con trỏ với repo và mã suất của hóa đơn. Duyệt danh sách vé Invoice để xác nhận chính con trỏ Ticket; break khi thấy. cancelledAt phải trước giờ chiếu và không trước lúc lập hóa đơn. Nếu có memberId, member phải tồn tại, khớp liên kết và đủ điểm; nếu không có mã thì liên kết phải null. Ticket tạm giữ nguyên mọi trường lịch sử, chỉ đổi trạng thái và thông tin hủy; tiền hoàn bằng paidAmount. update thực hiện markCancelled trong repo, false không trừ điểm. setPoints trừ đúng điểm lịch sử. catch khóa nếu update hoặc trừ điểm ném lỗi vì RAM có thể đã đổi, không cố đảo CANCELLED thành SOLD (repo không hỗ trợ). saveBookingData(false, ...) không lưu Invoice vì tổng gốc không đổi.

## 6. Nội dung thay đổi và điểm cần chốt

- 8 thuộc tính, 2 struct public, 1 struct private, 6 private, 4 public, 1 constructor.
- Thay API cũ bằng interface; rollback chỉ xóa ID vừa thêm trước khi lưu. Không xóa lịch sử.
- Giữ công thức và cách lưu discountAmount của code cũ (giá gốc trừ thực trả), tránh khác biệt làm tròn. Dùng swap để chuyển output không cấp phát sau giao dịch.
- Bổ sung khóa khi exception trong update vé hoặc trừ điểm thành viên, vì không có API đảo trạng thái CANCELLED. Đây là biện pháp phòng vệ bổ sung cần duyệt khi chốt.
- Giữ setPoints trực tiếp vì MemberRepository::update không cho đổi điểm. Không thêm quyền MEMBER_UPDATE cho nghiệp vụ bán/hủy.
- Không thay đổi kiểm tra thời gian cũ: có thể có khoảng cách giữa kiểm tra suất và lúc tạo hóa đơn; chưa xử lý đồng thời nhiều giao dịch. Cần kiểm tra biên thời gian khi test.
- Lưu TXT tuần tự không nguyên tử; khóa chỉ tồn tại trên instance hiện tại. Không tự phục hồi file đã ghi dở, không rollback RAM sau khi bắt đầu save. Cần kiểm tra dữ liệu trước khi khởi động lại giao dịch.
- GUI cần thích nghi vector<const Seat*>. Chưa sửa GUI.

## 7. Kiểm thử

Tạo `tests/test_booking_service.cpp` sau khi chốt và triển khai. Ưu tiên repo thực với TXT tạm; fake để mô phỏng false/exception và kiểm tra thứ tự gọi. Không dùng dữ liệu thật.

| Nhóm | Ca cần kiểm tra |
|---|---|
| Quyền | Chưa login, thiếu TICKET_SELL, thiếu PRICING_VIEW, STAFF có TICKET_CANCEL, ADMIN thiếu quyền |
| Ghế | Repo chưa load, suất không tồn tại, CANCELLED, đã bắt đầu, phòng inactive, SOLD cùng suất, SOLD khác suất, CANCELLED, null Ticket, const output |
| Tính giá | Items rỗng, ghế sai phòng, trùng ghế, loại sai, member sai, khách thường/thành viên/sinh viên, giảm giá lớn nhất, điểm từng vé, tràn tổng/điểm, output reset |
| Bán vé | Thiếu xác nhận, ID mới và nhiều vé, liên kết, tổng tiền, điểm, lưu đúng thứ tự, đọc lại TXT |
| Rollback | Invoice add false/throw, Ticket đầu hoặc sau add false/throw, xóa ngược, khôi phục điểm, không save, remove false/throw khóa giao dịch |
| Lưu lỗi | Invoice/Ticket/Member save false và throw, không rollback sau save, ID rỗng, chặn bán/hủy tiếp |
| Hủy | Vé sai mã, đã hủy, sát giờ bắt đầu, trước giờ lập, lý do sai, chưa xác nhận, liên kết sai, thiếu điểm, update false/throw, hoàn đúng tiền, thu hồi điểm, ghế bán lại, không lưu Invoice |
| Hồi quy | Chạy 9 test Service đã hoàn thành (394 PASS trước đó) và test mới; báo từng exit code |

Biên dịch C++17 theo dependency cần thiết, không sửa ReportService chưa refactor. Ghi kết quả thực tế và giới hạn; chưa có kết quả tại thời điểm DRAFT.

## 8. Bàn giao

Đường dẫn đích: `docs/src(docs)/business/BookingService.md`. Sau CHỐT MARKDOWN, triển khai đúng hai khối code mục 4 vào `src/business/BookingService.h` và `.cpp`; kiểm tra biên dịch, viết test và hồi quy, cập nhật docs tiến độ, sau đó người dùng commit/push. Không tự ý thay đổi thiết kế đã chốt.
