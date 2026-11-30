# ShowtimeService

> Trạng thái: CHỐT MARKDOWN — đã triển khai và hoàn thành trong phạm vi kiểm thử ngày 29/11/2026.

## 1. Tổng quan

`ShowtimeService` thuộc tầng Business Logic, quản lý suất chiếu, phân quyền, lịch phát hành, thời lượng và bảo vệ lịch sử Ticket/Invoice. Repository quản lý CRUD, TXT, tham chiếu Movie/Room và trùng lịch.

Cơ sở: commit `04b93e6` nhánh `refactor/Kiet`, `business_rules.md` mục 2, thiết kế đã thống nhất.

File liên quan: `src/business/ShowtimeService.h`, `src/business/ShowtimeService.cpp`, `src/data_access/IRepository.h`, các Model/Repository Showtime, Movie, Ticket, Invoice, AuthService, DateTime, Validator, IdGenerator.

## 2. Kiến trúc

```text
GUI --> ShowtimeService --> AuthService
                |
                +--> IRepository<Showtime> <-- ShowtimeRepository
                +--> IRepository<Movie>    <-- MovieRepository
                +--> IRepository<Ticket>   <-- TicketRepository
                +--> IRepository<Invoice>  <-- InvoiceRepository
```

DIP qua interface, DI qua constructor; không sở hữu dependency. ShowtimeRepository vẫn phụ thuộc Movie/Room để kiểm tra tồn tại, hoạt động và khoảng nghỉ 15 phút. Service không đọc ghi TXT trực tiếp.

## 3. Thuộc tính và API

| Thuộc tính | Ý nghĩa |
|---|---|
| `IRepository<Showtime>& showtimeRepo` | CRUD suất |
| `IRepository<Movie>& movieRepo` | Lịch phát hành, thời lượng |
| `IRepository<Ticket>& ticketRepo` | Lịch sử vé |
| `IRepository<Invoice>& invoiceRepo` | Lịch sử hóa đơn |
| `AuthService& authService` | Permission |

| Hàm public | Permission | Kết quả |
|---|---|---|
| load | Không | bool |
| save | Không | bool |
| addShowtime | SHOWTIME_ADD | bool |
| updateShowtime | SHOWTIME_UPDATE | bool |
| cancelShowtime | SHOWTIME_CANCEL | bool |
| removeShowtime | SHOWTIME_DELETE | bool |
| findShowtimeById | SHOWTIME_VIEW | const Showtime* |
| getShowtimeAt | SHOWTIME_VIEW | const Showtime* |
| getShowtimeCount | SHOWTIME_VIEW | int |

Bốn helper private: `isValidSchedule`, `hasTicketHistory`, `hasSoldTicket`, `hasInvoiceHistory`.

### Quy tắc nghiệp vụ

- Thêm/sửa: SCHEDULED, giờ bắt đầu tương lai, ngày chiếu trong khoảng phát hành (bao gồm hai đầu), kết thúc bằng bắt đầu cộng thời lượng phim. Repository kiểm tra phim/phòng hoạt động và trùng lịch.
- Sửa: suất cũ chưa bắt đầu, chưa từng có Ticket; chặn cả update không đổi dữ liệu khi có vé.
- Hủy: suất SCHEDULED chưa bắt đầu, không còn SOLD; giữ toàn bộ trường khác, không hủy vé hàng loạt.
- Xóa: không có Ticket bất kể trạng thái và không có Invoice tham chiếu; không bắt buộc hủy trước hoặc giới hạn thời gian.
- Thiếu quyền ném exception; điều kiện nghiệp vụ không đạt trả false; liên kết lịch sử sai ném runtime_error. Không tự save.

## 4. Mã nguồn đã chốt

### 4.1. ShowtimeService.h

