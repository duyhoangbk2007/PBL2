# M02.2 — Thiết kế chuẩn hóa unlink của Models

**Trạng thái: CHỐT MARKDOWN M02.2, ĐÃ TRIỂN KHAI VÀ KIỂM THỬ.**

## Phạm vi và nguyên tắc

- Lấy `Movie::unlinkShowtime()` làm mẫu: kiểm tra `nullptr` và con trỏ chiều ngược trước, tìm đúng con trỏ trong danh sách, xóa node, đặt con trỏ chiều ngược về `nullptr`, rồi trả `true`. Không tìm thấy hoặc gọi lặp sau khi tháo: `false`, không thay đổi đối tượng khác.
- `Movie::unlinkShowtime()`, `Room::unlinkSeat()` và `Room::unlinkShowtime()` đã theo mẫu nên giữ nguyên.
- Dự kiến sửa `Invoice::unlinkTicket()`, `User::unlinkInvoice()`, `Member::unlinkInvoice()`, `Invoice::unlinkReferences()` và `Ticket::unlinkReferences()`. Không đổi chữ ký, không thêm exception, không `delete` đối tượng liên kết, không xử lý M01.
- Trong đường unlink trực tiếp, nếu hai chiều không khớp thì trả `false` và không sửa trạng thái. Trong đường **dọn dẹp cuối đời** `unlinkReferences()`, nếu quan hệ đã lệch thì bỏ tham chiếu còn nằm trong đối tượng đang dọn dẹp để vòng lặp kết thúc và không để con trỏ đi ra từ đối tượng đó; không tự sửa đối tượng chủ khác.

## Thiết kế từng hàm

| Hàm | Tổng quan, luồng ASCII và giải thích |
| --- | --- |
| `Movie::unlinkShowtime(Showtime*)` — giữ nguyên | `null/sai chủ → false; tìm con trỏ → erase node → movie=null → true; không tìm thấy → false`. Mẫu kiểm tra cả hai chiều trước khi tháo. |
| `Room::unlinkSeat(Seat*)` — giữ nguyên | `null/sai chủ → false; tìm con trỏ → erase node → room=null → true; không tìm thấy → false`. Không xóa Seat. |
| `Room::unlinkShowtime(Showtime*)` — giữ nguyên | `null/sai chủ → false; tìm con trỏ → erase node → room=null → true; không tìm thấy → false`. Không xóa Showtime. |
| `Invoice::unlinkTicket(Ticket*)` | `null/ticket->invoice != this → false; tìm đúng node → erase → ticket->invoice=null → true; không tìm thấy → false`. Guard mới ngăn xóa node khi Ticket thực ra thuộc Invoice khác. |
| `User::unlinkInvoice(Invoice*)` | `null/invoice->seller != this → false; tìm đúng node → erase → invoice->seller=null → true; không tìm thấy → false`. User là lớp giữ danh sách và tháo cả hai chiều; `friend class User` đã có trong `Invoice.h` từ M02.1. |
| `Member::unlinkInvoice(Invoice*)` | `null/invoice->member != this → false; tìm đúng node → erase → invoice->member=null → true; không tìm thấy → false`. Member giữ danh sách và tháo cả hai chiều. |
| `Invoice::unlinkReferences()` | `while còn node: lấy Ticket đầu → unlinkTicket thành công? lặp tiếp : popFront node đầu → sau đó seller/member có? gọi unlink tương ứng; nếu thất bại, đặt con trỏ phía Invoice=null → showtime=null`. `popFront` là dọn node **của Invoice** khi Ticket null hoặc trỏ chủ khác; nó không xóa Ticket và không sửa `ticket->invoice`. Mỗi vòng bỏ đúng một node, nên không vòng lặp vô hạn. |
| `Ticket::unlinkReferences()` | `invoice có? gọi invoice->unlinkTicket(this) → invoice=null → showtime=null → seat=null`. Nếu Invoice đã thiếu node, vẫn xóa con trỏ đi ra từ Ticket; không ném exception và không đụng Invoice khác. Gọi lặp an toàn. |

Các constructor, getter, setter và hàm link trong các file code đầy đủ bên dưới giữ nguyên source M02.1. Quan hệ một chiều `Ticket`–`Showtime/Seat` và `Invoice`–`Showtime` chỉ cần xóa con trỏ phía đang dọn dẹp; không có danh sách ngược.

## Repository, rollback, destructor và giới hạn

