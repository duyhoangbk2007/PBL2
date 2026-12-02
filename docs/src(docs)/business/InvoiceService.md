# InvoiceService

> Trạng thái: G01 đã CHỐT MARKDOWN, triển khai khớp mã nguồn và kiểm thử trong phạm vi fake Repository ngày 02/12/2026; GUI chưa tích hợp API mới.

## 1. Tổng quan

`InvoiceService` thuộc tầng Business Logic, tra cứu hóa đơn và vé liên kết, lọc lịch sử, kiểm tra phạm vi quyền và suy ra trạng thái, tiền hoàn, tiền còn lại từ Ticket. API tra cứu vé liên kết G01 đã triển khai. Không CRUD, không đọc/ghi TXT trực tiếp.

Cơ sở: commit `002a353` nhánh `refactor/Kiet`, `business_rules.md` mục 1, 5, 6, thiết kế đã thống nhất.

File liên quan: `src/business/InvoiceService.h`, `src/business/InvoiceService.cpp`, `src/data_access/IRepository.h`, InvoiceRepository, TicketRepository, Invoice, Ticket, AuthService, DateTime, Validator.

## 2. Kiến trúc

```text
GUI --> InvoiceService --> AuthService
              |
              +--> IRepository<Invoice> <-- InvoiceRepository
              +--> IRepository<Ticket>  <-- TicketRepository
```

DIP qua interface, DI qua constructor; Service không sở hữu dependency hay con trỏ kết quả. Repository quản lý lưu trữ và liên kết; Service kiểm tra quyền và nghiệp vụ tính toán.

## 3. Thuộc tính và API

| Thuộc tính | Ý nghĩa |
|---|---|
| `IRepository<Invoice>& invoiceRepo` | Tra cứu hóa đơn |
| `IRepository<Ticket>& ticketRepo` | Đối chiếu vé |
| `AuthService& authService` | Kiểm tra quyền |

| Hàm private | Trách nhiệm |
|---|---|
| requireViewPermission | Yêu cầu ALL hoặc OWN |
| canViewInvoice | Kiểm tra phạm vi |
| findAccessibleInvoice | Tra cứu có kiểm tra quyền |
| requireInvoice | Bắt buộc tồn tại |
| getValidTickets | Thu thập và đối chiếu vé |
| calculateRefundAmount | Tính tiền hoàn dùng chung |

| Hàm public | Permission | Kết quả |
|---|---|---|
| findInvoiceById | ALL hoặc OWN | const Invoice* |
| getInvoiceTickets (G01, đã triển khai) | ALL hoặc OWN | vector<const Ticket*> |
| getInvoiceHistory | ALL hoặc OWN | vector<const Invoice*> |
| getInvoiceStatus | ALL hoặc OWN | InvoiceStatus |
| getRefundAmount | ALL hoặc OWN | double |
| getRemainingAmount | ALL hoặc OWN | double |

Một hàm tự do `compareInvoices` dùng cho sort. Constructor không yêu cầu quyền.

### Quy tắc nghiệp vụ

- ALL ưu tiên hơn OWN; không cấp quyền theo role. OWN chỉ xem hóa đơn do mình lập, tra mã cũ được nhưng lịch sử chỉ trong ngày hiện tại.
- Khoảng thời gian `[from, to)`; lọc staffId/memberId nếu khác rỗng; sắp xếp thời gian giảm dần, mã tăng dần khi bằng nhau.
- Tra mã không tồn tại trả nullptr; tính toán mã không tồn tại hoặc khoảng thời gian sai ném invalid_argument. Thiếu quyền, chưa load hoặc dữ liệu không nhất quán ném runtime_error.
- Trạng thái suy từ vé SOLD/CANCELLED; không lưu trạng thái riêng. Tiền còn lại = tổng gốc - tiền hoàn. Giữ sai số tuyệt đối hiện tại: 0.000001 cho từng vé, 0.00001 cho tổng.
- G01 trả tất cả vé liên kết hợp lệ của hóa đơn, gồm SOLD và CANCELLED; dùng `requireInvoice()` để áp dụng OWN/ALL và `getValidTickets()` để đối chiếu liên kết, trạng thái, tiền. Mã không tồn tại ném `invalid_argument`; thiếu quyền, Repository chưa load hoặc dữ liệu không nhất quán truyền lỗi hiện có. Không tự load/save, không thay đổi dữ liệu. Vector chứa con trỏ mượn `const Ticket*`; GUI không được chỉnh sửa dữ liệu qua con trỏ liên kết mà Model hiện còn trả về.