```cpp
#ifndef SHOWTIME_SERVICE_H
#define SHOWTIME_SERVICE_H

#include <string>
#include "../data_access/IRepository.h"
#include "../models/Showtime.h"
#include "../models/Movie.h"
#include "../models/Ticket.h"
#include "../models/Invoice.h"
#include "AuthService.h"

class ShowtimeService
{
private:
    IRepository<Showtime>& showtimeRepo;
    IRepository<Movie>& movieRepo;
    IRepository<Ticket>& ticketRepo;
    IRepository<Invoice>& invoiceRepo;
    AuthService& authService;

    bool isValidSchedule(const Showtime& showtime);
    bool hasTicketHistory(const std::string& showtimeId);
    bool hasSoldTicket(const std::string& showtimeId);
    bool hasInvoiceHistory(const std::string& showtimeId);

public:
    ShowtimeService(IRepository<Showtime>& showtimeRepo,
                    IRepository<Movie>& movieRepo,
                    IRepository<Ticket>& ticketRepo,
                    IRepository<Invoice>& invoiceRepo,
                    AuthService& authService);
    bool load();
    bool save();
    bool addShowtime(Showtime* showtime);
    bool updateShowtime(const Showtime& newValues);
    bool cancelShowtime(const std::string& showtimeId);
    bool removeShowtime(const std::string& showtimeId);
    const Showtime* findShowtimeById(const std::string& showtimeId);
    const Showtime* getShowtimeAt(int index);
    int getShowtimeCount();
};

#endif
```

### 4.2. ShowtimeService.cpp

