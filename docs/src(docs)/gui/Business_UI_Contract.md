# Business – UI Contract

> DRAFT v1.1 – đã rà soát Contract B13 và Contract architecture | Nhánh `refactor/ui` | Backend nền: `75ec4309002cf67010aaf0d713ea3eba19fb92f6`.

Tài liệu dành cho AI triển khai Qt GUI. Đọc cùng `gui.md`, wireframe và `KeHoachRefactorUI.md`. Header và implementation Backend hiện tại là nguồn xác minh API; không sử dụng Contract B13 làm chuẩn. Nếu phát hiện mâu thuẫn, báo cáo, không tự sửa Backend.

## 1. Quy ước tích hợp

- View/adapter chỉ gọi Service; ApplicationContext sở hữu Repository và Service, quản lý vòng đời và load/save. Không đọc/ghi TXT từ View.
- Dùng `AuthService::hasPermission(code)` để điều chỉnh nút/menu. Service kiểm tra quyền thực tế; không xét role cứng. Không khôi phục `isAdmin`, `isStaff`, `requireAdmin`.
- Con trỏ truy vấn là dữ liệu mượn, chỉ đọc; không delete, không setter, không const_cast. Giữ ID và truy vấn lại sau thay đổi; không cache con trỏ qua reload/xóa.
- `false` là thao tác không thành công; `nullptr` có thể là không tìm thấy/không được truy cập; vector rỗng có thể là không có kết quả. Bắt exception tại biên UI, báo lỗi rõ ràng, không biến lỗi thành số liệu 0 hay thành công.
- Với Movie/Room/Showtime/Staff/Member, hàm add nhận con trỏ đầu vào nhưng Service tạo bản sao và sinh ID. GUI vẫn sở hữu đầu vào; có thể dùng đối tượng cục bộ và truyền địa chỉ. Không tự sinh ID, không kỳ vọng ID được ghi ngược vào đầu vào. Seat khác: đối tượng được chuyển sở hữu khi add thành công; thất bại/exception thì caller giải phóng. Đối chiếu implementation trước khi gọi.
- Update nhận đối tượng giá trị mới, giữ mã và các trường bất biến; không sửa trực tiếp bản ghi đang nạp. Đọc constructor Model thực tế trước khi tạo đối tượng.
- Ngày `YYYY-MM-DD`, DateTime `YYYY-MM-DDTHH:mm:ss` theo giờ Việt Nam; khoảng lọc `[from,to)`, ngày cuối trên UI chuyển thành 00:00 ngày kế tiếp. Tiền double VND; chỉ format khi hiển thị, không làm tròn giá trị nghiệp vụ. Chuỗi điện thoại giữ số 0 đầu.

## 2. ApplicationContext

Constructor Service (thứ tự và kiểu dependency theo header tại commit nền):

```cpp
AuthService(IRepository<User>&, RolePermissionRepository&);
MovieService(IRepository<Movie>&, AuthService&);
RoomService(IRepository<Room>&, AuthService&);
SeatService(IRepository<Seat>&, IRepository<Showtime>&, IRepository<Ticket>&, AuthService&);
ShowtimeService(IRepository<Showtime>&, IRepository<Movie>&, IRepository<Ticket>&, IRepository<Invoice>&, AuthService&);
StaffService(IRepository<User>&, AuthService&);
MemberService(IRepository<Member>&, AuthService&);
PricingService(PricingRepository&, AuthService&);
InvoiceService(IRepository<Invoice>&, IRepository<Ticket>&, AuthService&);
ReportService(IRepository<Invoice>&, IRepository<Ticket>&, IRepository<Movie>&, IRepository<Showtime>&, AuthService&);
BookingService(IRepository<Showtime>&, IRepository<Seat>&, IRepository<Ticket>&, IRepository<Invoice>&, IRepository<Member>&, PricingService&, AuthService&);
```

Ví dụ initializer (tên biến minh họa):

```cpp
auth(userRepo, permissionRepo)
movies(movieRepo, auth)
rooms(roomRepo, auth)
seats(seatRepo, showtimeRepo, ticketRepo, auth)
showtimes(showtimeRepo, movieRepo, ticketRepo, invoiceRepo, auth)
staff(userRepo, auth)
members(memberRepo, auth)
pricing(pricingRepo, auth)
invoices(invoiceRepo, ticketRepo, auth)
reports(invoiceRepo, ticketRepo, movieRepo, showtimeRepo, auth)
booking(showtimeRepo, seatRepo, ticketRepo, invoiceRepo, memberRepo, pricing, auth)
```

