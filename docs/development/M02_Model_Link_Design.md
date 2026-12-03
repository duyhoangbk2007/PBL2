# M02 — Thiết kế chuẩn hóa 15 hàm link của Models

**Trạng thái: CHỐT MARKDOWN M02.1, ĐÃ TRIỂN KHAI VÀ KIỂM THỬ (03/12/2026).**

## Phạm vi và hợp đồng

- Chỉ thiết kế lại 15 hàm `link` trong `Movie`, `Room`, `Seat`, `Showtime`, `Invoice`, `Ticket`, `User`, `Member`. `Pricing` không thuộc công việc này. Không sửa `unlink`, M01, `getAt()` hay dữ liệu TXT.
- Quan hệ hai chiều: lớp chứa danh sách kiểm tra `nullptr`, ID/khóa, chủ khác, trùng ID/vị trí, rồi kiểm tra link lặp. Chỉ lớp này cấp node và đặt con trỏ chiều ngược. Lớp chứa con trỏ chỉ kiểm tra `nullptr`, rồi gọi hàm link của lớp chứa danh sách.
- Link lặp trả `true` khi cả hai chiều khớp. Nếu một chiều thiếu, trả `false` và không tự sửa. `nullptr`, sai ID, sai chủ, trùng khóa cũng trả `false`; trạng thái đầu vào không đổi. Với link mới, nếu `pushBack` ném do cấp phát, con trỏ chiều ngược chưa bị gán.
- Quan hệ một chiều giữ trách nhiệm hiện tại: `Invoice::linkShowtime`, `Ticket::linkShowtime`, `Ticket::linkSeat` tự kiểm tra và gán con trỏ của mình; không tạo danh sách ngược mới.
- `Invoice::linkMember(nullptr)` vẫn trả `true` đúng khi `memberId` rỗng và chưa có Member; các trường hợp null khác trả `false`.
- `Invoice.h` dự kiến thêm `friend class User; friend class Member;` để `User::linkInvoice` và `Member::linkInvoice` đặt `Invoice::seller/member` ngay sau `pushBack`, giống `Movie` và `Room`. Đây là thay đổi quyền truy cập nội bộ Model, không đổi chữ ký API.

## Luồng và giải thích theo từng hàm

Mỗi hàng nêu mục đích, tham số, giá trị trả về, thứ tự nhánh và tác động trạng thái. `true` chỉ có nghĩa liên kết mới hoàn thành hoặc link lặp hợp lệ; `false` không sửa trạng thái. Không hàm nào chuyển quyền sở hữu đối tượng.