```cpp
#include "ShowtimeService.h"
#include "../utils/DateTime.h"
#include "../utils/IdGenerator.h"
#include "../utils/Validator.h"
#include <stdexcept>
#include <vector>
using namespace std;

ShowtimeService::ShowtimeService(IRepository<Showtime>& showtimeRepo,
                                 IRepository<Movie>& movieRepo,
                                 IRepository<Ticket>& ticketRepo,
                                 IRepository<Invoice>& invoiceRepo,
                                 AuthService& authService)
    : showtimeRepo(showtimeRepo),
      movieRepo(movieRepo),
      ticketRepo(ticketRepo),
      invoiceRepo(invoiceRepo),
      authService(authService)
{
}

bool ShowtimeService::isValidSchedule(const Showtime& showtime)
{
    const Movie* movie = movieRepo.findById(showtime.getMovieId());
    if (movie == nullptr)
    {
        return false;
    }
    const string& startAt = showtime.getStartAt();
    if (!Validator::isValidDateTime(startAt) ||
        !DateTime::isBefore(DateTime::getCurrentDateTime(), startAt))
    {
        return false;
    }
    string showDate = startAt.substr(0, 10);
    if (showDate < movie->getReleaseDate() ||
        showDate > movie->getEndDate())
    {
        return false;
    }
    string expectedEnd = DateTime::addMinutes(startAt, movie->getDurationMinutes());
    return showtime.getEndAt() == expectedEnd;
}

bool ShowtimeService::hasTicketHistory(const string& showtimeId)
{
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* item = ticketRepo.getAt(i);
        if (item == nullptr)
        {
            throw runtime_error("Du lieu Ticket khong hop le");
        }
        const Showtime* linked = showtimeRepo.findById(item->getShowtimeId());
        if (linked == nullptr || linked != item->getShowtime())
        {
            throw runtime_error("Lien ket Ticket-Showtime khong hop le");
        }
        if (item->getShowtimeId() == showtimeId)
        {
            return true;
        }
    }
    return false;
}

bool ShowtimeService::hasSoldTicket(const string& showtimeId)
{
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* item = ticketRepo.getAt(i);
        if (item == nullptr)
        {
            throw runtime_error("Du lieu Ticket khong hop le");
        }
        const Showtime* linked = showtimeRepo.findById(item->getShowtimeId());
        if (linked == nullptr || linked != item->getShowtime())
        {
            throw runtime_error("Lien ket Ticket-Showtime khong hop le");
        }
        if (item->getStatus() != TicketStatus::SOLD &&
            item->getStatus() != TicketStatus::CANCELLED)
        {
            throw runtime_error("Trang thai Ticket khong hop le");
        }
        if (item->getShowtimeId() == showtimeId &&
            item->getStatus() == TicketStatus::SOLD)
        {
            return true;
        }
    }
    return false;
}

bool ShowtimeService::hasInvoiceHistory(const string& showtimeId)
{
    for (int i = 0; i < invoiceRepo.count(); i++)
    {
        const Invoice* item = invoiceRepo.getAt(i);
        if (item == nullptr)
        {
            throw runtime_error("Du lieu Invoice khong hop le");
        }
        const Showtime* linked = showtimeRepo.findById(item->getShowtimeId());
        if (linked == nullptr || linked != item->getShowtime())
        {
            throw runtime_error("Lien ket Invoice-Showtime khong hop le");
        }
        if (item->getShowtimeId() == showtimeId)
        {
            return true;
        }
    }
    return false;
}

bool ShowtimeService::load()
{
    return showtimeRepo.load();
}

bool ShowtimeService::save()
{
    return showtimeRepo.save();
}

bool ShowtimeService::addShowtime(Showtime* showtime)
{
    authService.requirePermission("SHOWTIME_ADD");
    if (!showtimeRepo.isLoaded() || !movieRepo.isLoaded() ||
        showtime == nullptr)
    {
        return false;
    }
    if (showtime->getStatus() != ShowtimeStatus::SCHEDULED ||
        !isValidSchedule(*showtime))
    {
        return false;
    }
    vector<string> existingIds;
    for (int i = 0; i < showtimeRepo.count(); i++)
    {
        const Showtime* current = showtimeRepo.getAt(i);
        if (current == nullptr)
        {
            return false;
        }
        existingIds.push_back(current->getShowtimeId());
    }
    string showtimeId = IdGenerator::generateNextId("SHW", existingIds);
    Showtime* newShowtime = new Showtime(showtimeId,
                                         showtime->getMovieId(),
                                         showtime->getRoomId(),
                                         showtime->getStartAt(),
                                         showtime->getEndAt(),
                                         showtime->getStatus());
    try
    {
        if (!showtimeRepo.add(newShowtime))
        {
            delete newShowtime;
            return false;
        }
    }
    catch (...)
    {
        delete newShowtime;
        throw;
    }
    return true;
}

bool ShowtimeService::updateShowtime(const Showtime& newValues)
{
    authService.requirePermission("SHOWTIME_UPDATE");
    if (!showtimeRepo.isLoaded() || !movieRepo.isLoaded() ||
        !ticketRepo.isLoaded())
    {
        return false;
    }
    const Showtime* current = showtimeRepo.findById(newValues.getShowtimeId());
    if (current == nullptr ||
        current->getStatus() != ShowtimeStatus::SCHEDULED ||
        newValues.getStatus() != ShowtimeStatus::SCHEDULED)
    {
        return false;
    }
    if (!DateTime::isBefore(DateTime::getCurrentDateTime(), current->getStartAt()) ||
        hasTicketHistory(current->getShowtimeId()) ||
        !isValidSchedule(newValues))
    {
        return false;
    }
    return showtimeRepo.update(newValues);
}

bool ShowtimeService::cancelShowtime(const string& showtimeId)
{
    authService.requirePermission("SHOWTIME_CANCEL");
    if (!showtimeRepo.isLoaded() || !ticketRepo.isLoaded())
    {
        return false;
    }
    const Showtime* current = showtimeRepo.findById(showtimeId);
    if (current == nullptr || current->getStatus() != ShowtimeStatus::SCHEDULED)
    {
        return false;
    }
    if (!DateTime::isBefore(DateTime::getCurrentDateTime(), current->getStartAt()) ||
        hasSoldTicket(showtimeId))
    {
        return false;
    }
    Showtime newValues(current->getShowtimeId(),
                       current->getMovieId(),
                       current->getRoomId(),
                       current->getStartAt(),
                       current->getEndAt(),
                       ShowtimeStatus::CANCELLED);
    return showtimeRepo.update(newValues);
}

bool ShowtimeService::removeShowtime(const string& showtimeId)
{
    authService.requirePermission("SHOWTIME_DELETE");
    if (!showtimeRepo.isLoaded() || !ticketRepo.isLoaded() ||
        !invoiceRepo.isLoaded())
    {
        return false;
    }
    if (showtimeRepo.findById(showtimeId) == nullptr ||
        hasTicketHistory(showtimeId) || hasInvoiceHistory(showtimeId))
    {
        return false;
    }
    return showtimeRepo.removeById(showtimeId);
}

const Showtime* ShowtimeService::findShowtimeById(const string& showtimeId)
{
    authService.requirePermission("SHOWTIME_VIEW");
    return showtimeRepo.findById(showtimeId);
}

const Showtime* ShowtimeService::getShowtimeAt(int index)
{
    authService.requirePermission("SHOWTIME_VIEW");
    return showtimeRepo.getAt(index);
}

int ShowtimeService::getShowtimeCount()
{
    authService.requirePermission("SHOWTIME_VIEW");
    return showtimeRepo.count();
}
```