| Đường gọi | Tác động dự kiến |
| --- | --- |
| `TicketRepository::add/load/removeById/unlinkAll` | Ticket được tháo khỏi danh sách Invoice trước khi Repository xóa Ticket. Nếu danh sách đã thiếu Ticket, `Ticket::unlinkReferences()` vẫn đặt con trỏ của Ticket về null. Không thêm exception trong destructor. |
| `InvoiceRepository::add/load/removeById/unlinkAll` | `Invoice::unlinkReferences()` tháo các Ticket, User, Member trước khi Repository xóa Invoice. Nhánh thất bại của `unlinkTicket` dùng `popFront`, nên vòng lặp luôn tiến tới kết thúc. Không thêm exception trong destructor. |
| `SeatRepository` và `ShowtimeRepository` | Các hàm unlink của Movie/Room giữ nguyên; rollback và xử lý lỗi hiện có của hai Repository không đổi. |

Không thể phục hồi mọi trạng thái hỏng chỉ từ các con trỏ hiện có: nếu User/Member giữ Invoice nhưng `invoice->seller/member` đã null hoặc trỏ chủ khác, `Invoice::unlinkReferences()` không biết phải tìm danh sách nào. Tương tự, con trỏ đã treo trước khi gọi unlink không thể được kiểm tra an toàn bằng dereference. Dữ liệu như vậy phải bị phát hiện ở tầng Repository/kiểm tra toàn vẹn; thiết kế này chỉ bảo đảm không tạo thêm lỗi trong đường hợp lệ và dọn được các liên kết lệch mà đối tượng hiện còn nhìn thấy.

## Test dự kiến sau khi chốt và triển khai

1. Mỗi hàm unlink: đúng chủ, null, sai chủ, không có node, gọi lặp; đối chiếu cả danh sách và con trỏ ngược, bảo đảm không xóa đối tượng.
2. `Invoice::unlinkReferences()`: danh sách có Ticket hợp lệ, Ticket null, Ticket trỏ Invoice khác; xác nhận số node giảm từng bước và không sửa Ticket của Invoice khác.
3. `Ticket::unlinkReferences()`: Invoice có/không có node tương ứng; gọi lặp; xác nhận không còn con trỏ ra từ Ticket.
4. Chạy test Repository cho add/load thất bại, rollback/remove và hủy theo thứ tự phụ thuộc; chạy toàn bộ test Backend. Có thể dùng AddressSanitizer để kiểm tra dangling/double free trong fixture hợp lệ.

**Kiểm chứng bản thiết kế trước khi chốt:** Trích code dự kiến vào thư mục tạm, biên dịch C++17 cùng 34 file `.cpp` Backend. Bảy test hiện hành chạy trên bản dự kiến đều exit 0: RoomRepository 72/72, SeatRepository 81/81, ShowtimeRepository 85/85, InvoiceTicketRepository 16/16, BookingService 56/56, MemberService 45/45, StaffService 32/32; tổng **387 PASS, 0 FAIL**. Chưa chạy test mới tạo quan hệ lệch hoặc toàn bộ test Backend; đây chưa phải kết quả triển khai source.

**Kết quả sau triển khai:** Năm hàm dự kiến đã khớp code trong Markdown; ba hàm Movie/Room giữ nguyên. Biên dịch 34 file `.cpp` Backend thành công. `tests/test_invoice_ticket_repository.cpp` bổ sung bốn ca mới và kiểm tra rollback tham chiếu, đạt **20 PASS, 0 FAIL**. Toàn bộ 19 test Backend hiện hành đạt **1.208 PASS, 0 FAIL**, mọi exit code 0. Test dùng fixture TXT trong thư mục tạm; chưa chạy AddressSanitizer hoặc mô phỏng con trỏ vốn đã treo trước khi gọi unlink.

## Code `.h` và `.cpp` dự kiến

Các khối dưới đây chứa toàn bộ code dự kiến của sáu Model liên quan. Header và các hàm không nêu là giữ nguyên; chỉ sao chép sang source sau khi nhóm xác nhận **CHỐT MARKDOWN**.

### `src/models/Movie.h`

```cpp
#ifndef PBL2_CORE_MODELS_MOVIE_H
#define PBL2_CORE_MODELS_MOVIE_H

#include <string>
#include "../data_structures/DoublyLinkedList.h"

class Showtime;
class Movie {
private:
    std::string movieId;
    std::string title;
    std::string genre;
    int durationMinutes;
    int minAge;
    std::string releaseDate;
    std::string endDate;
    bool active;

    DoublyLinkedList<Showtime *> showtimes;
public:
    Movie(const std::string& movieId,
          const std::string& title,
          const std::string& genre,
          int durationMinutes,
          int minAge,
          const std::string& releaseDate,
          const std::string& endDate,
          bool active);
    
    const std::string& getMovieId() const;
    const std::string& getTitle() const;
    const std::string& getGenre() const;
    int getDurationMinutes() const;
    int getMinAge() const;
    const std::string& getReleaseDate() const;
    const std::string& getEndDate() const;
    bool isActive() const;

    void setTitle(const std::string& title);
    void setGenre(const std::string& genre);
    void setDurationMinutes(int durationMinutes);
    void setMinAge(int minAge);
    void setReleaseDate(const std::string& releaseDate);
    void setEndDate(const std::string& endDate);
    void setActive(bool active);

    bool linkShowtime(Showtime* showtime);
    bool unlinkShowtime(Showtime* showtime);

    Showtime* findShowtime(const std::string& showtimeId);
    int getShowtimeCount() const;
    const Showtime* getShowtimeAt(int index);
};

#endif
```