## 4. Mã nguồn đã triển khai và khớp Markdown

Hai khối mã dưới đây khớp 100% với `InvoiceService.h/.cpp` hiện tại; G01 chỉ thêm khai báo và định nghĩa `getInvoiceTickets()`, không đổi hàm cũ.

### 4.1. InvoiceService.h

```cpp
#ifndef INVOICE_SERVICE_H
#define INVOICE_SERVICE_H

#include <string>
#include <vector>
#include "../data_access/IRepository.h"
#include "../models/Invoice.h"
#include "../models/Ticket.h"
#include "AuthService.h"

enum class InvoiceStatus
{
    ACTIVE,
    PARTIALLY_CANCELLED,
    CANCELLED
};

class InvoiceService
{
private:
    IRepository<Invoice>& invoiceRepo;
    IRepository<Ticket>& ticketRepo;
    AuthService& authService;

    const User& requireViewPermission() const;
    bool canViewInvoice(const Invoice* invoice) const;
    Invoice* findAccessibleInvoice(const std::string& invoiceId);
    Invoice* requireInvoice(const std::string& invoiceId);
    std::vector<const Ticket*> getValidTickets(Invoice* invoice);
    double calculateRefundAmount(Invoice* invoice);

public:
    InvoiceService(IRepository<Invoice>& invoiceRepo,
                   IRepository<Ticket>& ticketRepo,
                   AuthService& authService);

    const Invoice* findInvoiceById(const std::string& invoiceId);
    std::vector<const Ticket*> getInvoiceTickets(const std::string& invoiceId);
    std::vector<const Invoice*> getInvoiceHistory(const std::string& from,
                                                  const std::string& to,
                                                  const std::string& staffId = "",
                                                  const std::string& memberId = "");
    InvoiceStatus getInvoiceStatus(const std::string& invoiceId);
    double getRefundAmount(const std::string& invoiceId);
    double getRemainingAmount(const std::string& invoiceId);
};

#endif
```

### 4.2. InvoiceService.cpp