## 5. Giải thích từng hàm

Header guard tránh include lặp. Header include trực tiếp các kiểu dùng trong API, dùng `std::string`, không dùng `using namespace std`. CPP include tiện ích thời gian, ID, validation, `stdexcept` cho runtime_error và `vector` cho danh sách ID; `using namespace std` chỉ ở CPP.

### 5.1. Constructor

**Tổng quan:**

Nhận bốn Repository và AuthService bằng tham chiếu; không trả kết quả.

**Luồng hoạt động chi tiết:**

```text
Nhận dependency -> Khởi tạo năm tham chiếu -> Kết thúc
```

**Giải thích chi tiết từng đoạn code:**

Danh sách khởi tạo sau dấu `:` gắn từng thuộc tính với đối tượng được truyền vào. `&` tránh sao chép và cho phép dùng interface đa hình. Thân rỗng vì không load hoặc cấp phát; các dependency phải sống lâu hơn Service.

### 5.2. isValidSchedule()

**Tổng quan:**

Nhận suất bằng const reference; trả true nếu phim tồn tại, giờ bắt đầu hợp lệ và tương lai, ngày chiếu và giờ kết thúc đúng quy tắc.

**Luồng hoạt động chi tiết:**

```text
Tìm phim -> Không có? Có: false
  Không -> Giờ hợp lệ và tương lai? Không: false
  Có -> Ngày trong khoảng phát hành? Không: false
  Có -> So sánh giờ kết thúc dự kiến -> true/false
```

**Giải thích chi tiết từng đoạn code:**

`const Movie*` chỉ đọc phim. `startAt` là tham chiếu chuỗi, không sao chép. `||` ngắn mạch nên không so sánh thời gian sai định dạng. `isBefore` nghiêm ngặt, bằng hiện tại cũng bị từ chối. `substr(0, 10)` lấy YYYY-MM-DD; so sánh chuỗi ISO bao gồm hai đầu khoảng phát hành. `addMinutes` cộng thời lượng phim, so sánh chính xác với endAt. Không kiểm tra lại phòng, hoạt động hoặc trùng lịch vì Repository đảm nhiệm.

### 5.3. hasTicketHistory()

**Tổng quan:**

Nhận mã suất, trả true nếu có Ticket cùng mã suất, không lọc trạng thái; dữ liệu liên kết lỗi ném runtime_error. Caller kiểm tra load trước.

**Luồng hoạt động chi tiết:**