### `src/models/Movie.cpp`

```cpp
#include "Movie.h"
#include "Showtime.h"
using namespace std;

Movie::Movie(const string& movieId,
             const string& title,
             const string& genre,
             int durationMinutes,
             int minAge,
             const string& releaseDate,
             const string& endDate,
             bool active)
    : movieId(movieId),
      title(title),
      genre(genre),
      durationMinutes(durationMinutes),
      minAge(minAge),
      releaseDate(releaseDate),
      endDate(endDate),
      active(active) 
{}


const string& Movie::getMovieId() const {
    return this->movieId;
}

const string& Movie::getTitle() const {
    return this->title;
}

const string& Movie::getGenre() const {
    return this->genre;
}

int Movie::getDurationMinutes() const {
    return this->durationMinutes;
}

int Movie::getMinAge() const {
    return this->minAge;
}

const string& Movie::getReleaseDate() const {
    return this->releaseDate;
}

const string& Movie::getEndDate() const {
    return this->endDate;
}

bool Movie::isActive() const {
    return this->active;
}


void Movie::setTitle(const string& title) {
    this->title = title;
}

void Movie::setGenre(const string& genre) {
    this->genre = genre;
}

void Movie::setDurationMinutes(int durationMinutes) {
    this->durationMinutes = durationMinutes;
}

void Movie::setMinAge(int minAge) {
    this->minAge = minAge;
}

void Movie::setReleaseDate(const string& releaseDate) {
    this->releaseDate = releaseDate;
}

void Movie::setEndDate(const string& endDate) {
    this->endDate = endDate;
}

void Movie::setActive(bool active) {
    this->active = active;
}

bool Movie::linkShowtime(Showtime* showtime)
{
    if (showtime == nullptr || showtime->getMovieId() != movieId ||
        (showtime->getMovie() != nullptr && showtime->getMovie() != this))
    {
        return false;
    }
    for (int i = 0; i < showtimes.nodeCount(); i++)
    {
        Showtime* current = showtimes.getAt(i)->data;
        if (current == showtime)
        {
            return showtime->getMovie() == this;
        }
        if (current->getShowtimeId() == showtime->getShowtimeId())
        {
            return false;
        }
    }
    if (showtime->getMovie() == this)
    {
        return false;
    }
    showtimes.pushBack(showtime);
    showtime->movie = this;
    return true;
}

bool Movie::unlinkShowtime(Showtime* showtime)
{
    if (showtime == nullptr || showtime->getMovie() != this)
    {
        return false;
    }
    for (int i = 0; i < showtimes.nodeCount(); i++)
    {
        ListNode<Showtime*>* node = showtimes.getAt(i);
        if (node->data == showtime)
        {
            showtimes.erase(i);
            showtime->movie = nullptr;
            return true;
        }
    }
    return false;
}

Showtime* Movie::findShowtime(const string& showtimeId) {
    int n = this->showtimes.nodeCount();
    for (int i = 0; i < n; i++)
    {
        Showtime* current = this->showtimes.getAt(i)->data;
        if (current->getShowtimeId() == showtimeId)
            return current;
    }
    return nullptr;
}
int Movie::getShowtimeCount() const {
    return this->showtimes.nodeCount();
}

const Showtime* Movie::getShowtimeAt(int index)
{
    if (index < 0 || index >= showtimes.nodeCount())
    {
        return nullptr;
    }
    return showtimes.getAt(index)->data;
}
```

### `src/models/Room.h`

```cpp
#ifndef PBL2_CORE_MODELS_ROOM_H
#define PBL2_CORE_MODELS_ROOM_H

#include <string>
#include "../data_structures/DoublyLinkedList.h"
class Showtime;
class Seat;
class Room {
private:
    std::string roomId;
    std::string name;
    int rowCount;
    int columnCount;
    bool active;

    DoublyLinkedList<Seat*> seats;  
    DoublyLinkedList<Showtime*> showtimes;
public:

    Room(const std::string& roomId, const std::string& name, int rowCount, int columnCount, bool active);
    
    const std::string& getRoomId() const;
    const std::string& getName() const;
    int getRowCount() const;
    int getColumnCount() const;
    bool isActive() const;

    void setName(const std::string& name);
    void setRowCount(int rowCount);
    void setColumnCount(int columnCount);
    void setActive(bool active);

    bool linkSeat(Seat* seat);
    bool unlinkSeat(Seat* seat);
    bool linkShowtime(Showtime* showtime);
    bool unlinkShowtime(Showtime* showtime);
    
    int getSeatCount() const;
    Seat* getSeatAt(int index);
    int getShowtimeCount() const;
    const Showtime* getShowtimeAt(int index);
    
    Seat* findSeat(const std::string& seatId);
    Showtime* findShowtime(const std::string& showtimeId);
};

#endif
```