| Hàm | Luồng ASCII và giải thích code dự kiến |
| --- | --- |
| `Movie::linkShowtime(Showtime*)` | `null → ID phim → chủ khác → duyệt: cùng con trỏ? kiểm tra chiều ngược : trùng mã? false → chiều ngược đã có? false → pushBack → set movie → true`. Duyệt danh sách trước khi cấp node; gán con trỏ sau khi cấp thành công. |
| `Room::linkSeat(Seat*)` | `null → roomId → chủ khác → hàng/cột hợp lệ → duyệt: cùng con trỏ? kiểm tra chiều ngược : trùng seatId/vị trí? false → chiều ngược đã có? false → pushBack → set room → true`. |
| `Room::linkShowtime(Showtime*)` | `null → roomId → chủ khác → duyệt: cùng con trỏ? kiểm tra chiều ngược : trùng showtimeId? false → chiều ngược đã có? false → pushBack → set room → true`. |
| `Seat::linkRoom(Room*)` | `null? false → room->linkSeat(this)`. Mọi kiểm tra ID/vị trí và cập nhật hai chiều do Room làm. |
| `Showtime::linkMovie(Movie*)` | `null? false → movie->linkShowtime(this)`. Movie kiểm tra ID/chủ và đặt con trỏ. |
| `Showtime::linkRoom(Room*)` | `null? false → room->linkShowtime(this)`. Room kiểm tra ID/chủ và đặt con trỏ. |
| `Invoice::linkShowtime(Showtime*)` | `null → showtimeId → chủ khác → set showtime → true`. Một chiều; link lặp đúng con trỏ vẫn thành công. |
| `Invoice::linkSeller(User*)` | `null? false → seller->linkInvoice(this)`. User kiểm tra `staffId`, trùng ID, chủ khác và đặt cả hai chiều. |
| `Invoice::linkMember(Member*)` | `null? kiểm tra trường hợp không có Member → member->linkInvoice(this)`. Member kiểm tra `memberId`, trùng ID, chủ khác và đặt cả hai chiều. |
| `Invoice::linkTicket(Ticket*)` | `null → invoiceId/showtimeId → chủ khác → duyệt: cùng con trỏ? kiểm tra chiều ngược : trùng ticketId? false → chiều ngược đã có? false → pushBack → set invoice → true`. |
| `Ticket::linkShowtime(Showtime*)` | `null → showtimeId → chủ khác → ghế đã link thuộc đúng phòng → set showtime → true`. Một chiều; không thêm danh sách ngược. |
| `Ticket::linkSeat(Seat*)` | `null → đã link Showtime → seatId/phòng → chủ khác → set seat → true`. Một chiều; không thêm danh sách ngược. |
| `Ticket::linkInvoice(Invoice*)` | `null? false → invoice->linkTicket(this)`. Invoice kiểm tra khóa và đặt hai chiều. |
| `User::linkInvoice(Invoice*)` | `null → staffId → chủ khác → duyệt: cùng con trỏ? kiểm tra chiều ngược : trùng invoiceId? false → chiều ngược đã có? false → pushBack → set seller → true`. Hàm private, chỉ Invoice gọi. |
| `Member::linkInvoice(Invoice*)` | `null → memberId không rỗng/khớp → chủ khác → duyệt: cùng con trỏ? kiểm tra chiều ngược : trùng invoiceId? false → chiều ngược đã có? false → pushBack → set member → true`. Hàm private, chỉ Invoice gọi. |

Các constructor, getter, setter và hàm `unlink` trong code đầy đủ bên dưới giữ nguyên nội dung source hiện tại; tài liệu này không thay đổi hợp đồng của chúng.

## Ảnh hưởng đến Repository, rollback và hủy

| Đường hiện có | Kiểm tra thiết kế |
| --- | --- |
| `SeatRepository::load/add/removeById/unlinkAll` | `Seat::linkRoom` chỉ chuyển lời gọi; `Room::linkSeat` vẫn thiết lập hai chiều. Sau `unlinkSeat`, rollback `linkSeat` thêm lại được. |
| `ShowtimeRepository::load/add/update/removeById/restoreShowtime/unlinkAll` | `Showtime::linkMovie/Room` chỉ chuyển lời gọi; Movie/Room vẫn gán chiều ngược. Rollback sau unlink vẫn có đường tạo liên kết mới. |
| `InvoiceRepository::load/add/removeById/unlinkAll` | User/Member gán chiều ngược trước khi trả `true`; nếu `pushBack` ném, Invoice chưa đổi. Trường hợp không có Member vẫn thành công. `unlinkReferences()` giữ nguyên `void`. |
| `TicketRepository::load/add/removeById/unlinkAll` | Invoice gán hai chiều khi Ticket gọi `linkInvoice`. Thứ tự `linkShowtime → linkSeat → linkInvoice` giữ nguyên. |

Không sửa destructor hoặc rollback trong Repository. Đối tượng liên kết tiếp tục không được `delete` bởi Model. Giới hạn hiện tại vẫn áp dụng: khi dữ liệu đã lệch trước khi dọn dẹp, các hàm `unlinkReferences()` cũ chưa bảo đảm phát hiện và phục hồi mọi dạng con trỏ treo; phần unlink được xử lý ở bước riêng sau khi nhóm chốt.

## Kiểm thử cần làm sau khi chốt