```text
Duyệt từng bản ghi -> Null? Có: throw
  -> Tra Showtime theo mã -> Thiếu/sai liên kết? Có: throw
  -> Thỏa điều kiện? Có: true
  -> Không: tiếp tục -> Hết danh sách: false
```

**Giải thích chi tiết từng đoạn code:**

`count()` giới hạn vòng lặp, `getAt(i)` lấy con trỏ mượn chỉ đọc. Null là lỗi dữ liệu, không phải không có lịch sử. Tra mã suất của bản ghi bằng showtimeRepo rồi đối chiếu địa chỉ với `getShowtime()` để phát hiện tham chiếu sai. So sánh mã suất cần tìm; không loại vé hủy hoặc hóa đơn không có vé. Trả true ngay khi gặp bản ghi phù hợp; false chỉ khi duyệt hết. Không sửa hoặc giải phóng bản ghi.

### 5.4. hasSoldTicket()

**Tổng quan:**

Nhận mã suất, trả true nếu có Ticket cùng mã suất và SOLD; dữ liệu liên kết lỗi ném runtime_error. Caller kiểm tra load trước.

**Luồng hoạt động chi tiết:**

```text
Duyệt từng bản ghi -> Null? Có: throw
  -> Tra Showtime theo mã -> Thiếu/sai liên kết? Có: throw
  -> Thỏa điều kiện? Có: true
  -> Không: tiếp tục -> Hết danh sách: false
```

**Giải thích chi tiết từng đoạn code:**

`count()` giới hạn vòng lặp, `getAt(i)` lấy con trỏ mượn chỉ đọc. Null là lỗi dữ liệu, không phải không có lịch sử. Tra mã suất của bản ghi bằng showtimeRepo rồi đối chiếu địa chỉ với `getShowtime()` để phát hiện tham chiếu sai. So sánh mã suất cần tìm và trạng thái SOLD; kiểm tra enum trước khi lọc để không bỏ qua trạng thái lạ. Trả true ngay khi gặp bản ghi phù hợp; false chỉ khi duyệt hết. Không sửa hoặc giải phóng bản ghi.

### 5.5. hasInvoiceHistory()

**Tổng quan:**

Nhận mã suất, trả true nếu có Invoice cùng mã suất, không lọc trạng thái; dữ liệu liên kết lỗi ném runtime_error. Caller kiểm tra load trước.

**Luồng hoạt động chi tiết:**

```text
Duyệt từng bản ghi -> Null? Có: throw
  -> Tra Showtime theo mã -> Thiếu/sai liên kết? Có: throw
  -> Thỏa điều kiện? Có: true
  -> Không: tiếp tục -> Hết danh sách: false
```

**Giải thích chi tiết từng đoạn code:**

`count()` giới hạn vòng lặp, `getAt(i)` lấy con trỏ mượn chỉ đọc. Null là lỗi dữ liệu, không phải không có lịch sử. Tra mã suất của bản ghi bằng showtimeRepo rồi đối chiếu địa chỉ với `getShowtime()` để phát hiện tham chiếu sai. So sánh mã suất cần tìm; không loại vé hủy hoặc hóa đơn không có vé. Trả true ngay khi gặp bản ghi phù hợp; false chỉ khi duyệt hết. Không sửa hoặc giải phóng bản ghi.

### 5.6. load()

**Tổng quan:**

Không tham số; trả kết quả load của Repository, không yêu cầu Permission.

**Luồng hoạt động chi tiết:**

```text
Gọi showtimeRepo.load() -> Trả bool; exception truyền ra ngoài
```

**Giải thích chi tiết từng đoạn code:**

`return` chuyển nguyên kết quả load từ Repository. Không tự nạp dependency hoặc gọi thao tác khác; Repository quản lý TXT và liên kết.

### 5.7. save()

**Tổng quan:**

Không tham số; trả kết quả save của Repository, không yêu cầu Permission.