### `src/models/Room.cpp`

```cpp
#include "Room.h"
#include "Seat.h"
#include "Showtime.h"
using namespace std;

Room::Room(const string& roomId,
           const string& name,
           int rowCount,
           int columnCount,
           bool active)
    : roomId(roomId),
      name(name),
      rowCount(rowCount),
      columnCount(columnCount),
      active(active)
{}

const string& Room::getRoomId() const {
    return this->roomId;
}

const string& Room::getName() const {
    return this->name;
}

int Room::getRowCount() const {
    return this->rowCount;
}

int Room::getColumnCount() const {
    return this->columnCount;
}

bool Room::isActive() const {
    return this->active;
}

void Room::setName(const string& name) {
    this->name = name;
}

void Room::setRowCount(int rowCount) {
    this->rowCount = rowCount;
}

void Room::setColumnCount(int columnCount) {
    this->columnCount = columnCount;
}

void Room::setActive(bool active) {
    this->active = active;
}

bool Room::unlinkSeat(Seat* seat)
{
    if (seat == nullptr)
    {
        return false;
    }
    if (seat->getRoom() != this)
    {
        return false;
    }
    for (int i = 0; i < seats.nodeCount(); i++)
    {
        ListNode<Seat*>* node = seats.getAt(i);
        if (node->data == seat)
        {
            seats.erase(i);
            seat->room = nullptr;
            return true;
        }
    }
    return false;
}

bool Room::linkSeat(Seat* seat)
{
    if (seat == nullptr || seat->getRoomId() != roomId ||
        (seat->getRoom() != nullptr && seat->getRoom() != this) ||
        seat->getRow() < 1 || seat->getRow() > rowCount ||
        seat->getColumn() < 1 || seat->getColumn() > columnCount)
    {
        return false;
    }
    for (int i = 0; i < seats.nodeCount(); i++)
    {
        Seat* current = seats.getAt(i)->data;
        if (current == seat)
        {
            return seat->getRoom() == this;
        }
        if (current->getSeatId() == seat->getSeatId() ||
            (current->getRow() == seat->getRow() &&
             current->getColumn() == seat->getColumn()))
        {
            return false;
        }
    }
    if (seat->getRoom() == this)
    {
        return false;
    }
    seats.pushBack(seat);
    seat->room = this;
    return true;
}

Seat* Room::findSeat(const string& seatId) {
    int n = this->seats.nodeCount();

    for (int i = 0; i < n; i++)
    {
        Seat* seat = this->seats.getAt(i)->data;
        if (seat->getSeatId() == seatId) return seat;
    }
    return nullptr;
}

int Room::getSeatCount() const {
    return this->seats.nodeCount();
}

bool Room::linkShowtime(Showtime* showtime)
{
    if (showtime == nullptr || showtime->getRoomId() != roomId ||
        (showtime->getRoom() != nullptr && showtime->getRoom() != this))
    {
        return false;
    }
    for (int i = 0; i < showtimes.nodeCount(); i++)
    {
        Showtime* current = showtimes.getAt(i)->data;
        if (current == showtime)
        {
            return showtime->getRoom() == this;
        }
        if (current->getShowtimeId() == showtime->getShowtimeId())
        {
            return false;
        }
    }
    if (showtime->getRoom() == this)
    {
        return false;
    }
    showtimes.pushBack(showtime);
    showtime->room = this;
    return true;
}

bool Room::unlinkShowtime(Showtime* showtime)
{
    if (showtime == nullptr || showtime->getRoom() != this)
    {
        return false;
    }
    for (int i = 0; i < showtimes.nodeCount(); i++)
    {
        ListNode<Showtime*>* node = showtimes.getAt(i);

        if (node->data == showtime)
        {
            showtimes.erase(i);
            showtime->room = nullptr;
            return true;
        }
    }
    return false;
}

Showtime* Room::findShowtime(const string& showtimeId) {
    int n = this->showtimes.nodeCount();
    for (int i = 0; i < n; i++) {
        Showtime* current = this->showtimes.getAt(i)->data;

        if (current->getShowtimeId() == showtimeId)
            return current;
    }
    return nullptr;
}

int Room::getShowtimeCount() const {
    return this->showtimes.nodeCount();
}
const Showtime* Room::getShowtimeAt(int index)
{
    if (index < 0 || index >= showtimes.nodeCount())
    {
        return nullptr;
    }
    return showtimes.getAt(index)->data;
}
Seat* Room::getSeatAt(int index)
{
    ListNode<Seat*>* node = seats.getAt(index);
    if (node == nullptr)
    {
        return nullptr;
    }
    return node->data;
}
```