Khai báo Repository trước Service phụ thuộc; thứ tự khởi tạo/hủy theo thứ tự khai báo thành viên C++. Include trực tiếp header Repository cụ thể. Nạp một lần theo dependency: User, Permission, Pricing, Member, Movie, Room; sau đó Seat, Showtime; Invoice; cuối cùng Ticket. Kiểm tra mọi kết quả load và exception trước khi cho đăng nhập. Không tự tạo file thiếu, dùng fixture hoặc seed tài khoản mặc định trên dữ liệu thật. Xác định đường dẫn data rõ ràng, không phụ thuộc ngẫu nhiên vào working directory.

## 3. API và quyền theo Service

Ký hiệu: `string` = `std::string`, `vector` = `std::vector`. Bảng liệt kê API public, bỏ qualifier namespace cho dễ đọc; khi code dùng header thật. Movie, Room, Seat, Showtime, Staff, Member đều có `bool load()` và `bool save()` dành cho quản lý vòng đời dữ liệu; Pricing có `load()` nhưng không có `save()` public ở Service.

### 3.1 AuthService – LoginView, MainWindow

| API | Kết quả / sử dụng |
|---|---|
| `login(username,password)` | bool; chỉ vào ứng dụng khi thành công |
| `logout()` | void; xóa trạng thái phiên và màn hình nhạy cảm |
| `getCurrentUser() const` | const User*; thông tin phiên hiện tại |
| `isLoggedIn() const` | bool |
| `hasPermission(permission) const` | bool; quyền nút/menu |
| `requireLogin() const` | const User&; có thể ném lỗi |
| `requirePermission(permission) const` | const User&; có thể ném lỗi |

Mỗi lần login xóa phiên cũ trước khi kiểm tra. User chưa load ném runtime_error; username/password rỗng, sai thông tin, tài khoản inactive hoặc role không hợp lệ trả false. getCurrentUser trả nullptr nếu phiên không hợp lệ; hasPermission trả false nếu phiên hoặc bảng quyền chưa hợp lệ. Login thành công không đồng nghĩa có quyền nghiệp vụ. Không lưu mật khẩu vào log hoặc UI lịch sử. Nếu phiên không còn hợp lệ, quay về đăng nhập. Role chỉ để hiển thị, không cấp quyền. Không có API sửa bảng quyền.

### 3.2 MovieService – MovieManagementView, Catalog/Booking

| API | Quyền | Trả về |
|---|---|---|
| `addMovie(Movie*)` | MOVIE_ADD | bool |
| `updateMovie(const Movie&)` | MOVIE_UPDATE | bool |
| `setMovieActive(movieId,active)` | MOVIE_UPDATE | bool |
| `removeMovie(movieId)` | MOVIE_DELETE | bool |
| `findMovieById(movieId)` / `getMovieAt(index)` | MOVIE_VIEW | const Movie* |
| `getMovieCount()` | MOVIE_VIEW | int |
| `getNowShowingMovies()` / `getComingSoonMovies()` / `searchMoviesByTitle(keyword)` | MOVIE_VIEW | vector<const Movie*> |

Trường Model: movieId, title, genre, durationMinutes, minAge, releaseDate, endDate, active. Thêm phim không nhập ID. Hiển thị tên, thể loại, thời lượng, tuổi tối thiểu, ngày phát hành/kết thúc, active. Tách bật/tắt khỏi update thông tin; Service quyết định ràng buộc suất chiếu. Không tự xóa liên kết.

### 3.3 RoomService – RoomManagementView

| API | Quyền | Trả về |
|---|---|---|
| `addRoom(Room*)` | ROOM_ADD | bool |
| `updateRoom(const Room&)` / `setRoomActive(roomId,active)` | ROOM_UPDATE | bool |
| `removeRoom(roomId)` | ROOM_DELETE | bool |
| `findRoomById(roomId)` / `getRoomAt(index)` | ROOM_VIEW | const Room* |
| `getRoomCount()` | ROOM_VIEW | int |

Trường Model: roomId, name, rowCount, columnCount, active. Hiển thị kích thước, tên, active. Bật/tắt qua API riêng. Không tự tạo/xóa toàn bộ ghế khi sửa kích thước; để Service/Repository kiểm tra ràng buộc.

### 3.4 SeatService – SeatMapView

| API | Quyền | Trả về |
|---|---|---|
| `addSeat(Seat*)` | SEAT_ADD | bool |
| `updateSeat(const Seat&)` | SEAT_UPDATE | bool |
| `removeSeat(roomId,seatId)` | SEAT_DELETE | bool |
| `findSeatById(roomId,seatId)` / `getSeatAt(index)` | SEAT_VIEW | const Seat* |
| `getSeatCount()` | SEAT_VIEW | int |