```cpp
#include "InvoiceService.h"
#include "../utils/DateTime.h"
#include "../utils/Validator.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
using namespace std;

InvoiceService::InvoiceService(IRepository<Invoice>& invoiceRepo,
                               IRepository<Ticket>& ticketRepo,
                               AuthService& authService)
    : invoiceRepo(invoiceRepo),
      ticketRepo(ticketRepo),
      authService(authService)
{
}

const User& InvoiceService::requireViewPermission() const
{
    if (authService.hasPermission("INVOICE_VIEW_ALL"))
    {
        return authService.requirePermission("INVOICE_VIEW_ALL");
    }
    return authService.requirePermission("INVOICE_VIEW_OWN");
}

bool InvoiceService::canViewInvoice(const Invoice* invoice) const
{
    const User* user = authService.getCurrentUser();
    if (invoice == nullptr || user == nullptr)
    {
        return false;
    }
    if (authService.hasPermission("INVOICE_VIEW_ALL"))
    {
        return true;
    }
    return authService.hasPermission("INVOICE_VIEW_OWN") &&
           invoice->getStaffId() == user->getUserId();
}

Invoice* InvoiceService::findAccessibleInvoice(const string& invoiceId)
{
    requireViewPermission();
    if (!invoiceRepo.isLoaded())
    {
        throw runtime_error("Chua nap du lieu hoa don");
    }
    Invoice* invoice = invoiceRepo.findById(invoiceId);
    if (invoice == nullptr)
    {
        return nullptr;
    }
    if (!canViewInvoice(invoice))
    {
        throw runtime_error("Khong duoc xem hoa don cua nhan vien khac");
    }
    return invoice;
}

Invoice* InvoiceService::requireInvoice(const string& invoiceId)
{
    Invoice* invoice = findAccessibleInvoice(invoiceId);
    if (invoice == nullptr)
    {
        throw invalid_argument("Khong tim thay hoa don: " + invoiceId);
    }
    return invoice;
}

vector<const Ticket*> InvoiceService::getValidTickets(Invoice* invoice)
{
    if (!ticketRepo.isLoaded())
    {
        throw runtime_error("Chua nap du lieu ve");
    }
    vector<const Ticket*> tickets;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket == nullptr)
        {
            throw runtime_error("Du lieu ve khong nhat quan");
        }
        if (ticket->getInvoiceId() == invoice->getInvoiceId())
        {
            tickets.push_back(ticket);
        }
    }
    if (tickets.empty() || invoice->getTicketCount() != static_cast<int>(tickets.size()))
    {
        throw runtime_error("Hoa don khong co ve hoac lien ket ve khong nhat quan");
    }
    double paidTotal = 0;
    for (const Ticket* ticket : tickets)
    {
        if (ticket->getInvoice() != invoice ||
            ticket->getInvoiceId() != invoice->getInvoiceId() ||
            ticket->getShowtimeId() != invoice->getShowtimeId() ||
            !isfinite(ticket->getPaidAmount()) || ticket->getPaidAmount() < 0 ||
            !isfinite(ticket->getRefundAmount()) || ticket->getRefundAmount() < 0)
        {
            throw runtime_error("Du lieu ve khong nhat quan");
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
            throw runtime_error("Ve khong nam trong danh sach cua hoa don");
        }
        if (ticket->getStatus() == TicketStatus::SOLD)
        {
            if (ticket->getRefundAmount() != 0)
            {
                throw runtime_error("Ve dang ban co tien hoan");
            }
        }
        else if (ticket->getStatus() == TicketStatus::CANCELLED)
        {
            if (fabs(ticket->getRefundAmount() - ticket->getPaidAmount()) > 0.000001)
            {
                throw runtime_error("Tien hoan ve khong nhat quan");
            }
        }
        else
        {
            throw runtime_error("Trang thai ve khong hop le");
        }
        paidTotal += ticket->getPaidAmount();
    }
    if (!isfinite(invoice->getTotalAmount()) || invoice->getTotalAmount() < 0 ||
        !isfinite(paidTotal) ||
        fabs(paidTotal - invoice->getTotalAmount()) > 0.00001)
    {
        throw runtime_error("Tong tien hoa don khong khop voi cac ve");
    }
    return tickets;
}

double InvoiceService::calculateRefundAmount(Invoice* invoice)
{
    vector<const Ticket*> tickets = getValidTickets(invoice);
    double refund = 0;
    for (const Ticket* ticket : tickets)
    {
        if (ticket->getStatus() == TicketStatus::CANCELLED)
        {
            refund += ticket->getRefundAmount();
        }
    }
    if (!isfinite(refund) || refund > invoice->getTotalAmount() + 0.00001)
    {
        throw runtime_error("Tong tien hoan vuot tien hoa don");
    }
    return refund;
}

const Invoice* InvoiceService::findInvoiceById(const string& invoiceId)
{
    return findAccessibleInvoice(invoiceId);
}

vector<const Ticket*> InvoiceService::getInvoiceTickets(const string& invoiceId)
{
    Invoice* invoice = requireInvoice(invoiceId);
    return getValidTickets(invoice);
}

bool compareInvoices(const Invoice* first, const Invoice* second)
{
    if (first->getCreatedAt() != second->getCreatedAt())
    {
        return first->getCreatedAt() > second->getCreatedAt();
    }
    return first->getInvoiceId() < second->getInvoiceId();
}

vector<const Invoice*> InvoiceService::getInvoiceHistory(const string& from,
                                                        const string& to,
                                                        const string& staffId,
                                                        const string& memberId)
{
    const User& user = requireViewPermission();
    if (!invoiceRepo.isLoaded())
    {
        throw runtime_error("Chua nap du lieu hoa don");
    }
    if (!Validator::isValidDateTime(from) ||
        !Validator::isValidDateTime(to) ||
        !DateTime::isBefore(from, to))
    {
        throw invalid_argument("Khoang thoi gian khong hop le");
    }
    if (!authService.hasPermission("INVOICE_VIEW_ALL"))
    {
        string todayStart = DateTime::getCurrentDateTime().substr(0, 10) + "T00:00:00";
        string tomorrowStart = DateTime::addMinutes(todayStart, 24 * 60);
        if (from < todayStart || to > tomorrowStart)
        {
            throw invalid_argument("Chi duoc liet ke hoa don trong ngay hien tai");
        }
        if (!staffId.empty() && staffId != user.getUserId())
        {
            throw runtime_error("Khong duoc loc hoa don cua nhan vien khac");
        }
    }
    vector<const Invoice*> result;
    for (int i = 0; i < invoiceRepo.count(); i++)
    {
        const Invoice* invoice = invoiceRepo.getAt(i);
        if (invoice == nullptr || !Validator::isValidDateTime(invoice->getCreatedAt()))
        {
            throw runtime_error("Du lieu hoa don khong nhat quan");
        }
        if (invoice->getCreatedAt() < from || invoice->getCreatedAt() >= to ||
            !canViewInvoice(invoice) ||
            (!staffId.empty() && invoice->getStaffId() != staffId) ||
            (!memberId.empty() && invoice->getMemberId() != memberId))
        {
            continue;
        }
        result.push_back(invoice);
    }
    sort(result.begin(), result.end(), compareInvoices);
    return result;
}

InvoiceStatus InvoiceService::getInvoiceStatus(const string& invoiceId)
{
    Invoice* invoice = requireInvoice(invoiceId);
    vector<const Ticket*> tickets = getValidTickets(invoice);
    int soldCount = 0;
    int cancelledCount = 0;
    for (const Ticket* ticket : tickets)
    {
        if (ticket->getStatus() == TicketStatus::SOLD)
        {
            soldCount++;
        }
        else
        {
            cancelledCount++;
        }
    }
    if (cancelledCount == 0)
    {
        return InvoiceStatus::ACTIVE;
    }
    if (soldCount == 0)
    {
        return InvoiceStatus::CANCELLED;
    }
    return InvoiceStatus::PARTIALLY_CANCELLED;
}

double InvoiceService::getRefundAmount(const string& invoiceId)
{
    Invoice* invoice = requireInvoice(invoiceId);
    return calculateRefundAmount(invoice);
}

double InvoiceService::getRemainingAmount(const string& invoiceId)
{
    Invoice* invoice = requireInvoice(invoiceId);
    double refund = calculateRefundAmount(invoice);
    double remaining = invoice->getTotalAmount() - refund;
    if (!isfinite(remaining) || remaining < -0.00001)
    {
        throw runtime_error("Tien con lai cua hoa don khong hop le");
    }
    if (remaining < 0)
    {
        remaining = 0;
    }
    return remaining;
}
```