### `src/models/Invoice.h`

```cpp
#ifndef PBL2_CORE_MODELS_INVOICE_H
#define PBL2_CORE_MODELS_INVOICE_H

#include <string>
#include "../data_structures/DoublyLinkedList.h"

class Showtime;
class User;
class Member;
class Ticket;

class Invoice {
private:
    std::string invoiceId;
    std::string showtimeId;
    std::string staffId;
    std::string memberId;
    std::string createdAt;
    double totalAmount;
    Showtime* showtime = nullptr;
    User* seller = nullptr;
    Member* member = nullptr;
    DoublyLinkedList<Ticket*> tickets;

public:
    Invoice(const std::string& invoiceId,
            const std::string& showtimeId,
            const std::string& staffId,
            const std::string& memberId,
            const std::string& createdAt,
            double totalAmount);

    const std::string& getInvoiceId() const;
    const std::string& getShowtimeId() const;
    const std::string& getStaffId() const;
    const std::string& getMemberId() const;
    const std::string& getCreatedAt() const;
    double getTotalAmount() const;
    const Showtime* getShowtime() const;
    const User* getSeller() const;
    const Member* getMember() const;

    bool linkShowtime(Showtime* showtime);
    bool linkSeller(User* seller);
    bool linkMember(Member* member);
    bool linkTicket(Ticket* ticket);
    bool unlinkTicket(Ticket* ticket);
    void unlinkReferences(); //unlink member và user
    int getTicketCount() const;
    Ticket* getTicketAt(int index);
    friend class User;
    friend class Member;
};

#endif
```

### `src/models/Invoice.cpp`

```cpp
#include "Invoice.h"
#include "Member.h"
#include "Showtime.h"
#include "Ticket.h"
#include "User.h"
using namespace std;

Invoice::Invoice(const string& invoiceId,
                 const string& showtimeId,
                 const string& staffId,
                 const string& memberId,
                 const string& createdAt,
                 double totalAmount)
    : invoiceId(invoiceId),
      showtimeId(showtimeId),
      staffId(staffId),
      memberId(memberId),
      createdAt(createdAt),
      totalAmount(totalAmount)
{}

const string& Invoice::getInvoiceId() const {
    return this->invoiceId;
}

const string& Invoice::getShowtimeId() const {
    return this->showtimeId;
}

const string& Invoice::getStaffId() const {
    return this->staffId;
}

const string& Invoice::getMemberId() const {
    return this->memberId;
}

const string& Invoice::getCreatedAt() const {
    return this->createdAt;
}

double Invoice::getTotalAmount() const {
    return this->totalAmount;
}

const Showtime* Invoice::getShowtime() const {
    return this->showtime;
}

const User* Invoice::getSeller() const {
    return this->seller;
}

const Member* Invoice::getMember() const {
    return this->member;
}

bool Invoice::linkShowtime(Showtime* showtime) {
    if (showtime == nullptr)
        return false;

    if (showtime->getShowtimeId() != this->showtimeId)
        return false;

    if (this->showtime != nullptr && this->showtime != showtime)
        return false;

    this->showtime = showtime;
    return true;
}

bool Invoice::linkSeller(User* seller)
{
    if (seller == nullptr)
    {
        return false;
    }
    return seller->linkInvoice(this);
}

bool Invoice::linkMember(Member* member)
{
    if (member == nullptr)
    {
        return memberId.empty() && this->member == nullptr;
    }
    return member->linkInvoice(this);
}

bool Invoice::linkTicket(Ticket* ticket)
{
    if (ticket == nullptr || ticket->getInvoiceId() != invoiceId ||
        ticket->getShowtimeId() != showtimeId ||
        (ticket->invoice != nullptr && ticket->invoice != this))
    {
        return false;
    }
    for (int i = 0; i < tickets.nodeCount(); i++)
    {
        Ticket* current = tickets.getAt(i)->data;
        if (current == ticket)
        {
            return ticket->invoice == this;
        }
        if (current->getTicketId() == ticket->getTicketId())
        {
            return false;
        }
    }
    if (ticket->invoice == this)
    {
        return false;
    }
    tickets.pushBack(ticket);
    ticket->invoice = this;
    return true;
}
bool Invoice::unlinkTicket(Ticket* ticket)
{
    if (ticket == nullptr || ticket->invoice != this)
    {
        return false;
    }
    for (int i = 0; i < tickets.nodeCount(); i++)
    {
        ListNode<Ticket*>* node = tickets.getAt(i);
        if (node != nullptr && node->data == ticket)
        {
            tickets.erase(i);
            ticket->invoice = nullptr;
            return true;
        }
    }
    return false;
}

void Invoice::unlinkReferences()
{
    while (tickets.nodeCount() > 0)
    {
        Ticket* ticket = tickets.getAt(0)->data;
        if (!unlinkTicket(ticket))
        {
            tickets.popFront();
        }
    }
    if (seller != nullptr && !seller->unlinkInvoice(this))
    {
        seller = nullptr;
    }
    if (member != nullptr && !member->unlinkInvoice(this))
    {
        member = nullptr;
    }
    showtime = nullptr;
}

int Invoice::getTicketCount() const {
    return this->tickets.nodeCount();
}

Ticket* Invoice::getTicketAt(int index) {
    ListNode<Ticket*>* node = this->tickets.getAt(index);
    return node == nullptr ? nullptr : node->data;
}
```

