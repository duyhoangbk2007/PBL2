# SeatService

> Trạng thái: CHỐT MARKDOWN — đã triển khai và hoàn thành trong phạm vi kiểm thử ngày 29/11/2026.

## 1. Tổng quan

`SeatService` thuộc tầng Business Logic, quản lý nghiệp vụ ghế trong phòng chiếu. Service kiểm tra Permission, bảo vệ sơ đồ phòng và lịch sử vé; Repository chịu trách nhiệm CRUD, validation cơ bản, liên kết Seat–Room và đọc ghi TXT.

File liên quan: `src/business/SeatService.h`, `src/business/SeatService.cpp`, `src/data_access/IRepository.h`, các Repository và Model Seat, Showtime, Ticket, `AuthService`, `DateTime`.

## 2. Kiến trúc

```text
GUI --> SeatService --> AuthService
              |
              +--> IRepository<Seat>     <-- SeatRepository
              +--> IRepository<Showtime> <-- ShowtimeRepository
              +--> IRepository<Ticket>   <-- TicketRepository
```

Service sử dụng DIP và constructor injection (DI). Không sở hữu các Repository. Không đọc ghi TXT trực tiếp. Không cần RoomRepository riêng vì SeatRepository quản lý tham chiếu phòng.

## 3. Thuộc tính và API

| Thuộc tính | Ý nghĩa |
|---|---|
| `IRepository<Seat>& seatRepo` | CRUD ghế |
| `IRepository<Showtime>& showtimeRepo` | Tra cứu suất chiếu |
| `IRepository<Ticket>& ticketRepo` | Kiểm tra lịch sử vé |
| `AuthService& authService` | Kiểm tra Permission |

| Hàm public | Permission | Kết quả |
|---|---|---|
| load | Không | bool |
| save | Không | bool |
| addSeat | SEAT_ADD | bool |
| updateSeat | SEAT_UPDATE | bool |
| removeSeat | SEAT_DELETE | bool |
| findSeatById | SEAT_VIEW | const Seat* |
| getSeatAt | SEAT_VIEW | const Seat* |
| getSeatCount | SEAT_VIEW | int |

Hai hàm private: `isRoomLayoutLocked(roomId)` và `hasSeatTicketHistory(roomId, seatId)`.

### Quy tắc nghiệp vụ

- Không thêm, sửa, xóa ghế khi phòng có suất SCHEDULED bắt đầu trong tương lai đã từng phát sinh Ticket, kể cả CANCELLED.
- Không xóa ghế từng xuất hiện trong Ticket. Mã ghế chỉ duy nhất trong một phòng.
- Đề xuất cho phép đổi loại ghế lịch sử nếu phòng không bị khóa; không thay đổi hàng, cột hoặc định danh ghế. Repository kiểm tra tính bất biến hàng/cột; khóa ghép xác định đối tượng cập nhật.
- Các thao tác thay đổi yêu cầu cả ba Repository đã load. Thiếu quyền ném ngoại lệ; điều kiện nghiệp vụ không đạt trả false. Dữ liệu lịch sử bất nhất ném runtime_error.
- Không tự save; không sinh ID ghế. Khi add thành công Repository sở hữu con trỏ, khi thất bại caller vẫn sở hữu.

## 4. Mã nguồn đã chốt

### 4.1. SeatService.h

```cpp
#ifndef SEAT_SERVICE_H
#define SEAT_SERVICE_H

#include <string>
#include "../data_access/IRepository.h"
#include "../models/Seat.h"
#include "../models/Showtime.h"
#include "../models/Ticket.h"
#include "AuthService.h"

class SeatService
{
private:
    IRepository<Seat>& seatRepo;
    IRepository<Showtime>& showtimeRepo;
    IRepository<Ticket>& ticketRepo;
    AuthService& authService;

    bool isRoomLayoutLocked(const std::string& roomId);
    bool hasSeatTicketHistory(const std::string& roomId,
                              const std::string& seatId);

public:
    SeatService(IRepository<Seat>& seatRepo,
                IRepository<Showtime>& showtimeRepo,
                IRepository<Ticket>& ticketRepo,
                AuthService& authService);

    bool load();
    bool save();
    bool addSeat(Seat* seat);
    bool updateSeat(const Seat& newValues);
    bool removeSeat(const std::string& roomId,
                    const std::string& seatId);
    const Seat* findSeatById(const std::string& roomId,
                             const std::string& seatId);
    const Seat* getSeatAt(int index);
    int getSeatCount();
};

#endif
```

