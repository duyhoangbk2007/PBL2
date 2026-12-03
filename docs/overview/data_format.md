# Định dạng dữ liệu TXT

Tài liệu mô tả định dạng dữ liệu, các ràng buộc và cơ chế đọc, ghi file TXT của hệ thống PBL2.

## 1. Quy ước chung

### 1.1. Định dạng file

- Dữ liệu được lưu bằng file TXT với mã hóa UTF-8.
- Mỗi bản ghi nằm trên một dòng.
- Các trường được phân tách bằng ký tự `|`.
- Không có dòng tiêu đề.
- Số lượng và thứ tự trường phải đúng với định dạng của từng file.
- Trường văn bản không chứa ký tự `|`, ký tự xuống dòng hoặc ký tự điều khiển.
- Trường tùy chọn không có giá trị được để rỗng, giữ nguyên dấu phân cách.

### 1.2. Kiểu dữ liệu

| Dữ liệu | Định dạng |
|---|---|
| Ngày | `YYYY-MM-DD` |
| Ngày giờ | `YYYY-MM-DDTHH:mm:ss` |
| Số nguyên | Chuỗi chữ số biểu diễn số nguyên |
| Tiền | Số thực `double`, đơn vị VND |
| Boolean | `0` hoặc `1` |
| Enum | Chuỗi chữ hoa tương ứng với giá trị enum |

Tiền được lưu bằng dấu chấm `.` làm dấu thập phân, không sử dụng dấu phân cách hàng nghìn và không chấp nhận giá trị NaN hoặc Infinity.

`DateTime` sử dụng thời gian địa phương của máy tính. Khi sử dụng tại Việt Nam, máy tính cần được thiết lập múi giờ UTC+07:00.

### 1.3. Mã định danh

Các mã do `IdGenerator` sinh gồm tiền tố ba chữ cái và bốn chữ số.

| Thực thể | Tiền tố | Ví dụ |
|---|---|---|
| User | USR | `USR0001` |
| Movie | MOV | `MOV0001` |
| Room | ROM | `ROM0001` |
| Showtime | SHW | `SHW0001` |
| Ticket | TKT | `TKT0001` |
| Invoice | INV | `INV0001` |
| Member | MEM | `MEM0001` |

Quy tắc sinh mã:

- Số thứ tự nằm trong khoảng từ 1 đến 9999.
- Mã mới được sinh bằng cách lấy số lớn nhất trong danh sách ID hiện có rồi cộng một.
- Nếu danh sách rỗng, số thứ tự bắt đầu từ 0001.
- Nếu ID đầu vào không hợp lệ hoặc đã hết dải số, `IdGenerator` ném ngoại lệ.
- Mã lớn nhất đã bị xóa có thể được cấp lại.
- Không sử dụng file lưu bộ đếm ID riêng.

Mã ghế `seatId` được quản lý riêng trong phạm vi từng phòng chiếu, ví dụ `A01`.

## 2. Cấu trúc các file dữ liệu

Hệ thống sử dụng 10 file TXT.

Các dòng tên trường dưới đây chỉ mô tả cấu trúc bản ghi, không được ghi thành dòng tiêu đề trong file dữ liệu.

### 2.1. users.txt

Lưu thông tin tài khoản.

**Định dạng:**

```text
userId|username|password|fullName|role|active
```

| Trường | Ý nghĩa |
|---|---|
| `userId` | Mã tài khoản |
| `username` | Tên đăng nhập |
| `password` | Mật khẩu |
| `fullName` | Họ và tên |
| `role` | Vai trò |
| `active` | Trạng thái hoạt động |

**Ràng buộc:**

- `userId` có tiền tố USR và không trùng lặp.
- `username` không trùng lặp, phân biệt chữ hoa và chữ thường.
- Tên đăng nhập không có khoảng trắng ở đầu hoặc cuối.
- `role` nhận giá trị ADMIN hoặc STAFF.
- `active` nhận giá trị 0 hoặc 1.

Mật khẩu được lưu dưới dạng văn bản trong phiên bản hiện tại.

**Repository:** `UserRepository`.

### 2.2. role_permissions.txt

Lưu cấu hình phân quyền theo vai trò.

**Định dạng:**

```text
ROLE|PERMISSION_CODE
```

| Trường | Ý nghĩa |
|---|---|
| `ROLE` | Vai trò người dùng |
| `PERMISSION_CODE` | Mã quyền |

**Ví dụ:**

```text
ADMIN|MOVIE_ADD
STAFF|MOVIE_VIEW
STAFF|TICKET_SELL
```