### `src/models/Ticket.h`

```cpp
#ifndef PBL2_CORE_MODELS_TICKET_H
#define PBL2_CORE_MODELS_TICKET_H

#include <string>

class Showtime;
class Seat;
class Invoice;

enum class TicketType {
    REGULAR,
    STUDENT
};

enum class TicketStatus {
    SOLD,
    CANCELLED
};

class Ticket {
private:
    std::string ticketId;             
    std::string invoiceId;            
    std::string showtimeId;           
    std::string seatId;               
    TicketType ticketType;           
    double basePrice;                 
    double discountAmount;           
    double paidAmount;   
    int pointsEarned;       
    TicketStatus status;          
    std::string cancelledAt;    
    std::string cancelledBy;  
    std::string cancelReason; 
    double refundAmount;              
    Showtime* showtime = nullptr;
    Seat* seat = nullptr;
    Invoice* invoice = nullptr;

public:
    Ticket(const std::string& ticketId,
           const std::string& invoiceId,
           const std::string& showtimeId,
           const std::string& seatId,
           TicketType ticketType,
           double basePrice,
           double discountAmount,
           double paidAmount,
           int pointsEarned,
           TicketStatus status,
           const std::string& cancelledAt,
           const std::string& cancelledBy,
           const std::string& cancelReason,
           double refundAmount);

    const std::string& getTicketId() const;
    const std::string& getInvoiceId() const;
    const std::string& getShowtimeId() const;
    const std::string& getSeatId() const;
    TicketType getTicketType() const;
    double getBasePrice() const;
    double getDiscountAmount() const;
    double getPaidAmount() const;
    int getPointsEarned() const;
    TicketStatus getStatus() const;
    const std::string& getCancelledAt() const;
    const std::string& getCancelledBy() const;
    const std::string& getCancelReason() const;
    double getRefundAmount() const;
    const Showtime* getShowtime() const;
    const Seat* getSeat() const;
    Invoice* getInvoice() const;

    bool linkShowtime(Showtime* showtime);
    bool linkSeat(Seat* seat);
    bool linkInvoice(Invoice* invoice);
    void unlinkReferences();

    void markCancelled(const std::string& cancelledAt, const std::string& cancelledBy, const std::string& cancelReason);

    friend class Invoice;
};

#endif
```

### `src/models/Ticket.cpp`