Trường Model: roomId, seatId, row, column, seatType. Khóa ghép roomId/seatId, hàng/cột bắt đầu 1. STANDARD/VIP/COUPLE; ô trống không phải ghế, ghế đôi một ID/một vị trí logic, hiển thị rộng hơn. Không lưu trạng thái bán trên Seat. Không đổi mã/vị trí ghế qua update. Service kiểm tra khóa sơ đồ và lịch sử vé; helper private không gọi từ UI. Không khóa mọi phòng chỉ vì đã có suất chiếu.

Sơ đồ bán vé dùng màu giao diện: STANDARD `#DBEAFE`, VIP `#FEF3C7`, COUPLE `#F3E8FF`, đang chọn `#16A34A` kèm dấu tick, đã bán `#EF4444`, vị trí không có ghế `#F1F5F9`. Màu chọn được khôi phục theo loại ghế khi bỏ chọn, Undo, xóa lựa chọn hoặc đổi suất; trạng thái bán vẫn lấy từ BookingService.

Sơ đồ quản lý ghế dùng chung `SeatPalette.h` với sơ đồ bán vé cho màu loại ghế, ô trống, kích thước, khoảng cách, bo góc và nhãn hàng/cột. Ô trống của màn quản lý vẫn có dấu `+` để thêm ghế. Trạng thái đang chọn/đã bán theo suất chỉ thuộc màn bán vé; quản lý sơ đồ phòng không tự gán trạng thái bán cho Seat.

### 3.5 ShowtimeService – ShowtimeManagementView

| API | Quyền | Trả về |
|---|---|---|
| `addShowtime(Showtime*)` | SHOWTIME_ADD | bool |
| `updateShowtime(const Showtime&)` | SHOWTIME_UPDATE | bool |
| `cancelShowtime(showtimeId)` | SHOWTIME_CANCEL | bool |
| `removeShowtime(showtimeId)` | SHOWTIME_DELETE | bool |
| `findShowtimeById(showtimeId)` / `getShowtimeAt(index)` | SHOWTIME_VIEW | const Showtime* |
| `getShowtimeCount()` | SHOWTIME_VIEW | int |

Trường Model: showtimeId, movieId, roomId, startAt, endAt, status. Chọn phim/phòng qua Service tương ứng và quyền VIEW. Đầu vào startAt, endAt = startAt + thời lượng phim (dùng DateTime helper hiện có để tạo đầu vào); Service xác minh. SCHEDULED/CANCELLED, trạng thái kết thúc chỉ để hiển thị. Không sửa suất đã bắt đầu hoặc từng có vé. Hủy suất không tự hủy vé; xóa khác hủy, chỉ xóa khi không có lịch sử Ticket/Invoice. Backend kiểm tra xung đột lịch và khoảng nghỉ.

GUI suy ra nhãn Sắp chiếu, Đang chiếu, Đã kết thúc từ `startAt`/`endAt` của suất SCHEDULED; CANCELLED luôn hiển thị Đã hủy. Nút Sửa và Hủy suất chỉ khả dụng với suất SCHEDULED chưa bắt đầu, nhưng Service vẫn xác minh quyền, lịch sử vé và lịch chiếu lúc thực hiện. Nút Xóa không bị khóa chỉ vì suất đã qua; Service quyết định theo lịch sử Ticket/Invoice. Khi API trả `false` mà không nêu nguyên nhân, GUI không khẳng định nguyên nhân cụ thể.

### 3.6 StaffService – StaffManagementView

| API | Quyền | Trả về |
|---|---|---|
| `addStaff(User*)` | STAFF_ADD | bool |
| `updateStaff(const User&)` | STAFF_UPDATE | bool |
| `setStaffActive(staffId,active)` | STAFF_DEACTIVATE | bool |
| `findStaffById(staffId)` / `findStaffByUsername(username)` / `getStaffAt(index)` | STAFF_VIEW | const User* |
| `getStaffCount()` | STAFF_VIEW | int |

Trường Model: userId, username, password, fullName, role, active. Chỉ quản lý STAFF, không đổi role, không xóa. Thay deactivateStaff cũ bằng setStaffActive(false/true). Không hiển thị mật khẩu trong bảng; khi sửa thông tin không vô tình ghi mật khẩu rỗng hoặc đổi mật khẩu. Kiểm tra lại phiên sau thay đổi trạng thái tài khoản.

### 3.7 MemberService – MemberManagementView, Booking