**Luồng hoạt động chi tiết:**

```text
Gọi showtimeRepo.save() -> Trả bool; exception truyền ra ngoài
```

**Giải thích chi tiết từng đoạn code:**

`return` chuyển nguyên kết quả save từ Repository. Không tự nạp dependency hoặc gọi thao tác khác; Repository quản lý TXT và liên kết.

### 5.8. addShowtime()

**Tổng quan:**

Nhận con trỏ input không chuyển quyền sở hữu; tạo suất mới với ID tự sinh. True nếu thêm thành công; false nếu không đạt điều kiện.

**Luồng hoạt động chi tiết:**

```text
Permission -> Load/input hợp lệ? Không: false
  -> SCHEDULED và lịch hợp lệ? Không: false
  -> Duyệt ID (null: false) -> Sinh SHW -> new
  -> repo.add -> false: delete, false
             -> exception: delete, throw
             -> true: chuyển sở hữu, true
```

**Giải thích chi tiết từng đoạn code:**

`requirePermission` ném ngoại lệ nếu thiếu quyền. `!isLoaded()` và null chặn trước khi dereference `*showtime`. Kiểm tra SCHEDULED và lịch. `vector<string>` chứa ID hiện có, `push_back` thêm từng ID; IdGenerator sinh mã SHW theo quy tắc hiện tại. `new Showtime` sao chép các trường dữ liệu, không sao chép liên kết hoặc đổi input. `try` gọi add; false hoặc exception thì delete đối tượng mới, `throw;` ném lại lỗi gốc. Thành công Repository sở hữu đối tượng; không delete và không save.

### 5.9. updateShowtime()

**Tổng quan:**

Nhận dữ liệu mới bằng const reference. Chỉ sửa suất tương lai SCHEDULED chưa từng có vé.

**Luồng hoạt động chi tiết:**

```text
Permission -> Ba repo loaded? Không: false
  -> Tìm suất, cả hai SCHEDULED? Không: false
  -> Chưa bắt đầu? Không: false
  -> Có lịch sử vé? Có: false
  -> Lịch mới hợp lệ? Không: false
  -> repo.update -> bool
```

**Giải thích chi tiết từng đoạn code:**

Kiểm tra quyền trước mọi thao tác. Ba trạng thái load bảo đảm dữ liệu lịch sử sẵn sàng. Tra ID bất biến; `||` bảo vệ con trỏ null và cấm đổi trạng thái qua update. So sánh giờ hiện tại với giờ cũ, sau đó kiểm tra mọi Ticket kể cả hủy, rồi kiểm tra lịch mới. Cả update không đổi dữ liệu cũng bị chặn nếu có vé. Repository kiểm tra tham chiếu, xung đột và rollback liên kết; Service trả nguyên bool.

### 5.10. cancelShowtime()

**Tổng quan:**

Nhận mã suất, chỉ hủy suất SCHEDULED chưa bắt đầu và không còn SOLD.

**Luồng hoạt động chi tiết:**

```text
Permission -> Hai repo loaded? Không: false
  -> Tìm suất SCHEDULED? Không: false
  -> Chưa bắt đầu? Không: false
  -> Có SOLD? Có: false
  -> Tạo bản tạm CANCELLED -> repo.update -> bool
```

**Giải thích chi tiết từng đoạn code:**

Kiểm tra quyền, load, tồn tại và trạng thái. So sánh thời gian nghiêm ngặt và gọi hasSoldTicket; vé CANCELLED không chặn. `Showtime newValues` là đối tượng trên stack giữ nguyên năm trường định danh/thời gian, chỉ đổi status. Không gọi isValidSchedule vì không lập lịch mới. Repository update giữ liên kết; không tự hủy vé, hoàn tiền hoặc save.

### 5.11. removeShowtime()

**Tổng quan:**

Nhận mã suất; xóa hẳn nếu tồn tại và chưa có Ticket hoặc Invoice tham chiếu.