1. Mỗi quan hệ hai chiều: link mới, link lặp đúng, null, sai ID, trùng ID khác con trỏ, sai chủ, một chiều thiếu; đối chiếu cả danh sách và con trỏ sau mỗi lời gọi.
2. Invoice không có Member, Member sai ID, link Seller/Member lặp, và `pushBack` thất bại nếu có công cụ fault injection phù hợp.
3. Chạy test Seat/Showtime/Invoice/Ticket Repository cho load/add thất bại, remove/rollback, destructor; chạy lại toàn bộ test Backend sau triển khai.

**Kiểm chứng bản Markdown trước khi chốt:** Trích code dự kiến sang thư mục tạm, biên dịch C++17 cùng 34 file `.cpp` Backend. Sáu test hiện hành chạy trên bản dự kiến đều exit 0: SeatRepository 81/81, ShowtimeRepository 85/85, InvoiceTicketRepository 16/16, BookingService 56/56, MemberService 45/45, StaffService 32/32; tổng 315/315. Chưa chạy toàn bộ test Backend hoặc test mới về liên kết lệch; đây không phải kết quả triển khai source.

**Kết quả sau triển khai:** 16/16 khối code `.h/.cpp` bên dưới khớp source hiện tại. Biên dịch 34 file `.cpp` Backend thành công; 19/19 test Backend hiện hành đạt **1.204 PASS, 0 FAIL**, mọi exit code 0. Chưa bổ sung test riêng tạo liên kết lệch hai chiều hoặc lỗi cấp phát node; không coi các nhánh đó đã được kiểm chứng đầy đủ. `unlink`/`unlinkReferences` và M01 chưa thay đổi.

## Code `.h` và `.cpp` dự kiến

Các khối sau là toàn bộ code chuẩn M02.1. Header không đổi trừ `Invoice.h`. Các hàm link một chiều đã đúng thiết kế giữ nguyên code hiện tại; chỉ các đoạn cần thiết ở quan hệ hai chiều và hàm chuyển lời gọi được triển khai.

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

### `src/models/Seat.h`

```cpp
#ifndef PBL2_CORE_MODELS_SEAT_H
#define PBL2_CORE_MODELS_SEAT_H

#include <string>
enum class SeatType {
    STANDARD,
    VIP,
    COUPLE
};

class Room;
class Seat {
private:
    std::string roomId;
    std::string seatId;
    int row;
    int column;
    SeatType seatType;

    Room* room = nullptr;
public:
    Seat(const std::string& roomId, const std::string& seatId, int row, int column, SeatType seatType);

    Room* getRoom() const;
    const std::string& getRoomId() const;
    const std::string& getSeatId() const;
    int getRow() const;
    int getColumn() const;
    SeatType getSeatType() const;
    void setSeatType(SeatType seatType);

    bool linkRoom(Room* room);
    friend class Room;
};

#endif
```

### `src/models/Seat.cpp`

```cpp
#include "Seat.h"
#include "Room.h"
using namespace std;
Seat::Seat(const string& roomId,
           const string& seatId,
           int row,
           int column,
           SeatType seatType)
    : roomId(roomId),
      seatId(seatId),
      row(row),
      column(column),
      seatType(seatType) 
{}

Room* Seat::getRoom() const {
    return this->room;
}

const string& Seat::getRoomId() const {
    return this->roomId;
}
const string& Seat::getSeatId() const {
    return this->seatId;
}
int Seat::getRow() const {
    return this->row;
}
int Seat::getColumn() const {
    return this->column;
}
SeatType Seat::getSeatType() const {
    return this->seatType;
}

void Seat::setSeatType(SeatType seatType) {
    this->seatType = seatType;
}

bool Seat::linkRoom(Room* room)
{
    if (room == nullptr)
    {
        return false;
    }
    return room->linkSeat(this);
}
```

### `src/models/Showtime.h`