```cpp
#include "Ticket.h"
#include "Seat.h"
#include "Showtime.h"
#include "Invoice.h"
using namespace std;

Ticket::Ticket(const string& ticketId,
               const string& invoiceId,
               const string& showtimeId,
               const string& seatId,
               TicketType ticketType,
               double basePrice,
               double discountAmount,
               double paidAmount,
               int pointsEarned,
               TicketStatus status,
               const string& cancelledAt,
               const string& cancelledBy,
               const string& cancelReason,
               double refundAmount)
    : ticketId(ticketId),
      invoiceId(invoiceId),
      showtimeId(showtimeId),
      seatId(seatId),
      ticketType(ticketType),
      basePrice(basePrice),
      discountAmount(discountAmount),
      paidAmount(paidAmount),
      pointsEarned(pointsEarned),
      status(status),
      cancelledAt(cancelledAt),
      cancelledBy(cancelledBy),
      cancelReason(cancelReason),
      refundAmount(refundAmount)
{}

const string& Ticket::getTicketId() const {
    return this->ticketId;
}

const string& Ticket::getInvoiceId() const {
    return this->invoiceId;
}

const string& Ticket::getShowtimeId() const {
    return this->showtimeId;
}

const string& Ticket::getSeatId() const {
    return this->seatId;
}

TicketType Ticket::getTicketType() const {
    return this->ticketType;
}

double Ticket::getBasePrice() const {
    return this->basePrice;
}

double Ticket::getDiscountAmount() const {
    return this->discountAmount;
}

double Ticket::getPaidAmount() const {
    return this->paidAmount;
}

int Ticket::getPointsEarned() const {
    return this->pointsEarned;
}

TicketStatus Ticket::getStatus() const {
    return this->status;
}

const string& Ticket::getCancelledAt() const {
    return this->cancelledAt;
}

const string& Ticket::getCancelledBy() const {
    return this->cancelledBy;
}

const string& Ticket::getCancelReason() const {
    return this->cancelReason;
}

double Ticket::getRefundAmount() const {
    return this->refundAmount;
}

const Showtime* Ticket::getShowtime() const {
    return this->showtime;
}

const Seat* Ticket::getSeat() const {
    return this->seat;
}

Invoice* Ticket::getInvoice() const {
    return this->invoice;
}

bool Ticket::linkShowtime(Showtime* showtime) {
    if (showtime == nullptr)
        return false;
    if (showtime->getShowtimeId() != this->showtimeId)
        return false;
    if (this->showtime != nullptr && this->showtime != showtime)
        return false;

    if (this->seat != nullptr && this->seat->getRoomId() != showtime->getRoomId())
        return false;

    this->showtime = showtime;
    return true;
}

bool Ticket::linkSeat(Seat* seat) {
    if (seat == nullptr)
        return false;
    if (this->showtime == nullptr)
        return false;
    if (seat->getSeatId() != this->seatId)
        return false;
    if (seat->getRoomId() != this->showtime->getRoomId())
        return false;

    if (this->seat != nullptr && this->seat != seat)
        return false;

    this->seat = seat;
    return true;
}

bool Ticket::linkInvoice(Invoice* invoice)
{
    if (invoice == nullptr)
    {
        return false;
    }
    return invoice->linkTicket(this);
}
void Ticket::unlinkReferences()
{
    if (invoice != nullptr)
    {
        invoice->unlinkTicket(this);
        invoice = nullptr;
    }
    showtime = nullptr;
    seat = nullptr;
}

void Ticket::markCancelled(const string& cancelledAt, const string& cancelledBy, const string& cancelReason) {
    string newCancelledAt = cancelledAt;
    string newCancelledBy = cancelledBy;
    string newCancelReason = cancelReason;
    
    this->cancelledAt.swap(newCancelledAt);
    this->cancelledBy.swap(newCancelledBy);
    this->cancelReason.swap(newCancelReason);
    this->status = TicketStatus::CANCELLED;
    this->refundAmount = this->paidAmount;
}
```

### `src/models/User.h`

```cpp
#ifndef PBL2_CORE_MODELS_USER_H
#define PBL2_CORE_MODELS_USER_H

#include <string>
#include "../data_structures/DoublyLinkedList.h"

class Invoice;

enum class UserRole {
    ADMIN,
    STAFF
};

class User {
private:
    std::string userId;
    std::string username;
    std::string password;
    std::string fullName;
    UserRole role;
    bool active;
    DoublyLinkedList<Invoice*> invoices;

    bool linkInvoice(Invoice* invoice);
    bool unlinkInvoice(Invoice* invoice);

public:
    User(const std::string& userId,
         const std::string& username,
         const std::string& password,
         const std::string& fullName,
         UserRole role,
         bool active);
         
    const std::string& getUserId() const;
    const std::string& getUsername() const;
    const std::string& getPassword() const;
    const std::string& getFullName() const;
    UserRole getRole() const;
    bool isActive() const;
    int getInvoiceCount() const;
    Invoice* getInvoiceAt(int index);

    void setUsername(const std::string& username);
    void setPassword(const std::string& password);
    void setFullName(const std::string& fullName);
    void setActive(bool active);
    friend class Invoice;
};

#endif
```

### `src/models/User.cpp`