**Ràng buộc:**

- ROLE nhận giá trị ADMIN hoặc STAFF.
- Mỗi dòng chứa đúng hai trường.
- Không trùng cặp `(ROLE, PERMISSION_CODE)`.
- Mã quyền phân biệt chữ hoa và chữ thường.
- Không có cặp quyền tương ứng nghĩa là không được cấp quyền.
- File rỗng không cấp quyền nào.

Danh mục hiện tại gồm 31 mã Permission, được mô tả trong [Quy tắc nghiệp vụ](business_rules.md).

`RolePermissionRepository` hiện chưa kiểm tra mã quyền có thuộc danh mục 31 mã Permission hay không.

File này chỉ được đọc trong quá trình hoạt động của ứng dụng.

**Repository:** `RolePermissionRepository`.

### 2.3. movies.txt

Lưu thông tin phim.

**Định dạng:**

```text
movieId|title|genre|durationMinutes|minAge|releaseDate|endDate|active
```

| Trường | Ý nghĩa |
|---|---|
| `movieId` | Mã phim |
| `title` | Tên phim |
| `genre` | Thể loại |
| `durationMinutes` | Thời lượng phim, tính bằng phút |
| `minAge` | Độ tuổi tối thiểu |
| `releaseDate` | Ngày bắt đầu chiếu |
| `endDate` | Ngày kết thúc chiếu |
| `active` | Trạng thái hoạt động |

**Ràng buộc:**

- `movieId` có tiền tố MOV và không trùng lặp.
- `durationMinutes` lớn hơn 0.
- `minAge` không âm.
- `releaseDate` không lớn hơn `endDate`.
- `active` nhận giá trị 0 hoặc 1.

**Repository:** `MovieRepository`.

### 2.4. rooms.txt

Lưu thông tin phòng chiếu.

**Định dạng:**

```text
roomId|name|rowCount|columnCount|active
```

| Trường | Ý nghĩa |
|---|---|
| `roomId` | Mã phòng |
| `name` | Tên phòng |
| `rowCount` | Số hàng |
| `columnCount` | Số cột |
| `active` | Trạng thái hoạt động |

**Ràng buộc:**

- `roomId` có tiền tố ROM và không trùng lặp.
- `rowCount` và `columnCount` lớn hơn 0.
- `active` nhận giá trị 0 hoặc 1.

Thông tin các ghế của phòng được lưu trong `seats.txt`.

**Repository:** `RoomRepository`.

### 2.5. seats.txt

Lưu thông tin ghế của các phòng chiếu.

**Định dạng:**

```text
roomId|seatId|row|column|seatType
```

| Trường | Ý nghĩa |
|---|---|
| `roomId` | Mã phòng chứa ghế |
| `seatId` | Mã ghế |
| `row` | Vị trí hàng |
| `column` | Vị trí cột |
| `seatType` | Loại ghế |

**Ràng buộc:**

- `roomId` phải tham chiếu đến phòng tồn tại.
- Cặp `(roomId, seatId)` không trùng lặp.
- Không trùng vị trí `(roomId, row, column)`.
- Hàng và cột bắt đầu từ 1.
- Vị trí ghế phải nằm trong kích thước phòng.
- `seatType` nhận giá trị STANDARD, VIP hoặc COUPLE.

Ghế đôi được lưu bằng một bản ghi với một mã ghế và một vị trí logic.

File không lưu trạng thái ghế đã bán. Trạng thái này được xác định từ dữ liệu vé theo từng suất chiếu.

**Repository:** `SeatRepository`.

### 2.6. showtimes.txt

Lưu thông tin suất chiếu.

**Định dạng:**

```text
showtimeId|movieId|roomId|startAt|endAt|status
```

| Trường | Ý nghĩa |
|---|---|
| `showtimeId` | Mã suất chiếu |
| `movieId` | Mã phim |
| `roomId` | Mã phòng |
| `startAt` | Thời điểm bắt đầu |
| `endAt` | Thời điểm kết thúc |
| `status` | Trạng thái suất chiếu |

**Ràng buộc:**

- `showtimeId` có tiền tố SHW và không trùng lặp.
- `movieId` phải tham chiếu đến phim tồn tại.
- `roomId` phải tham chiếu đến phòng tồn tại.
- `endAt` phải sau `startAt`.
- `status` nhận giá trị SCHEDULED hoặc CANCELLED.
- Các suất chưa bị hủy trong cùng phòng không được trùng lịch, tính cả khoảng nghỉ tối thiểu 15 phút.