## 5. Giải thích từng hàm

### 5.1. Constructor

**Tổng quan:**

Nhận ba dependency bằng tham chiếu, không trả kết quả.

**Luồng hoạt động chi tiết:**

```text
Nhận dependency -> khởi tạo ba tham chiếu -> kết thúc
```

**Giải thích chi tiết từng đoạn code:**

Danh sách khởi tạo sau dấu `:` gắn từng thuộc tính với đối tượng được truyền vào. Không copy Repository, không load, không cấp phát. Các dependency phải sống lâu hơn Service.

### 5.2. requireViewPermission()

**Tổng quan:**

Không có tham số; trả const User& nếu có quyền xem, nếu không ném lỗi.

**Luồng hoạt động chi tiết:**

```text
Có ALL?
  Có -> requirePermission(ALL) -> User
  Không -> requirePermission(OWN) -> User hoặc exception
```

**Giải thích chi tiết từng đoạn code:**

`hasPermission` kiểm tra quyền thực tế; nhánh ALL ưu tiên phạm vi rộng. `requirePermission` kiểm tra đăng nhập và quyền, trả tham chiếu User. Không cần requireLogin riêng, không xét role.

### 5.3. canViewInvoice()

**Tổng quan:**

Nhận con trỏ hóa đơn; trả bool cho phạm vi xem.

**Luồng hoạt động chi tiết:**

```text
Lấy User -> null? -> false
  Có ALL? -> true
  Có OWN và staffId trùng UserId? -> true; ngược lại false
```

**Giải thích chi tiết từng đoạn code:**

`getCurrentUser` tra phiên hiện tại. Kiểm tra null trước dereference. `&&` yêu cầu đồng thời có OWN và mã người lập trùng mã tài khoản. Hàm không áp giới hạn ngày vì tra mã cũ được phép.