```cpp
#ifndef PBL2_CORE_MODELS_SHOWTIME_H
#define PBL2_CORE_MODELS_SHOWTIME_H

#include <string>
enum class ShowtimeStatus {
	SCHEDULED,
	CANCELLED
};

class Movie;
class Room;
class Showtime {
private:
	std::string showtimeId;
	std::string movieId;
	std::string roomId;
	std::string startAt;
	std::string endAt;
	ShowtimeStatus status;

	Movie* movie = nullptr;
	Room* room = nullptr;

public:
	Showtime(const std::string& showtimeId,
			 const std::string& movieId,
			 const std::string& roomId,
			 const std::string& startAt,
			 const std::string& endAt,
			 ShowtimeStatus status);

	const std::string& getShowtimeId() const;
	const std::string& getMovieId() const;
	const std::string& getRoomId() const;
	const std::string& getStartAt() const;
	const std::string& getEndAt() const;
	ShowtimeStatus getStatus() const;
	bool isEndAfterStart() const;

	void setStartAt(const std::string& startAt);
	void setEndAt(const std::string& endAt);
	void setStatus(ShowtimeStatus status);
	bool setMovieId(const std::string& movieId);
	bool setRoomId(const std::string& roomId);

	Movie* getMovie() const;
	Room* getRoom() const;
	bool linkMovie(Movie* movie);
	bool linkRoom(Room* room);
	friend class Movie;
	friend class Room;
};

#endif
```

### `src/models/Showtime.cpp`

```cpp
#include "Showtime.h"
#include "Movie.h"
#include "Room.h"
using namespace std;

Showtime::Showtime(const string& showtimeId,
				   const string& movieId,
				   const string& roomId,
				   const string& startAt,
				   const string& endAt,
				   ShowtimeStatus status)
	: showtimeId(showtimeId),
	  movieId(movieId),
	  roomId(roomId),
	  startAt(startAt),
	  endAt(endAt),
	  status(status)
{}

const string& Showtime::getShowtimeId() const {
	return this->showtimeId;
}
const string& Showtime::getMovieId() const {
	return this->movieId;
}
const string& Showtime::getRoomId() const {
	return this->roomId;
}
const string& Showtime::getStartAt() const {
	return this->startAt;
}
const string& Showtime::getEndAt() const {
	return this->endAt;
}
ShowtimeStatus Showtime::getStatus() const {
	return this->status;
}

bool Showtime::isEndAfterStart() const {
	return this->endAt > this->startAt;
}

void Showtime::setStartAt(const string& startAt) {
	this->startAt = startAt;
}
void Showtime::setEndAt(const string& endAt) {
	this->endAt = endAt;
}
void Showtime::setStatus(ShowtimeStatus status) {
	this->status = status;
}

bool Showtime::linkMovie(Movie* movie)
{
    if (movie == nullptr)
    {
        return false;
    }
    return movie->linkShowtime(this);
}

bool Showtime::linkRoom(Room* room)
{
    if (room == nullptr)
    {
        return false;
    }
    return room->linkShowtime(this);
}

Movie* Showtime::getMovie() const {
    return this->movie;
}

Room* Showtime::getRoom() const {
    return this->room;
}

bool Showtime::setMovieId(const string& movieId)
{
    if (movie != nullptr)
    {
        return false;
    }
    this->movieId = movieId;
    return true;
}

bool Showtime::setRoomId(const string& roomId)
{
    if (room != nullptr)
    {
        return false;
    }
    this->roomId = roomId;
    return true;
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
    if (ticket == nullptr)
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
        unlinkTicket(ticket);
    }
    if (seller != nullptr)
    {
        seller->unlinkInvoice(this);
        seller = nullptr;
    }
    if (member != nullptr)
    {
        member->unlinkInvoice(this);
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
    if (invoice == nullptr)
    {
        return false;
    }
    for (int i = 0; i < invoices.nodeCount(); i++)
    {
        ListNode<Invoice*>* node = invoices.getAt(i);
        if (node != nullptr && node->data == invoice)
        {
            invoices.erase(i);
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
    if (invoice == nullptr)
    {
        return false;
    }
    for (int i = 0; i < invoices.nodeCount(); i++)
    {
        ListNode<Invoice*>* node = invoices.getAt(i);

        if (node != nullptr && node->data == invoice)
        {
            invoices.erase(i);
            return true;
        }
    }
    return false;
}
```