Thời điểm kết thúc được lưu riêng và được xác định theo thời lượng phim khi tạo hoặc cập nhật suất chiếu.

**Repository:** `ShowtimeRepository`.

### 2.7. members.txt

Lưu thông tin thành viên.

**Định dạng:**

```text
memberId|fullName|phone|points
```

| Trường | Ý nghĩa |
|---|---|
| `memberId` | Mã thành viên |
| `fullName` | Họ và tên |
| `phone` | Số điện thoại |
| `points` | Điểm tích lũy hiện tại |

**Ràng buộc:**

- `memberId` có tiền tố MEM và không trùng lặp.
- `phone` gồm 10 chữ số, bắt đầu bằng 0.
- Số điện thoại không trùng lặp.
- `points` là số nguyên không âm.

Theo quy tắc nghiệp vụ, điểm thành viên được cộng khi bán vé và thu hồi khi hủy vé.

`MemberRepository` kiểm tra tính hợp lệ của điểm khi nạp nhưng không tự đối chiếu số điểm với toàn bộ lịch sử vé và hóa đơn.

**Repository:** `MemberRepository`.

### 2.8. pricing.txt

Lưu cấu hình giá vé và tỷ lệ ưu đãi.

Mỗi dòng có định dạng:

```text
KEY|VALUE
```

File chứa đúng năm khóa.

| Khóa | Ý nghĩa |
|---|---|
| `STANDARD` | Giá ghế thường |
| `VIP` | Giá ghế VIP |
| `COUPLE` | Giá ghế đôi |
| `STUDENT_DISCOUNT` | Tỷ lệ giảm giá học sinh, sinh viên |
| `MEMBER_DISCOUNT` | Tỷ lệ giảm giá thành viên |

**Ví dụ theo giá trị mặc định của `Pricing()`:**

```text
STANDARD|70000
VIP|100000
COUPLE|160000
STUDENT_DISCOUNT|10
MEMBER_DISCOUNT|5
```

**Ràng buộc:**

- File có đúng năm dòng.
- Mỗi khóa xuất hiện đúng một lần.
- Không chấp nhận khóa không hợp lệ.
- Giá vé là số thực hữu hạn và lớn hơn 0.
- Tỷ lệ giảm giá nằm trong khoảng từ 0 đến 100%.

Thứ tự các khóa khi nạp có thể thay đổi. Khi ghi, các khóa được lưu theo thứ tự trong ví dụ trên.

`PricingRepository` sử dụng `std::to_string()` để chuyển giá trị số thành chuỗi khi ghi file.

Quy tắc tích điểm không được lưu trong `pricing.txt`.

**Repository:** `PricingRepository`.

### 2.9. invoices.txt

Lưu thông tin hóa đơn.

**Định dạng:**

```text
invoiceId|showtimeId|staffId|memberId|createdAt|totalAmount
```

| Trường | Ý nghĩa |
|---|---|
| `invoiceId` | Mã hóa đơn |
| `showtimeId` | Mã suất chiếu |
| `staffId` | Mã tài khoản lập hóa đơn |
| `memberId` | Mã thành viên |
| `createdAt` | Thời điểm lập hóa đơn |
| `totalAmount` | Tổng tiền ban đầu của hóa đơn |

**Ràng buộc:**

- `invoiceId` có tiền tố INV và không trùng lặp.
- `showtimeId` phải tham chiếu đến suất chiếu tồn tại.
- `staffId` phải tham chiếu đến tài khoản tồn tại.
- `memberId` có thể rỗng; nếu có giá trị thì phải tham chiếu đến thành viên tồn tại.
- `createdAt` phải có định dạng ngày giờ hợp lệ.
- `totalAmount` không âm.

Theo quy tắc nghiệp vụ:

- Mỗi hóa đơn có ít nhất một vé.
- Các vé thuộc cùng hóa đơn phải có cùng mã suất chiếu.
- Tổng tiền hóa đơn bằng tổng tiền thực trả ban đầu của các vé, kể cả vé đã hủy.

File không lưu danh sách mã vé, trạng thái hóa đơn, tổng tiền hoàn hoặc tiền còn lại. Các thông tin này được xác định từ dữ liệu vé.

**Repository:** `InvoiceRepository`.

### 2.10. tickets.txt

Lưu thông tin vé và thông tin hủy vé.

**Định dạng:**

```text
ticketId|invoiceId|showtimeId|seatId|ticketType|basePrice|discountAmount|paidAmount|pointsEarned|status|cancelledAt|cancelledBy|cancelReason|refundAmount
```