### 5.4. findAccessibleInvoice()

**Tổng quan:**

Nhận invoiceId; trả Invoice* nội bộ hoặc nullptr, ném lỗi nếu không đủ quyền/chưa load.

**Luồng hoạt động chi tiết:**

```text
Kiểm tra quyền -> loaded? không: exception
  Tìm ID -> null: nullptr
  Được xem? không: exception
  Trả invoice
```

**Giải thích chi tiết từng đoạn code:**

Kiểm tra quyền trước truy vấn. `findById` trả con trỏ mượn; không delete. `canViewInvoice` chặn truy cập hóa đơn ngoài phạm vi. Giữ con trỏ mutable nội bộ để gọi getTicketAt chưa const.

### 5.5. requireInvoice()

**Tổng quan:**

Nhận invoiceId; bắt buộc có hóa đơn hợp lệ về quyền.

**Luồng hoạt động chi tiết:**

```text
findAccessibleInvoice -> null? exception : invoice
```

**Giải thích chi tiết từng đoạn code:**

Dùng helper chung thay vì gọi public trả const. `invalid_argument` kèm mã giúp phân biệt đầu vào không tồn tại với lỗi quyền hoặc dữ liệu. Không bắt và nuốt exception.

### 5.6. getValidTickets()

**Tổng quan:**

Nhận Invoice* đã được requireInvoice xác nhận; trả vector<const Ticket*> hoặc runtime_error.

**Luồng hoạt động chi tiết:**

```text
TicketRepo loaded? không: exception
  Duyệt toàn bộ TicketRepo -> null: exception
  Lọc invoiceId -> vector
  Rỗng/sai số lượng? -> exception
  Duyệt vé: kiểm tra liên kết, tiền, trạng thái -> sai: exception
  Đối chiếu tổng paid -> sai: exception
  Trả vector
```

**Giải thích chi tiết từng đoạn code:**

`count/getAt` thay getByInvoice đã bỏ. Null ở bất kỳ vị trí nào bị chặn trước khi đọc mã. `push_back` lưu con trỏ mượn, không sao chép Ticket. `static_cast<int>` đổi kiểu size_t để so số lượng với getTicketCount. Vòng range-for kiểm tra con trỏ Invoice và hai mã, `isfinite` loại NaN/vô cực, so với 0 loại số âm. Vòng lặp bên trong tìm đúng địa chỉ vé trong danh sách Invoice, `break` dừng khi thấy; không thấy thì lỗi. SOLD phải refund bằng 0; CANCELLED dùng `fabs` so chênh lệch tuyệt đối với 0.000001; enum khác bị từ chối. `paidTotal` cộng mọi vé kể cả đã hủy, cuối cùng kiểm tra hữu hạn và sai số 0.00001 so tổng gốc. Không sửa hoặc giải phóng vé.

### 5.7. calculateRefundAmount()

**Tổng quan:**

Nhận Invoice* đã xác nhận; trả tổng hoàn double.

**Luồng hoạt động chi tiết:**

```text
getValidTickets -> cộng refund của CANCELLED
  Tổng không hữu hạn/vượt tổng gốc + sai số? -> exception
  Trả refund
```

**Giải thích chi tiết từng đoạn code:**

Vector chứa vé đã kiểm tra. Vòng range-for chỉ cộng vé CANCELLED; SOLD không đóng góp. Kiểm tra isfinite sau cộng để phát hiện tràn, giữ dung sai tổng 0.00001. Helper không kiểm tra quyền riêng vì chỉ gọi sau requireInvoice.

### 5.8. findInvoiceById()

**Tổng quan:**

Nhận mã, trả const Invoice* hoặc nullptr.

**Luồng hoạt động chi tiết:**

```text
findAccessibleInvoice -> trả con trỏ const
```

**Giải thích chi tiết từng đoạn code:**

Chuyển ngầm Invoice* sang const Invoice* khi trả về; không cast bỏ const, không tạo bản sao. Quyền và lỗi được xử lý ở helper.

### 5.8a. getInvoiceTickets() — G01 đã triển khai

**Tổng quan:**