### 4.2. SeatService.cpp

```cpp
#include "SeatService.h"
#include "../utils/DateTime.h"
#include <stdexcept>
using namespace std;

SeatService::SeatService(IRepository<Seat>& seatRepo,
                         IRepository<Showtime>& showtimeRepo,
                         IRepository<Ticket>& ticketRepo,
                         AuthService& authService)
    : seatRepo(seatRepo),
      showtimeRepo(showtimeRepo),
      ticketRepo(ticketRepo),
      authService(authService)
{
}

bool SeatService::isRoomLayoutLocked(const string& roomId)
{
    string now = DateTime::getCurrentDateTime();
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket == nullptr)
        {
            throw runtime_error("Ticket khong hop le");
        }
        const Showtime* showtime = showtimeRepo.findById(ticket->getShowtimeId());
        if (showtime == nullptr || ticket->getShowtime() != showtime)
        {
            throw runtime_error("Lien ket Ticket - Showtime khong hop le");
        }
        if (showtime->getRoomId() == roomId &&
            showtime->getStatus() == ShowtimeStatus::SCHEDULED &&
            DateTime::isBefore(now, showtime->getStartAt()))
        {
            return true;
        }
    }
    return false;
}

bool SeatService::hasSeatTicketHistory(const string& roomId,
                                       const string& seatId)
{
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket == nullptr)
        {
            throw runtime_error("Ticket khong hop le");
        }
        const Showtime* showtime = showtimeRepo.findById(ticket->getShowtimeId());
        if (showtime == nullptr || ticket->getShowtime() != showtime)
        {
            throw runtime_error("Lien ket Ticket - Showtime khong hop le");
        }
        if (showtime->getRoomId() == roomId && ticket->getSeatId() == seatId)
        {
            return true;
        }
    }
    return false;
}

bool SeatService::load()
{
    return seatRepo.load();
}

bool SeatService::save()
{
    return seatRepo.save();
}

bool SeatService::addSeat(Seat* seat)
{
    authService.requirePermission("SEAT_ADD");
    if (!seatRepo.isLoaded() || !showtimeRepo.isLoaded() ||
        !ticketRepo.isLoaded() || seat == nullptr)
    {
        return false;
    }
    if (isRoomLayoutLocked(seat->getRoomId()))
    {
        return false;
    }
    return seatRepo.add(seat);
}

bool SeatService::updateSeat(const Seat& newValues)
{
    authService.requirePermission("SEAT_UPDATE");
    if (!seatRepo.isLoaded() || !showtimeRepo.isLoaded() ||
        !ticketRepo.isLoaded())
    {
        return false;
    }
    if (isRoomLayoutLocked(newValues.getRoomId()))
    {
        return false;
    }
    return seatRepo.update(newValues);
}

bool SeatService::removeSeat(const string& roomId,
                             const string& seatId)
{
    authService.requirePermission("SEAT_DELETE");
    if (!seatRepo.isLoaded() || !showtimeRepo.isLoaded() ||
        !ticketRepo.isLoaded())
    {
        return false;
    }
    if (isRoomLayoutLocked(roomId) || hasSeatTicketHistory(roomId, seatId))
    {
        return false;
    }
    return seatRepo.removeById(roomId + "|" + seatId);
}

const Seat* SeatService::findSeatById(const string& roomId,
                                      const string& seatId)
{
    authService.requirePermission("SEAT_VIEW");
    return seatRepo.findById(roomId + "|" + seatId);
}

const Seat* SeatService::getSeatAt(int index)
{
    authService.requirePermission("SEAT_VIEW");
    return seatRepo.getAt(index);
}

int SeatService::getSeatCount()
{
    authService.requirePermission("SEAT_VIEW");
    return seatRepo.count();
}
```

## 5. Giải thích từng hàm

Header dùng include guard để tránh khai báo lặp, include trực tiếp các kiểu sử dụng và dùng `std::` thay vì đưa namespace vào header. CPP dùng `using namespace std;` sau include; `<stdexcept>` cung cấp `runtime_error`, `DateTime.h` cung cấp các hàm xử lý thời gian.

### 5.1. Constructor

**Tổng quan:** Nhận bốn tham chiếu tới dependency đã được tạo bên ngoài. Không trả giá trị, không load dữ liệu.

**Luồng hoạt động chi tiết:**

```text
Nhận dependency -> Khởi tạo 4 thuộc tính tham chiếu -> Kết thúc
```