| API | Quyền | Trả về |
|---|---|---|
| `addMember(Member*)` | MEMBER_ADD | bool |
| `updateMember(const Member&)` | MEMBER_UPDATE | bool |
| `findMemberById(memberId)` / `findMemberByPhone(phone)` / `getMemberAt(index)` | MEMBER_VIEW | const Member* |
| `getMemberCount()` | MEMBER_VIEW | int |

Trường Model: memberId, fullName, phone, points. Tên, số điện thoại duy nhất, điểm ban đầu 0; giữ điểm hiện tại khi sửa thông tin. Không xóa, không chỉnh điểm, không thêm email/hạng thẻ/đổi điểm. BookingService quản lý điểm.

### 3.8 PricingService – PricingManagementView, Booking

| API | Quyền | Trả về |
|---|---|---|
| `getPricing() const` | PRICING_VIEW | const Pricing* |
| `updateSeatPrice(SeatType,newPrice)` | PRICING_UPDATE | bool |
| `updateDiscountRate(DiscountType,newRate)` | PRICING_UPDATE | bool |
| `getBasePrice(SeatType) const` | PRICING_VIEW | double |
| `calculateDiscount(basePrice,TicketType,isMember) const` | PRICING_VIEW | double |
| `calculatePaidAmount(basePrice,discountAmount) const` | PRICING_VIEW | double |
| `calculatePoints(paidAmount,isMember) const` | PRICING_VIEW | int |

SeatType STANDARD/VIP/COUPLE; DiscountType STUDENT/MEMBER. Ba giá dương, hai tỷ lệ 0–100. Đọc giá thực tế, không hardcode mặc định. Mỗi update ghi TXT ngay trước khi đổi RAM; không có update hàng loạt nguyên tử. Nếu sửa nhiều trường, báo kết quả từng trường và đọc lại giá thực tế. Không tự tính giá, giảm giá hoặc điểm. Không có cấu hình tỷ lệ tích điểm thứ sáu. Năm trường Pricing: standardPrice, vipPrice, couplePrice, studentDiscount, memberDiscount. Tỷ lệ ưu đãi cao nhất đủ điều kiện, không cộng dồn; tiền thực trả = giá gốc trừ tiền giảm. Điểm = floor(paidAmount / 10000) trên từng vé nếu có thành viên, nếu không là 0. Tổng điểm là tổng điểm từng vé, không tính trên tổng hóa đơn. Đây là ý nghĩa để hiển thị, không phải yêu cầu sao chép công thức vào GUI. Giá và tỷ lệ phải hữu hạn; 100% giảm có thể cho tiền trả 0.

Biểu mẫu GUI nhập ba giá bằng VND nguyên, hiển thị dấu nhóm nghìn theo locale Việt Nam và bước tăng/giảm 1.000 đồng; nhập trực tiếp vẫn đến hàng đơn vị. Hai tỷ lệ giữ tối đa 6 chữ số thập phân Backend hỗ trợ và ẩn số 0 dư. Giá cũ có phần lẻ được hiển thị đúng trên thẻ tổng quan, giữ nguyên khi lưu trường khác; thay bằng giá nguyên mới cần xác nhận rõ trước mọi lần ghi. Giá cũ vượt độ chính xác 6 chữ số bị khóa sửa để tránh ghi đè mất dữ liệu. Các quy tắc này chỉ thuộc UI; Backend vẫn dùng `double` và schema TXT hiện hành.

### 3.9 BookingService Simple – BookingAdapter, BookingView, TicketCancellationView

```cpp
struct BookingItem { std::string seatId; TicketType ticketType; };
struct BookingSummary {
    std::vector<double> ticketPrices;
    double totalAmount = 0;
    int earnedPoints = 0;
};
struct CancellationSummary {
    const Ticket* ticket = nullptr;
    bool canCancel = false;
    double refundAmount = 0;
    int revokedPoints = 0;
};
```

| API | Quyền | Trả về |
|---|---|---|
| `getAvailableSeats(showtimeId)` | TICKET_SELL | vector<const Seat*> |
| `calculateBooking(showtimeId,items,memberId,summary)` | TICKET_SELL + PRICING_VIEW gián tiếp | bool |
| `createBooking(showtimeId,items,memberId,ageConfirmed,paymentConfirmed,invoiceId)` | TICKET_SELL + PRICING_VIEW gián tiếp | bool |
| `previewCancellation(ticketId,summary)` | TICKET_CANCEL | bool; xuất `CancellationSummary&` |
| `cancelTicket(ticketId,reason,refundConfirmed)` | TICKET_CANCEL | bool |

`items` là const vector<BookingItem>&; `summary` là BookingSummary& đầu ra; `invoiceId` là string& đầu ra. memberId rỗng nếu khách lẻ. TicketType REGULAR/STUDENT.