Nhận `const string& invoiceId`; trả `vector<const Ticket*>` gồm cả vé SOLD và CANCELLED của hóa đơn. Mã không tồn tại ném `invalid_argument`; thiếu quyền, chưa load hoặc dữ liệu không nhất quán truyền exception từ helper. Không thay đổi dữ liệu.

**Luồng hoạt động chi tiết:**

```text
Nhận invoiceId
  -> requireInvoice: kiểm tra quyền OWN/ALL, InvoiceRepo đã load, hóa đơn tồn tại và được phép xem
     -> lỗi: truyền exception
  -> getValidTickets: kiểm tra TicketRepo đã load, liên kết, trạng thái và tiền từng vé
     -> lỗi: truyền exception
  -> trả vector<const Ticket*> gồm SOLD/CANCELLED
```

**Giải thích chi tiết từng đoạn code:**

`requireInvoice(invoiceId)` trả con trỏ `Invoice*` nội bộ đã kiểm tra quyền và sự tồn tại; biến `invoice` chỉ mượn đối tượng để gọi helper hiện có. `getValidTickets(invoice)` duyệt và đối chiếu toàn bộ vé, rồi trả vector chứa `const Ticket*`; `return` chuyển vector cho caller mà không sao chép Ticket. Hai helper tự truyền lỗi lên, nên hàm không bắt exception, không load/save và không sửa Invoice hoặc Ticket. Giữ hạn chế const hiện tại ở các con trỏ liên kết của Model; GUI không được dùng chúng để chỉnh sửa dữ liệu.

### 5.9. compareInvoices()

**Tổng quan:**

Nhận hai con trỏ không null; trả bool thứ tự cho sort.

**Luồng hoạt động chi tiết:**

```text
createdAt khác? -> thời gian lớn hơn đứng trước
  Bằng nhau -> invoiceId nhỏ hơn đứng trước
```

**Giải thích chi tiết từng đoạn code:**

Chuỗi DateTime chuẩn có thứ tự từ điển trùng thời gian. Dùng > cho ngày giảm dần, < cho mã tăng dần. Khi cả hai khóa bằng nhau trả false, phù hợp comparator strict weak ordering. Không sửa đối tượng.

### 5.10. getInvoiceHistory()

**Tổng quan:**

Nhận from/to và hai mã lọc tùy chọn; trả vector<const Invoice*>.

**Luồng hoạt động chi tiết:**

```text
Kiểm tra quyền/load/khoảng -> sai: exception
  Không ALL? -> kiểm tra ngày và staffId -> sai: exception
  Duyệt Invoice -> null/ngày sai: exception
  Ngoài khoảng/phạm vi/bộ lọc? -> continue
  Thêm kết quả -> sort -> trả vector
```

**Giải thích chi tiết từng đoạn code:**

`requireViewPermission` trả User hiện tại. Validator kiểm tra hai chuỗi và isBefore yêu cầu from < to. Với OWN, substr(0,10) lấy ngày, nối T00:00:00; addMinutes 1440 tính đầu ngày sau. Chặn from trước ngày hoặc to sau ngày; mã staff khác mình bị từ chối. Vòng count/getAt kiểm tra null và ngày trước lọc. Điều kiện `||` loại bản ghi trước from, từ to trở đi, ngoài quyền hoặc không khớp mã lọc khác rỗng. `continue` bỏ bản ghi; push_back lưu con trỏ. `sort` từ begin đến end dùng comparator, vector rỗng hợp lệ.

### 5.11. getInvoiceStatus()

**Tổng quan:**

Nhận mã; trả enum InvoiceStatus.

**Luồng hoạt động chi tiết:**

```text
requireInvoice -> getValidTickets -> đếm SOLD/CANCELLED
  cancelledCount == 0? -> ACTIVE
  soldCount == 0? -> CANCELLED
  Còn lại -> PARTIALLY_CANCELLED
```

**Giải thích chi tiết từng đoạn code:**

Hai biến đếm bắt đầu 0. Vòng range-for phân loại; else an toàn vì helper đã loại enum sai và hóa đơn rỗng. Hai nhánh return sớm phân biệt toàn SOLD và toàn CANCELLED; còn lại là hỗn hợp. Không lưu trạng thái.

### 5.12. getRefundAmount()

**Tổng quan:**

Nhận mã; trả tổng hoàn double.