**Giải thích chi tiết từng đoạn code:** Dấu `&` biểu thị tham chiếu, không sao chép Repository. Danh sách sau dấu `:` khởi tạo từng thuộc tính từ tham số cùng tên. Thân hàm rỗng vì không cần thao tác khác. Dependency phải tồn tại lâu hơn Service. Không cần destructor riêng vì Service không sở hữu tài nguyên này.

### 5.2. isRoomLayoutLocked()

**Tổng quan:** Nhận mã phòng; trả true nếu có ít nhất một vé thuộc suất tương lai SCHEDULED của phòng. Chỉ gọi sau khi Repository đã load.

**Luồng hoạt động chi tiết:**

```text
Lấy thời gian hiện tại
  -> Duyệt Ticket
     -> Ticket hoặc liên kết Showtime lỗi? Có -> throw
     -> Cùng phòng, SCHEDULED, bắt đầu sau now?
        Có -> true
        Không -> vé tiếp theo
  -> Hết vé -> false
```

**Giải thích chi tiết từng đoạn code:** `now` được lấy một lần để mọi vé được so sánh cùng mốc thời gian. Vòng for dùng count/getAt của interface. `const Ticket*` chỉ đọc vé. Null là dữ liệu bất nhất nên ném ngoại lệ thay vì bỏ qua. `findById` tra suất từ mã trên vé; so sánh con trỏ với liên kết thực tế để phát hiện liên kết sai. Ba điều kiện nối bằng `&&` phải đồng thời đúng. Không lọc trạng thái Ticket vì vé đã hủy vẫn là lịch sử. `isBefore(now, startAt)` là so sánh nghiêm ngặt; đúng giờ bắt đầu không còn là tương lai. Khi gặp vé phù hợp trả true ngay; hết danh sách trả false.

### 5.3. hasSeatTicketHistory()

**Tổng quan:** Nhận mã phòng và mã ghế; trả true nếu ghế từng xuất hiện trong vé. Không giới hạn thời gian hay trạng thái vé.

**Luồng hoạt động chi tiết:**

```text
Duyệt Ticket
  -> Ticket hoặc liên kết Showtime lỗi? Có -> throw
  -> Cùng roomId và seatId? Có -> true
  -> Không -> vé tiếp theo
Hết vé -> false
```

**Giải thích chi tiết từng đoạn code:** Vòng lặp đọc từng Ticket. Kiểm tra null và đối chiếu Showtime như hàm trước. Mã phòng lấy từ suất chiếu vì Ticket chỉ lưu seatId và showtimeId. Điều kiện `&&` tránh nhầm ghế cùng mã ở phòng khác. Không cần kiểm tra SOLD/CANCELLED. Không thay đổi đối tượng nào.

### 5.4. load()

**Tổng quan:** Nạp dữ liệu ghế, trả kết quả bool từ Repository; ngoại lệ được truyền nguyên lên caller.

**Luồng hoạt động chi tiết:**

```text
load -> seatRepo.load -> trả kết quả
```

**Giải thích chi tiết từng đoạn code:** Không kiểm tra Permission vì đây là khởi tạo dữ liệu. Không yêu cầu Ticket/Showtime đã load vì Ticket phụ thuộc Seat; nếu yêu cầu sẽ tạo vòng phụ thuộc khi khởi tạo. Repository tự kiểm tra Room đã load.

### 5.5. save()

**Tổng quan:** Lưu ghế xuống TXT thông qua Repository.

**Luồng hoạt động chi tiết:**

```text
save -> seatRepo.save -> trả kết quả
```

**Giải thích chi tiết từng đoạn code:** Không tự mở file, không bắt và che ngoại lệ. Không tự gọi save trong các hàm CRUD. Caller chịu trách nhiệm kiểm tra kết quả lưu.

### 5.6. addSeat()

**Tổng quan:** Nhận con trỏ ghế do caller tạo; trả true nếu thêm thành công.

**Luồng hoạt động chi tiết:**

```text
SEAT_ADD -> kiểm tra 3 Repo và seat != nullptr
  -> Không đạt: false
  -> Phòng bị khóa? Có: false
  -> seatRepo.add(seat) -> kết quả
```

**Giải thích chi tiết từng đoạn code:** requirePermission chạy trước mọi truy vấn. `||` cho phép từ chối nếu bất kỳ điều kiện nào không đạt. Null được kiểm tra trước khi gọi getter. `isRoomLayoutLocked` bảo vệ toàn bộ sơ đồ, không chỉ ghế đã bán. Repository kiểm tra định dạng, phòng, trùng khóa và liên kết. Service không cấp phát bản sao hay delete con trỏ; quyền sở hữu chuyển sang Repository khi add thành công.