getAvailableSeats trả vector rỗng khi chưa load Showtime/Seat/Ticket, suất không tồn tại, không SCHEDULED, đã bắt đầu, phòng thiếu/inactive hoặc không còn ghế khả dụng. Không thể phân biệt mọi nguyên nhân chỉ bằng vector rỗng. Dùng trạng thái load của ApplicationContext và dữ liệu suất/phòng được phép đọc để giải thích; nếu chưa xác định được, báo “Không có ghế khả dụng hoặc suất không hợp lệ”, không khẳng định hết ghế. Thiếu quyền ném ngoại lệ.

Luồng bán: chọn phim/suất tương lai → lấy ghế còn trống → chọn ghế và loại vé → chọn thành viên tùy chọn → calculateBooking → xác nhận tuổi và thu tiền tại quầy → createBooking → hiển thị mã hóa đơn, làm mới ghế/điểm/lịch sử. Chọn phim/phòng/suất/thành viên qua API VIEW tương ứng; không giả định TICKET_SELL cấp mọi quyền đọc. Ghế đã chọn chỉ là trạng thái UI; undo theo stack lựa chọn gần nhất, đổi suất/bỏ giao dịch xóa lựa chọn. Giá từng vé theo thứ tự items; tính lại khi đổi ghế/loại vé/thành viên. Không tự giữ ghế trong Repository trước khi bán. Chặn nhấn xác nhận lặp; Service tính lại và kiểm tra ghế lúc tạo giao dịch. Không tự đặt ageConfirmed/paymentConfirmed=true nếu chưa xác nhận thực tế. Nhân viên kiểm tra điều kiện học sinh, ghế đôi học sinh cần cả hai đủ điều kiện.

Luồng hủy sau khi GUI tích hợp G02: gọi `previewCancellation(ticketId,summary)` với `TICKET_CANCEL` → chỉ khi trả `true` mới dùng `summary.ticket` dạng const để hiển thị vé → nếu `canCancel=true`, hiển thị `refundAmount` và `revokedPoints` do Service trả → nhập lý do → xác nhận đã hoàn tiền tại quầy → gọi `cancelTicket()` một lần → làm mới ghế, điểm, hóa đơn, báo cáo. Preview trả `false` và reset summary khi không tìm thấy vé, Repository chưa load hoặc liên kết dữ liệu sai; không hiển thị con trỏ cũ hay coi kết quả đó là vé hợp lệ. Với vé hợp lệ nhưng không thể hủy, preview trả `true`, `canCancel=false`, tiền/điểm dự kiến bằng 0; khóa nút hủy. Thiếu quyền ném exception. Chỉ vé SOLD trước giờ chiếu, liên kết hợp lệ và đủ điểm Member mới có thể hủy; Service kiểm tra lại toàn bộ điều kiện khi `cancelTicket()` được gọi, vì preview có thể hết hiệu lực. Hủy hoàn toàn bộ paidAmount, thu hồi pointsEarned, không xóa vé/hóa đơn, không đổi totalAmount và không tự lưu TXT. Không tự xác nhận `refundConfirmed` hoặc tự tính tiền/điểm trong GUI.

Booking chỉ đổi RAM, không save, không storageFailed. Rollback khi thêm Ticket thất bại; nếu rollback ném lỗi, RAM có thể chưa nhất quán. Không báo đã khôi phục hoặc tự thử lại giao dịch; chặn thao tác ghi tiếp và báo lỗi nghiêm trọng để xử lý an toàn. Không tự ghi dữ liệu nghi ngờ khi thoát.

### 3.10 InvoiceService – InvoiceHistoryView, SalesHistoryAdapter

| API | Trả về |
|---|---|
| `findInvoiceById(invoiceId)` | const Invoice* |
| `getInvoiceTickets(invoiceId)` | vector<const Ticket*> gồm cả SOLD và CANCELLED của hóa đơn |
| `getInvoiceHistory(from,to,staffId="",memberId="")` | vector<const Invoice*> |
| `getInvoiceStatus(invoiceId)` | InvoiceStatus |
| `getRefundAmount(invoiceId)` | double |
| `getRemainingAmount(invoiceId)` | double |

Trường Invoice: invoiceId, showtimeId, staffId, memberId, createdAt, totalAmount. Trường Ticket: ticketId, invoiceId, showtimeId, seatId, ticketType, basePrice, discountAmount, paidAmount, pointsEarned, status, cancelledAt, cancelledBy, cancelReason, refundAmount. `getInvoiceTickets()` trả con trỏ mượn chỉ đọc; GUI không sửa dữ liệu qua con trỏ liên kết của Model dù hạn chế const sâu vẫn còn.