**Luồng hoạt động chi tiết:**

```text
requireInvoice -> calculateRefundAmount -> trả kết quả
```

**Giải thích chi tiết từng đoạn code:**

Chỉ tra quyền và hóa đơn một lần. Helper kiểm tra vé và cộng tiền. Exception truyền lên caller.

### 5.13. getRemainingAmount()

**Tổng quan:**

Nhận mã; trả tiền còn lại double.

**Luồng hoạt động chi tiết:**

```text
requireInvoice -> calculateRefundAmount -> tổng gốc - hoàn
  Không hữu hạn hoặc < -0.00001? -> exception
  Âm nhỏ? -> 0
  Trả remaining
```

**Giải thích chi tiết từng đoạn code:**

Dùng cùng helper thay vì gọi lại public getRefundAmount. Phép trừ giữ công thức cũ. isfinite loại kết quả không hợp lệ; âm vượt dung sai báo lỗi, âm nhỏ do sai số được đưa về 0. Không cập nhật totalAmount.

## 6. Nội dung thay đổi và điểm cần chốt

- Sau G01: 3 thuộc tính, 6 private, 6 public, 1 constructor, 1 hàm tự do. Không thay Model, Repository, TXT hay Service khác.
- DIP/DI, Permission-only; ALL ưu tiên OWN. Không thêm giới hạn ngày cho tra mã.
- Hai kiểu trả public đổi sang const; caller GUI cần đồng bộ. Const không bảo đảm bất biến sâu vì Model vẫn có getter trả con trỏ mutable; không thay Model trong lượt này.
- Giữ comparator tự do và dung sai số thực cũ. Hai helper mới tránh lặp truy vấn và tính tiền hoàn.
- Duyệt toàn bộ TicketRepo; null ngoài hóa đơn đang xem cũng báo lỗi. Đối chiếu số lượng và membership giữ logic cũ, không phải kiểm toán toàn bộ dữ liệu hoặc phát hiện mọi trường hợp trùng con trỏ trong Repository giả. Giả định Repository thực bảo đảm ID duy nhất. Duyệt lồng và getAt trên danh sách liên kết có thể tốn thời gian.
- getValidTickets/calculateRefundAmount chỉ nhận Invoice* khác null từ requireInvoice. Tra cứu và lịch sử không yêu cầu TicketRepo đã load vì không tính toán vé.
- Không tự load/save, không chuyển quyền sở hữu con trỏ. Cả hai file nguồn hiện khớp 100% với mục 4; G01 đã biên dịch C++17 và kiểm thử trong phạm vi fake Repository ngày 02/12/2026.

## 7. Kiểm thử

Đã tạo `tests/test_invoice_service.cpp` sau khi CHỐT MARKDOWN và triển khai. Dùng C++17, UserRepository và bảng quyền thực với TXT tạm, fake IRepository cho Invoice/Ticket để mô phỏng dữ liệu lỗi. Không ghi dữ liệu vận hành.

| Nhóm | Trường hợp đã kiểm thử và cần kiểm thử bổ sung |
|---|---|
| DIP/DI | Mốc cũ: khởi tạo qua interface, kiểu trả const và 5 API; G01: đã kiểm tra kiểu `vector<const Ticket*>` |
| Quyền | Mốc cũ: chưa login, vô hiệu hóa, không quyền, ADMIN chỉ OWN, STAFF chỉ ALL, cả hai quyền với 5 API; G01: đã kiểm tra OWN xem hóa đơn mình/cũ, từ chối người khác, ALL, cả hai quyền, chưa đăng nhập và thiếu quyền |
| Tra mã | OWN xem mã cũ của mình, từ chối người khác; ALL xem mọi mã; thiếu ID trả null hoặc invalid_argument tùy API |
| Lịch sử | from inclusive, to exclusive; ngày sai, from >= to; OWN ngoài ngày hoặc lọc staff khác bị chặn; ALL nhiều ngày; lọc member/staff, rỗng, cùng giây sắp mã tăng |
| Load | InvoiceRepo chưa load; TicketRepo chưa load chỉ chặn tính toán; truy vấn vẫn hoạt động khi TicketRepo chưa load |
| Liên kết | Hóa đơn rỗng, số lượng lệch, null Ticket/Invoice, sai con trỏ Invoice, sai mã suất, vé không có trong danh sách liên kết |
| Tiền | NaN, infinity, âm, tổng lệch, SOLD có hoàn, CANCELLED hoàn sai, enum sai; sai số quanh hai ngưỡng; tổng hoàn vượt tổng gốc; âm nhỏ được clamp |
| Trạng thái | Toàn SOLD, hỗn hợp, toàn CANCELLED; tiền hoàn và còn lại tương ứng |
| Không ghi | Không gọi add/update/remove/save; tổng gốc và vé giữ nguyên |
| G01 — 16 test mới | Đã kiểm tra kiểu trả, quyền, hóa đơn cũ/không tồn tại, InvoiceRepo/TicketRepo chưa load, vé SOLD/CANCELLED đúng hóa đơn, vé rỗng/thiếu/sai liên kết, tổng tiền lệch và không gọi thao tác ghi; các nhánh lỗi khác của helper còn dựa vào test cũ |
| Hồi quy | Chạy riêng 8 Service trước đó, mốc 360 PASS, 0 FAIL theo báo cáo ngày 29/11/2026 |