**Luồng hoạt động chi tiết:**

```text
Permission -> Ba repo loaded? Không: false
  -> Tồn tại? Không: false
  -> Có Ticket? Có: false
  -> Có Invoice? Có: false
  -> repo.removeById -> bool
```

**Giải thích chi tiết từng đoạn code:**

Kiểm tra quyền và load trước khi đọc lịch sử. `||` ngắn mạch: không tìm lịch sử nếu suất không tồn tại, không cần tra Invoice nếu đã có Ticket. Không lọc trạng thái hay thời gian suất. Repository gỡ liên kết Movie/Room và giải phóng đối tượng khi thành công; Service không delete. Không tự save.

### 5.12. findShowtimeById()

**Tổng quan:**

Tra theo mã; nullptr nếu không tìm thấy.

**Luồng hoạt động chi tiết:**

```text
Permission -> Repository query -> Trả kết quả
```

**Giải thích chi tiết từng đoạn code:**

Kiểm tra SHOWTIME_VIEW trước khi truy vấn. `const Showtime*` là con trỏ mượn chỉ đọc, không delete; có thể mất hiệu lực khi xóa hoặc hủy Repository. Không yêu cầu Ticket/Invoice đã load, không tự nạp hoặc lưu dữ liệu.

### 5.13. getShowtimeAt()

**Tổng quan:**

Tra theo chỉ số; nullptr nếu ngoài phạm vi.

**Luồng hoạt động chi tiết:**

```text
Permission -> Repository query -> Trả kết quả
```

**Giải thích chi tiết từng đoạn code:**

Kiểm tra SHOWTIME_VIEW trước khi truy vấn. `const Showtime*` là con trỏ mượn chỉ đọc, không delete; có thể mất hiệu lực khi xóa hoặc hủy Repository. Không yêu cầu Ticket/Invoice đã load, không tự nạp hoặc lưu dữ liệu.

### 5.14. getShowtimeCount()

**Tổng quan:**

Trả số suất đang được quản lý.

**Luồng hoạt động chi tiết:**

```text
Permission -> Repository query -> Trả kết quả
```

**Giải thích chi tiết từng đoạn code:**

Kiểm tra SHOWTIME_VIEW trước khi truy vấn. `int` là số lượng, không lọc trạng thái. Không yêu cầu Ticket/Invoice đã load, không tự nạp hoặc lưu dữ liệu.

## 6. Nội dung thay đổi và điểm cần chốt

- 5 thuộc tính, 4 helper, 9 hàm public, một constructor; bỏ RoomRepository trực tiếp, thêm Ticket/Invoice qua interface.
- Giữ chữ ký public ngoài constructor; các nơi khởi tạo cần đồng bộ khi tích hợp.
- Không sửa Model, Repository, schema, cơ chế cấp quyền hay tự save.
- Duyệt lịch sử bằng count/getAt; có thể tốn O(n²) nếu getAt duyệt danh sách liên kết. Helper dừng sớm khi có kết quả, không phải bộ kiểm tra toàn vẹn toàn hệ thống; chỉ đối chiếu liên kết Showtime, không kiểm tra mọi liên kết Ticket/Invoice khác.
- `hasSoldTicket()` kiểm tra enum Ticket trước khi xét vé SOLD; Repository thật cũng kiểm tra enum. Helper có thể trả kết quả sớm khi gặp bản ghi phù hợp, không phải công cụ kiểm tra toàn bộ tính toàn vẹn dữ liệu.
- ID max+1 có thể tái sử dụng mã đã xóa; giữ IdGenerator hiện tại, không giải quyết quy tắc ID trong lượt này.
- Giờ bằng hiện tại bị chặn; thời gian được đọc tại các lần kiểm tra, không có đồng hồ giả lập trong API hiện tại.

## 7. Kiểm thử