Tất cả yêu cầu INVOICE_VIEW_ALL hoặc INVOICE_VIEW_OWN; ALL ưu tiên nếu có cả hai. OWN chỉ hóa đơn do mình lập, lịch sử trong ngày hiện tại, tra mã hóa đơn cũ của mình được phép. Không dùng role để chọn phạm vi. ALL xem nhiều ngày/người lập; lọc tùy chọn bằng ID. Không lấy toàn bộ rồi lọc quyền tại UI. Trạng thái ACTIVE/PARTIALLY_CANCELLED/CANCELLED, tổng gốc không đổi. Dùng Service để lấy trạng thái, hoàn và còn lại. Không tự tính lại từ bảng hiển thị. InvoiceHistoryView lấy chi tiết SOLD/CANCELLED qua `getInvoiceTickets()` sau khi tra lại hóa đơn theo quyền; danh sách vé rỗng hợp lệ hiện thông báo riêng. Lịch sử sắp createdAt giảm dần, hòa thì invoiceId tăng dần. `findInvoiceById()` chỉ trả nullptr khi không có mã; hóa đơn người khác ngoài phạm vi OWN ném runtime_error. Hai API tra cứu/lịch sử cần InvoiceRepository đã load; không bảo đảm đã đối chiếu vé. `getInvoiceTickets()` và ba API trạng thái/tiền cần thêm TicketRepository, kiểm tra liên kết, tổng tiền, trạng thái và tiền hoàn; mã không tồn tại ném invalid_argument. Thiếu quyền, chưa load hoặc dữ liệu không nhất quán truyền lỗi từ Service; GUI báo lỗi, không hiển thị danh sách vé rỗng như kết quả hợp lệ và không tự load/save. Khoảng lọc sai hoặc OWN vượt ngày hiện tại ném invalid_argument; lọc staff khác khi OWN ném runtime_error. ACTIVE = toàn SOLD, PARTIALLY_CANCELLED = có cả hai trạng thái, CANCELLED = toàn CANCELLED.

### 3.11 ReportService – ReportView, SalesHistoryAdapter

Tất cả yêu cầu REPORT_VIEW, không cần role ADMIN.

| API | Trả về | Ý nghĩa |
|---|---|---|
| `getTotalSales(from,to)` | double | Tổng hóa đơn lập trong kỳ |
| `getTotalRefund(from,to)` | double | Tiền hoàn theo thời điểm hủy |
| `getActualRevenue(from,to)` | double | Bán trừ hoàn, có thể âm |
| `getSoldTicketCount(from,to)` | int | Vé tạo trong kỳ, kể cả đã hủy |
| `getCancelledTicketCount(from,to)` | int | Vé hủy trong kỳ |
| `getMovieRevenue(movieId,from,to)` | double | Vé còn SOLD của hóa đơn lập trong kỳ |
| `getMovieSoldTicketCount(movieId,from,to)` | int | Số vé còn SOLD của phim có hóa đơn lập trong `[from,to)`; vé đôi tính một |
| `getTopMovies(from,to,limit)` | vector<const Movie*> | Xếp theo doanh thu giảm, hòa theo ID tăng |

Mọi API báo cáo cần Invoice/Ticket/Showtime đã load; các API theo phim cần thêm Movie. Khoảng thời gian sai, limit không dương hoặc mã phim không tồn tại ném invalid_argument; thiếu quyền, chưa load, liên kết hoặc số liệu sai ném runtime_error. Service kiểm tra toàn bộ dữ liệu, kể cả ngoài kỳ; không bỏ qua lỗi tổng paidAmount không khớp totalAmount. Kỳ hợp lệ không có dữ liệu trả 0 hoặc vector rỗng. limit dương. Top chỉ gồm phim có vé phù hợp, kể cả doanh thu 0. `getMovieSoldTicketCount()` dùng `REPORT_VIEW`, cùng bộ lọc với `getMovieRevenue()`: chỉ đếm vé còn SOLD của phim theo thời điểm lập hóa đơn `[from,to)`, loại CANCELLED, vé đôi tính một, phim tồn tại nhưng không có vé phù hợp trả 0. `getSoldTicketCount()` vẫn đếm mọi vé tạo trong kỳ, kể cả đã hủy. ReportView lấy số vé theo phim từ Service với cùng khoảng thời gian với doanh thu/top, không tự tính lại. Nếu Service phát hiện dữ liệu lỗi, kể cả ngoài kỳ, hiển thị lỗi thay vì báo cáo 0 hoặc giữ số liệu cũ như thể mới.