### 5.7. updateSeat()

**Tổng quan:** Nhận dữ liệu mới bằng tham chiếu const; chỉ cập nhật ghế đã tồn tại theo khóa ghép.

**Luồng hoạt động chi tiết:**

```text
SEAT_UPDATE -> 3 Repo đã load?
  -> Không: false
  -> Phòng bị khóa? Có: false
  -> seatRepo.update(newValues) -> kết quả
```

**Giải thích chi tiết từng đoạn code:** `const Seat&` tránh sao chép và không cho sửa input. Service kiểm tra trạng thái load và khóa sơ đồ. Không gọi findById trước vì Repository đã kiểm tra đối tượng tồn tại. Repository kiểm tra hàng/cột không đổi và chỉ cập nhật loại ghế. Không kiểm tra lịch sử riêng của ghế vì thiết kế cho phép đổi loại ghế lịch sử khi phòng không khóa. Không hỗ trợ đổi định danh qua API này.

### 5.8. removeSeat()

**Tổng quan:** Nhận mã phòng và mã ghế; trả true nếu xóa thành công.

**Luồng hoạt động chi tiết:**

```text
SEAT_DELETE -> 3 Repo đã load?
  -> Không: false
  -> Phòng bị khóa? Có: false
  -> Ghế có lịch sử vé? Có: false
  -> Ghép khóa -> seatRepo.removeById -> kết quả
```

**Giải thích chi tiết từng đoạn code:** Hai kiểm tra nghiệp vụ nối bằng `||`; nếu phòng đã khóa thì không cần duyệt lịch sử ghế lần nữa. Nếu không khóa vẫn phải kiểm tra lịch sử. Biểu thức `roomId + "|" + seatId` tạo khóa theo contract của SeatRepository. Repository chịu trách nhiệm tháo liên kết và giải phóng ghế. Service không delete trực tiếp.

### 5.9. findSeatById()

**Tổng quan:** Tìm ghế theo cặp mã phòng và mã ghế; trả con trỏ chỉ đọc hoặc nullptr.

**Luồng hoạt động chi tiết:**

```text
SEAT_VIEW -> ghép khóa -> findById -> kết quả
```

**Giải thích chi tiết từng đoạn code:** Hai tham số const reference tránh sao chép. Dùng khóa ghép để gọi interface thay vì overload riêng của SeatRepository. `const Seat*` không cho caller sửa ghế qua con trỏ này; đây là con trỏ mượn, không được delete và có thể mất hiệu lực sau khi ghế bị xóa.

### 5.10. getSeatAt()

**Tổng quan:** Trả con trỏ chỉ đọc tới ghế tại index; nullptr nếu không tìm thấy theo contract Repository.

**Luồng hoạt động chi tiết:**

```text
SEAT_VIEW -> seatRepo.getAt(index) -> kết quả
```

**Giải thích chi tiết từng đoạn code:** Index truyền nguyên xuống Repository để tránh lặp kiểm tra phạm vi. Không cấp phát hay sao chép ghế. Quyền sở hữu vẫn thuộc Repository.

### 5.11. getSeatCount()

**Tổng quan:** Trả số ghế Repository đang quản lý, kiểu int.

**Luồng hoạt động chi tiết:**

```text
SEAT_VIEW -> seatRepo.count() -> kết quả
```

**Giải thích chi tiết từng đoạn code:** Không tự duyệt danh sách để đếm. Giữ nguyên hành vi truy vấn của các Service trước; không yêu cầu nạp Ticket để xem ghế.

## 6. Nội dung thay đổi và điểm cần chốt

- Thay concrete dependency bằng IRepository; bổ sung Showtime và Ticket. Constructor thay đổi nên nơi khởi tạo Service cần cập nhật khi tích hợp.
- Giữ 8 hàm public, bổ sung 2 helper private. Không thay đổi schema TXT.
- Duyệt Ticket trực tiếp thay vì lồng vòng lặp suất và vé. Tra cứu Showtime qua interface có thể tốn chi phí tuyến tính; chưa thêm index/cache.
- Hai helper kiểm tra liên kết Ticket–Showtime; giả định Repository đã bảo đảm các tham chiếu khác hợp lệ. Không phải công cụ kiểm tra toàn vẹn toàn bộ dữ liệu.
- Cần xác nhận ranh giới đúng giờ bắt đầu, việc từ chối cả update không đổi khi phòng khóa, và việc đổi loại ghế lịch sử. Nếu muốn bảo toàn loại ghế lịch sử tuyệt đối, cần thống nhất nghiệp vụ khác trước khi sửa.
- Khóa ghép dựa trên contract mã hợp lệ của Repository; không bổ sung quy tắc định dạng mới.