| Trường | Ý nghĩa |
|---|---|
| `ticketId` | Mã vé |
| `invoiceId` | Mã hóa đơn |
| `showtimeId` | Mã suất chiếu |
| `seatId` | Mã ghế |
| `ticketType` | Loại vé |
| `basePrice` | Giá gốc |
| `discountAmount` | Số tiền giảm |
| `paidAmount` | Số tiền thực trả |
| `pointsEarned` | Số điểm đã cộng |
| `status` | Trạng thái vé |
| `cancelledAt` | Thời điểm hủy |
| `cancelledBy` | Mã tài khoản hủy vé |
| `cancelReason` | Lý do hủy |
| `refundAmount` | Số tiền hoàn |

**Ràng buộc chung:**

- `ticketId` có tiền tố TKT và không trùng lặp.
- `invoiceId` phải tham chiếu đến hóa đơn tồn tại.
- `showtimeId` phải tham chiếu đến suất chiếu tồn tại.
- Suất chiếu của vé phải trùng với suất chiếu của hóa đơn.
- `seatId` phải thuộc phòng của suất chiếu.
- `ticketType` nhận giá trị REGULAR hoặc STUDENT.
- `status` nhận giá trị SOLD hoặc CANCELLED.
- Các giá trị tiền và điểm không âm.
- `discountAmount` không vượt quá `basePrice`.
- `paidAmount` bằng `basePrice` trừ `discountAmount`.
- Không có hai vé SOLD cùng cặp `(showtimeId, seatId)`.
- Nếu hóa đơn không có thành viên, `pointsEarned` bằng 0.

Khi đối chiếu các giá trị tiền kiểu `double`, hệ thống sử dụng ngưỡng sai số phù hợp.

**Đối với vé SOLD:**

- `cancelledAt` để rỗng.
- `cancelledBy` để rỗng.
- `cancelReason` để rỗng.
- `refundAmount` bằng 0.

**Đối với vé CANCELLED:**

- Có đầy đủ thời điểm hủy, mã người hủy và lý do hủy.
- `cancelledBy` có định dạng mã User.
- `refundAmount` bằng `paidAmount`.
- Thời điểm hủy không trước thời điểm lập hóa đơn và phải trước thời điểm bắt đầu suất chiếu.
- `pointsEarned` giữ nguyên giá trị ban đầu.

Quyền thực hiện hủy vé được kiểm tra tại Service, không được xác định chỉ từ trường `cancelledBy`.

**Repository:** `TicketRepository`.

## 3. Nạp và kiểm tra dữ liệu

### 3.1. Thứ tự nạp dữ liệu

`ApplicationContext::load()` điều phối quá trình nạp dữ liệu theo thứ tự:

1. `users.txt`.
2. `role_permissions.txt`.
3. `pricing.txt`.
4. `members.txt`.
5. `movies.txt`.
6. `rooms.txt`.
7. `seats.txt`.
8. `showtimes.txt`.
9. `invoices.txt`.
10. `tickets.txt`.

Các đối tượng được tham chiếu phải được nạp trước các đối tượng có liên kết đến chúng.

Nếu không nạp được dữ liệu tài khoản hoặc phân quyền, ứng dụng không thể tiếp tục quá trình đăng nhập.

Lỗi nạp cấu hình giá, thành viên, danh mục hoặc giao dịch được ghi nhận theo từng nhóm dữ liệu.

### 3.2. Đọc file

`FileIO::readLines()` thực hiện:

1. Mở file bằng `std::ifstream`.
2. Đọc từng dòng vào `std::vector<std::string>` tạm.
3. Kiểm tra lỗi đọc file.
4. Chuyển kết quả sang danh sách đầu ra nếu đọc thành công.

Hàm trả về `false` nếu không mở hoặc đọc được file.

Hàm không tự tạo file dữ liệu khi file không tồn tại.

### 3.3. Kiểm tra và chuyển đổi dữ liệu

Repository chịu trách nhiệm:

- Phân tách các trường trong bản ghi.
- Kiểm tra số lượng trường.
- Kiểm tra kiểu dữ liệu và giá trị enum.
- Kiểm tra mã định danh và khóa trùng lặp.
- Khởi tạo đối tượng Model.
- Kiểm tra và thiết lập các liên kết giữa đối tượng.

`Repository<T>` sử dụng danh sách tạm trong quá trình nạp và chỉ chuyển dữ liệu vào danh sách quản lý khi quá trình nạp của lớp này thành công.

Các Concrete Repository thực hiện thêm những kiểm tra riêng theo từng loại dữ liệu.