## 4. Quyền và điều hướng

Dùng quyền VIEW tương ứng cho màn hình danh mục; nút thêm/sửa/xóa/bật tắt theo bảng trên. Booking cần TICKET_SELL, tính tiền cần thêm PRICING_VIEW; các danh sách chọn cần quyền VIEW thực tế. Tra và hủy vé qua BookingService cần TICKET_CANCEL; xem lịch sử hóa đơn cần OWN hoặc ALL; báo cáo cần REPORT_VIEW. Nếu quyền tùy chỉnh thiếu dependency đọc, hiển thị giới hạn rõ ràng, không bypass. Không có UI quản trị quyền. Bảng 31 quyền và role mặc định xem business_rules.md, không hardcode role mặc định trong GUI.

## 5. Lưu dữ liệu và đóng ứng dụng

- Theo BookingService Simple, giao dịch bán/hủy và thay đổi danh mục thông thường nằm trong RAM; tầng ứng dụng chịu trách nhiệm lưu khi thoát. Pricing là ngoại lệ ghi ngay. Không tự thêm save sau mỗi giao dịch.
- ApplicationContext quản lý saveAll; lưu các Repository nghiệp vụ đã nạp hợp lệ, gồm User/Movie/Room/Seat/Showtime/Member/Invoice/Ticket. Không ghi lại bảng quyền chỉ đọc; không cần ghi lại Pricing nếu không có thay đổi chưa lưu.
- `saveAll()` ghi theo dependency như load; thứ tự này không bảo đảm nguyên tử. Sau lỗi ghi, khóa lưu tiếp trong phiên, báo tệp lỗi, tệp đã ghi và nguy cơ tệp hiện tại bị thay đổi một phần.
- MainWindow xử lý closeEvent: nếu lưu thất bại, không tự đóng hoặc bỏ qua lỗi; cho người dùng biết dữ liệu có thể chưa lưu đầy đủ. Không tự ghi lại từ RAM không nhất quán sau rollback lỗi. Không tự reload làm mất thay đổi chưa lưu.
- Không save khi load thất bại. Không dùng dữ liệu thật để test lỗi ghi. Không hứa phục hồi sau crash: ghi tuần tự nhiều TXT chưa có transaction/backup recovery; lỗi giữa chừng có thể làm dữ liệu không nhất quán. Kiểm thử đóng/mở lại và lỗi ghi là bắt buộc trước nghiệm thu GUI.

### Phân loại lỗi tại GUI

- Từ chối nghiệp vụ thông thường: false, thiếu quyền, đầu vào không hợp lệ; giữ dữ liệu nhập, cho sửa hoặc quay lại, không báo thành công.
- Lỗi toàn vẹn/load/save/rollback: báo chi tiết an toàn, khóa thao tác ghi liên quan; nếu không xác định được RAM còn nhất quán sau lỗi giao dịch, chặn saveAll và yêu cầu xử lý. Không dựa duy nhất vào loại runtime_error để phân biệt, vì Backend chưa có mã lỗi có cấu trúc. Không tự retry thu/hoàn tiền.
- Xác nhận thu/hoàn tiền tại quầy không phải giao dịch điện tử; nếu thao tác Service thất bại sau xác nhận, thông báo rõ cần đối soát tại quầy, không tự coi tiền đã được đảo ngược.

**Rà soát lưu trữ 02/12/2026:** `FileIO::writeLines()` mở tệp đích bằng `ofstream` và ghi trực tiếp; lỗi giữa chừng có thể cắt tệp. `Repository<T>::save()` gọi FileIO sau serialize; `PricingRepository::update()` chỉ đổi RAM khi ghi thành công, nhưng tệp giá vẫn có thể hỏng nếu FileIO thất bại. Một lượt sửa nhiều giá có thể thành công một phần; GUI báo từng trường đã ghi, đọc lại RAM và khóa sửa tiếp nếu một lần ghi lỗi. Trong ứng dụng, lỗi này cũng gọi `ApplicationContext::blockSaving()`. `saveAll()` ghi tám tệp tuần tự, dừng và khóa sau lỗi; đã ghi trước đó không được rollback. `MainWindow::closeEvent` báo lỗi và giữ cửa sổ mở; chưa kiểm thử tương tác đóng thật vì target GUI chưa build. Đề xuất Backend tối thiểu cho giai đoạn sau: FileIO ghi tệp tạm rồi thay thế an toàn, kiểm tra flush/close; để bảo đảm nhiều tệp cùng nhất quán cần thêm journal/backup và quy trình phục hồi được thiết kế riêng. Chưa có cơ chế đó, không tự nhận lưu nguyên tử hoặc phục hồi được sau crash.