Ngày 29/11/2026, `tests/test_showtime_service.cpp` biên dịch C++17 và chạy với MovieRepository, RoomRepository, ShowtimeRepository thực cùng TXT tạm; fake `IRepository<Ticket>`/`IRepository<Invoice>` mô phỏng lịch sử và lỗi liên kết. Kết quả: **Passed: 58, Failed: 0, Total: 58**. Biên dịch và chạy riêng cả tám bài test Service (Showtime, Seat, Pricing, Member, Staff, Auth, Room, Movie): **Passed: 360, Failed: 0, Total: 360**, tất cả exit code 0. `.h/.cpp` khớp hai khối code Markdown 100%; Service có 5 thuộc tính, 4 helper private, 9 hàm public và áp dụng DIP, DI, Permission-only. Nghiệp vụ thêm, sửa, hủy, xóa và bảo vệ lịch sử Ticket/Invoice hoàn thành trong phạm vi test.

| Nhóm | Trường hợp cần kiểm thử |
|---|---|
| Constructor, load/save | Đã kiểm thử DI interface, TXT riêng, chưa load, dữ liệu lỗi và không tự save |
| Permission | Đã kiểm thử chưa đăng nhập, thiếu quyền, ADMIN không mặc nhiên có quyền và STAFF chỉ có VIEW |
| Add | Đã kiểm thử sinh ID SHW, input không đổi, nullptr, trạng thái/ngày/giờ/end sai, phim/phòng inactive, trùng lịch, nghỉ 14/15 phút và fake add ném exception |
| Update | Đã kiểm thử đổi phim/phòng và liên kết, suất đã bắt đầu/hủy, trạng thái mới sai, vé SOLD/CANCELLED, no-op có vé và dependency chưa load |
| Cancel | Đã kiểm thử suất tương lai với vé SOLD/CANCELLED, suất đã bắt đầu/hủy, giữ thông tin và liên kết, không tự hủy vé |
| Remove | Đã kiểm thử không lịch sử, vé SOLD/CANCELLED, chỉ có Invoice, suất quá khứ hoặc đã hủy không lịch sử và dependency chưa load |
| Toàn vẹn | Đã kiểm thử Ticket/Invoice null, thiếu liên kết Showtime, enum Ticket sai; helper có thể dừng sớm khi đã có kết quả |
| Query | Đã kiểm thử ID, index và count, quyền VIEW |
| Hồi quy | Đã chạy lại Movie, Room, Auth, Staff, Member, Pricing, Seat: 302/302 PASS; tám Service tổng 360/360 PASS |

Đã dùng Repository thật và TXT tạm cho Movie/Room/Showtime; fake IRepository cho lịch sử Ticket/Invoice và lỗi khó tạo. Biên dịch C++17 từng test với dependency cần thiết, loại main, GUI và Service chưa refactor. Chưa kiểm thử lịch sử qua TicketRepository/InvoiceRepository thực, lỗi ghi TXT, ranh giới đúng giây bắt đầu suất và rò rỉ bộ nhớ bằng công cụ chuyên dụng. Helper có thể trả kết quả sớm, không xác nhận toàn bộ dữ liệu lịch sử đều hợp lệ.

## 8. Bàn giao

- [x] Rà soát và thống nhất thiết kế.
- [x] Viết Markdown đề xuất.
- [x] CHỐT MARKDOWN.
- [x] Triển khai .h/.cpp khớp Markdown 100%.
- [x] Viết và chạy `tests/test_showtime_service.cpp`: 58/58 PASS; hồi quy tám Service: 360/360 PASS, exit code 0.
- [x] Cập nhật tài liệu và tiến độ; hoàn thành ShowtimeService trong phạm vi đã kiểm thử.
- [ ] Commit và push.

Đã chốt và triển khai mã nguồn; nếu phát hiện mâu thuẫn khi kiểm thử, báo cáo trước khi đổi thiết kế.