## 7. Kiểm thử

**Trạng thái: Hoàn thành refactor trong phạm vi đã kiểm thử ngày 29/11/2026.**

`tests/test_seat_service.cpp` biên dịch C++17 và chạy với TXT tạm riêng, RoomRepository/SeatRepository thật, fake `IRepository<Showtime>`/`IRepository<Ticket>` cho các tình huống lịch sử và fake Seat Repository cho nhánh ngoại lệ. Không dùng dữ liệu thật của ứng dụng. Kết quả: **Passed: 43, Failed: 0, Total: 43**. Sau khi đồng bộ Repository mới, bảy bài test Service (Movie, Room, Auth, Staff, Member, Pricing, Seat) biên dịch và chạy riêng: **Passed: 302, Failed: 0, Total: 302**. `SeatService.h/.cpp` khớp hai khối code Markdown đã chốt 100%; Service áp dụng DIP, DI qua constructor và Permission-only.

| Nhóm | Trường hợp cần test |
|---|---|
| Load/save | Đã kiểm thử load/save Seat, TXT ghế sai, chưa load và không tự save; chưa kiểm thử lỗi ghi TXT |
| Permission | Đã kiểm thử chưa login, ADMIN thiếu quyền, STAFF chỉ có VIEW và được cấp quyền |
| Add | Đã kiểm thử hợp lệ, nullptr, trùng khóa, phòng không tồn tại, dữ liệu sai và quyền sở hữu khi false/throw |
| Update | Đã kiểm thử đổi loại hợp lệ, không tồn tại, hàng/cột thay đổi, loại không hợp lệ |
| Remove | Đã kiểm thử ghế chưa có vé, ghế không tồn tại, ghế từng có SOLD hoặc CANCELLED |
| Khóa sơ đồ | Đã kiểm thử suất tương lai chưa vé/có SOLD/có CANCELLED, suất quá khứ và suất đã hủy; chưa kiểm thử đúng thời điểm bắt đầu |
| Phân biệt phòng | Đã kiểm thử cùng seatId ở hai phòng và lịch sử phòng khác không khóa phòng đang thao tác |
| Trạng thái load | Đã kiểm thử Seat, Showtime hoặc Ticket chưa load; truy vấn ghế không phụ thuộc Ticket |
| Dữ liệu lỗi | Đã kiểm thử Ticket null, Showtime không tồn tại, liên kết sai; không thực hiện CRUD |
| Truy vấn | Đã kiểm thử khóa ghép, index hợp lệ/sai và count |
| Hồi quy | Đã chạy lại bảy Service sau khi đồng bộ Repository: 302/302 PASS |

Thứ tự nạp dự kiến: Room trước Seat; Movie và Room trước Showtime; User, Member, Showtime trước Invoice; Showtime, Seat, Invoice trước Ticket. Kiểm tra các dependency thực tế khi viết test. Hủy Repository theo thứ tự ngược để tránh con trỏ treo.

Đã biên dịch C++17 riêng `SeatService.cpp`, kiểm tra cú pháp cùng các dependency và biên dịch/liên kết bài test với các source cần thiết thành công. Chưa kiểm thử nạp lịch sử vé bằng TicketRepository thực, ranh giới suất bắt đầu đúng thời điểm hiện tại, lỗi ghi TXT và rò rỉ bộ nhớ bằng công cụ chuyên dụng. Chưa xác nhận hồi quy GUI/toàn ứng dụng.

## 8. Bàn giao

1. Đã rà soát và CHỐT MARKDOWN.
2. Đã chép đúng code đã chốt vào SeatService.h/.cpp và kiểm tra biên dịch C++17.
3. Đã viết và chạy `tests/test_seat_service.cpp`: 43/43 PASS; hồi quy bảy Service: 302/302 PASS.
4. Đã cập nhật tài liệu SeatService, TongQuanTienDo, PhanCongCongViec, Task_Kiet theo kết quả thật; hoàn thành SeatService trong phạm vi đã kiểm thử.
5. Người dùng kiểm tra git diff và tự commit/push.

Không sửa Repository, Model, GUI hoặc các Service khác trong phạm vi bản thiết kế này.