## 6. API gap và giới hạn hiện tại

| Vấn đề | Cách xử lý |
|---|---|
| G01: Invoice trả const Invoice* nhưng getTicketAt hiện không const | Đã tích hợp `InvoiceService::getInvoiceTickets()` vào chi tiết hóa đơn; test GUI 16/16 PASS với Repository thực trong thư mục tạm. Không const_cast hoặc truy cập Repository từ View |
| G02: tra cứu và xem trước hủy | Đã tích hợp `previewCancellation()`/`CancellationSummary` với `TICKET_CANCEL`; test GUI 30/30 PASS. Đổi mã xóa lý do/xác nhận/preview; Backend kiểm tra lại khi hủy, kể cả sau thay đổi bên ngoài |
| Không có API hỏi trước khóa sơ đồ | Gọi thao tác SeatService, xử lý từ chối; không sao chép helper private |
| G03: số vé SOLD theo phim | Đã tích hợp `getMovieSoldTicketCount()` vào ReportView với cùng kỳ `[from,to)`; test GUI 16/16 PASS, không tự đếm tại GUI |
| Không có API quản trị quyền, xóa Staff/Member, đổi điểm | Không thêm chức năng giả |
| ID lớn nhất đã xóa có thể được cấp lại | Không cache ID như danh tính vĩnh viễn qua thay đổi dữ liệu |
| G05: lỗi giao dịch/ghi TXT giữa chừng | Exception bán/hủy và lỗi ghi giá/lưu gọi `blockSaving()`; MainWindow khóa trang ngay, khóa vẫn giữ sau logout/login. Test tích hợp Bước 16 đã xác nhận `closeEvent` từ chối đóng khi RAM đáng ngờ, `saveAll()` bị chặn và TXT không đổi. Chưa mô phỏng rollback thất bại thực qua GUI hoặc mọi View ghi; lưu đa file chưa nguyên tử. G05 vẫn PARTIAL |

Nếu gap cản trở chức năng bắt buộc, Codex báo API cần bổ sung, lý do, quyền và ảnh hưởng; chờ nhóm duyệt trước khi sửa Backend. Ghi gap và trạng thái vào KeHoachRefactorUI.md, không cần file riêng.

## 7. Tiêu chí nghiệm thu tích hợp

- Build C++17/Qt6 Widgets thành công, không còn API cũ; cập nhật CMake và test GUI theo file thực tế.
- Kiểm tra quyền mặc định và quyền tùy chỉnh, đăng xuất/phiên hết hiệu lực, dữ liệu rỗng, false/null/exception.
- CRUD danh mục, bật/tắt, lịch sử tham chiếu, giá, bán/hủy, undo, hóa đơn OWN/ALL, báo cáo và làm mới liên màn hình.
- Kiểm tra giao dịch RAM, lưu khi thoát, mở lại, lỗi load/save, không ghi đè dữ liệu thật; test rollback lỗi còn thiếu phải được ghi nhận.
- Chạy hồi quy Backend (mốc mới 528 PASS cho 11 Service sau G03; mốc sau G02 là 512 PASS) và GUI; ghi kết quả thực tế, không coi mốc cũ là kết quả mới.

## 8. Nguồn tham chiếu và ưu tiên

- [Mã nguồn Backend tại commit nền](https://github.com/duyhoangbk2007/PBL2/tree/75ec4309002cf67010aaf0d713ea3eba19fb92f6/src/business): chuẩn API và hành vi hiện tại.
- [BookingService Simple](../business/BookingService_Simple.md), các tài liệu Service cùng thư mục `../business/`.
- [Quy tắc nghiệp vụ](../../overview/business_rules.md), [định dạng TXT](../../overview/data_format.md), [PermissionDesign](../../architecture/PermissionDesign.md).
- Contract B13 và Contract architecture cũ chỉ tham khảo; không dùng chữ ký, quyền, ownership hay cơ chế save cũ để ghi đè hợp đồng mới. Nếu docs overview còn ghi trạng thái triển khai cũ, đối chiếu code và báo mâu thuẫn.

Nguồn: header 11 Service tại commit nền, implementation danh mục/Invoice đã đối chiếu, BookingService Simple đã rà soát ở commit Hoàng và tích hợp, business_rules.md, data_format.md. Các đề xuất về closeEvent, thứ tự save và UX là yêu cầu triển khai GUI, chưa phải hành vi đã kiểm thử. Wireframe và checkout GUI mới cần Codex đọc trực tiếp khi triển khai.