```cpp
#include "User.h"
#include "Invoice.h"
using namespace std;

User::User(const string& userId,
           const string& username,
           const string& password,
           const string& fullName,
           UserRole role,
           bool active)
    : userId(userId),
      username(username),
      password(password),
      fullName(fullName),
      role(role),
      active(active)
{}

const string& User::getUserId() const {
    return this->userId;
}

const string& User::getUsername() const {
    return this->username;
}

const string& User::getPassword() const {
    return this->password;
}

const string& User::getFullName() const {
    return this->fullName;
}

UserRole User::getRole() const {
    return this->role;
}

bool User::isActive() const {
    return this->active;
}

int User::getInvoiceCount() const {
    return this->invoices.nodeCount();
}

Invoice* User::getInvoiceAt(int index) {
    ListNode<Invoice*>* node = this->invoices.getAt(index);
    return node == nullptr ? nullptr : node->data;
}

bool User::linkInvoice(Invoice* invoice)
{
    if (invoice == nullptr || invoice->getStaffId() != userId ||
        (invoice->seller != nullptr && invoice->seller != this))
    {
        return false;
    }
    for (int i = 0; i < invoices.nodeCount(); i++)
    {
        Invoice* current = invoices.getAt(i)->data;
        if (current == invoice)
        {
            return invoice->seller == this;
        }
        if (current->getInvoiceId() == invoice->getInvoiceId())
        {
            return false;
        }
    }
    if (invoice->seller == this)
    {
        return false;
    }
    invoices.pushBack(invoice);
    invoice->seller = this;
    return true;
}

void User::setUsername(const string& username) {
    this->username = username;
}

void User::setPassword(const string& password) {
    this->password = password;
}

void User::setFullName(const string& fullName) {
    this->fullName = fullName;
}

void User::setActive(bool active) {
    this->active = active;
}
bool User::unlinkInvoice(Invoice* invoice)
{
    if (invoice == nullptr || invoice->seller != this)
    {
        return false;
    }
    for (int i = 0; i < invoices.nodeCount(); i++)
    {
        ListNode<Invoice*>* node = invoices.getAt(i);
        if (node != nullptr && node->data == invoice)
        {
            invoices.erase(i);
            invoice->seller = nullptr;
            return true;
        }
    }
    return false;
}
```

### `src/models/Member.h`

```cpp
#ifndef PBL2_CORE_MODELS_MEMBER_H
#define PBL2_CORE_MODELS_MEMBER_H

#include <string>
#include "../data_structures/DoublyLinkedList.h"

class Invoice;

class Member {
private:
	std::string memberId;
	std::string fullName;
	std::string phone;
	int points;
	DoublyLinkedList<Invoice*> invoices;

	bool linkInvoice(Invoice* invoice);
	bool unlinkInvoice(Invoice* invoice);

public:
	Member(const std::string& memberId,
		   const std::string& fullName,
		   const std::string& phone,
		   int points);

	const std::string& getMemberId() const;
	const std::string& getFullName() const;
	const std::string& getPhone() const;
	int getPoints() const;
	int getInvoiceCount() const;
	Invoice* getInvoiceAt(int index);

	void setFullName(const std::string& fullName);
	void setPhone(const std::string& phone);
	void setPoints(const int& points);
	friend class Invoice;

};

#endif
```

### `src/models/Member.cpp`

```cpp
#include "Member.h"
#include "Invoice.h"
using namespace std;

Member::Member(const string& memberId,
			   const string& fullName,
			   const string& phone,
			   int points)
	: memberId(memberId),
	  fullName(fullName),
	  phone(phone),
	  points(points)
{}

const string& Member::getMemberId() const {
	return this->memberId;
}
const string& Member::getFullName() const {
	return this->fullName;
}
const string& Member::getPhone() const {
	return this->phone;
}
int Member::getPoints() const {
	return this->points;
}
int Member::getInvoiceCount() const {
	return this->invoices.nodeCount();
}
Invoice* Member::getInvoiceAt(int index) {
	ListNode<Invoice*>* node = this->invoices.getAt(index);
	return node == nullptr ? nullptr : node->data;
}

bool Member::linkInvoice(Invoice* invoice)
{
    if (invoice == nullptr || invoice->getMemberId().empty() ||
        invoice->getMemberId() != memberId ||
        (invoice->member != nullptr && invoice->member != this))
    {
        return false;
    }
    for (int i = 0; i < invoices.nodeCount(); i++)
    {
        Invoice* current = invoices.getAt(i)->data;
        if (current == invoice)
        {
            return invoice->member == this;
        }
        if (current->getInvoiceId() == invoice->getInvoiceId())
        {
            return false;
        }
    }
    if (invoice->member == this)
    {
        return false;
    }
    invoices.pushBack(invoice);
    invoice->member = this;
    return true;
}

void Member::setFullName(const string& fullName) {
	this->fullName = fullName;
}
void Member::setPhone(const string& phone) {
	this->phone = phone;
}
void Member::setPoints(const int& points) {
	this->points = points;
}
bool Member::unlinkInvoice(Invoice* invoice)
{
    if (invoice == nullptr || invoice->member != this)
    {
        return false;
    }
    for (int i = 0; i < invoices.nodeCount(); i++)
    {
        ListNode<Invoice*>* node = invoices.getAt(i);
        if (node != nullptr && node->data == invoice)
        {
            invoices.erase(i);
            invoice->member = nullptr;
            return true;
        }
    }
    return false;
}
```