Thứ tự nạp thực: Movie/Room trước Showtime; Room trước Seat; User/Member/Showtime trước Invoice; Showtime/Seat/Invoice trước Ticket. Hủy đối tượng theo thứ tự ngược. Auth cần User và bảng quyền đã load.

Biên dịch từng test với dependency cần thiết, loại main/GUI và Service chưa refactor không tương thích. Báo PASS/FAIL/Total/exit code từng test, tổng hồi quy và giới hạn chưa kiểm thử. Kết quả thực tế ngày 29/11/2026: biên dịch C++17 thành công; `tests/test_invoice_service.cpp` Passed: 34, Failed: 0, Total: 34. Hồi quy riêng cả 9 Service đạt 394 PASS, 0 FAIL; tất cả exit code 0. Giới hạn: chưa tích hợp InvoiceRepository/TicketRepository thực, chưa tạo được liên kết sai mã suất qua API Model và chưa kiểm tra chính xác tại hai ngưỡng sai số.

Kết quả G01 ngày 02/12/2026: `.h/.cpp` khớp 100% với mục 4; biên dịch C++17 thành công. `tests/test_invoice_service.cpp` đạt **50 PASS, 0 FAIL, TOTAL 50, exit code 0**, gồm **34 test cũ** và **16 test G01**. Hồi quy **11 Service: 489 PASS, 0 FAIL, TOTAL 489**, mọi exit code 0. G01 dùng fake `IRepository<Invoice/Ticket>`; chưa kiểm thử tích hợp với InvoiceRepository/TicketRepository thực hoặc lưu nạp TXT. Chưa tích hợp API này vào InvoiceHistoryView; chưa coi G01 hoàn thành toàn bộ luồng GUI.

## 8. Bàn giao

- [x] Rà soát và CHỐT MARKDOWN phiên bản trước G01.
- [x] Triển khai hai file nguồn khớp phần đã chốt trước G01, biên dịch cú pháp C++17 thành công ngày 29/11/2026 với các dependency cần thiết.
- [x] Viết và chạy `tests/test_invoice_service.cpp`: 34/34 PASS; hồi quy chín Service: 394/394 PASS, tất cả exit code 0.
- [x] Cập nhật tài liệu và tiến độ; hoàn thành InvoiceService trong phạm vi đã kiểm thử, ghi rõ ba giới hạn kiểm thử.
- [x] Rà soát hai khối mã nguồn: sau khi bỏ G01, `.h/.cpp` trong Markdown khớp nguyên văn với file hiện tại; bảng API, luồng và kế hoạch test thống nhất.
- [x] CHỐT MARKDOWN G01 và triển khai `.h/.cpp` khớp 100% với mục 4.
- [x] Biên dịch C++17; InvoiceService 50/50 PASS (34 cũ + 16 G01); hồi quy 11 Service 489/489 PASS, mọi exit code 0.
- [ ] Tích hợp G01 vào InvoiceHistoryView và kiểm thử với Repository thực, lưu nạp TXT trước khi nghiệm thu toàn bộ luồng GUI.
- [ ] Người dùng commit/push; tiếp theo BookingService.