### 3.4. Quản lý dữ liệu trong RAM

- `Repository<T>` sử dụng `DoublyLinkedList<T*>` để quản lý danh sách đối tượng.
- `UserRepository` sử dụng `std::unordered_map` để hỗ trợ tra cứu theo mã tài khoản và tên đăng nhập.
- `MemberRepository` sử dụng `std::unordered_map` để hỗ trợ tra cứu theo mã thành viên và số điện thoại.
- Các Model có quan hệ danh sách sử dụng `DoublyLinkedList` để lưu liên kết đến các đối tượng liên quan.

### 3.5. Kiểm tra dữ liệu liên file

Các Repository kiểm tra sự tồn tại và tính hợp lệ của các đối tượng được tham chiếu.

Một số điều kiện liên quan đến nhiều loại dữ liệu được kiểm tra tại Service.

Ví dụ:

- `BookingService` kiểm tra các điều kiện liên kết khi bán và hủy vé.
- `ReportService` kiểm tra liên kết giữa hóa đơn và vé, đồng thời đối chiếu tổng tiền hóa đơn với tổng tiền thực trả của các vé.

Quá trình nạp dữ liệu không thực hiện đối chiếu toàn bộ số điểm thành viên với lịch sử giao dịch.

## 4. Ghi dữ liệu

### 4.1. Thời điểm lưu

Phần lớn các thao tác thêm, sửa, xóa, bán vé và hủy vé được thực hiện trên dữ liệu trong RAM.

`ApplicationContext::saveAll()` chịu trách nhiệm điều phối việc lưu các Repository khi ứng dụng thực hiện lưu dữ liệu.

Riêng:

- `pricing.txt` được ghi ngay khi cập nhật cấu hình giá thành công.
- `role_permissions.txt` không được ghi bởi `saveAll()`.

### 4.2. Thứ tự lưu

`ApplicationContext::saveAll()` lưu các file theo thứ tự:

1. `users.txt`.
2. `movies.txt`.
3. `rooms.txt`.
4. `seats.txt`.
5. `showtimes.txt`.
6. `members.txt`.
7. `invoices.txt`.
8. `tickets.txt`.

Trước khi lưu, ứng dụng kiểm tra trạng thái nạp dữ liệu và trạng thái khóa lưu.

Nếu các Repository cần thiết chưa được nạp hoặc ứng dụng đang bị khóa lưu, quá trình ghi không được thực hiện.

### 4.3. Chuyển đổi và ghi dữ liệu

Repository chuyển các đối tượng thành những dòng văn bản theo định dạng của file tương ứng.

Các dòng được truyền vào `FileIO::writeLines()` để ghi toàn bộ nội dung file, không ghi nối từng bản ghi.

### 4.4. Cơ chế ghi file tạm

`FileIO::writeLines()` thực hiện:

1. Tạo đường dẫn file tạm bằng đường dẫn file gốc cộng thêm `.tmp`.
2. Mở file tạm bằng `std::ofstream`.
3. Ghi toàn bộ các dòng dữ liệu.
4. Đóng file và kiểm tra kết quả ghi.
5. Sử dụng `std::filesystem::rename()` để thay thế file gốc bằng file tạm.
6. Trả về `true` nếu thành công.

Nếu không mở được file tạm, hàm trả về `false`.

Nếu ghi file hoặc đổi tên file thất bại, hàm thực hiện dọn file tạm bằng `std::filesystem::remove()` và trả về `false`.

Cơ chế này hạn chế việc làm thay đổi nội dung file gốc khi quá trình ghi file tạm thất bại.

### 4.5. Xử lý lỗi lưu

Nếu một Repository lưu thất bại, `ApplicationContext::saveAll()`:

- Dừng quá trình lưu các file tiếp theo.
- Thực hiện khóa lưu.
- Trả về thông báo lỗi, bao gồm file lưu thất bại và danh sách file đã lưu thành công trước đó.

## 5. Giới hạn lưu trữ

- Hệ thống sử dụng nhiều file TXT độc lập.
- Quá trình lưu nhiều file được thực hiện tuần tự, không phải một giao dịch nguyên tử.
- Nếu một file lưu thất bại giữa chừng, những file đã lưu trước đó không được tự động khôi phục.
- Chưa có cơ chế sao lưu và phục hồi đồng thời toàn bộ file dữ liệu.
- Chưa có cơ chế đồng bộ nhiều tiến trình cùng ghi trên một bộ dữ liệu.

Hệ thống được thiết kế để một phiên làm việc thao tác trên một bộ dữ liệu tại một thời điểm.