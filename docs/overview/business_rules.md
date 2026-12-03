# Quy tắc nghiệp vụ

Tài liệu mô tả các quy tắc nghiệp vụ của hệ thống quản lý bán vé rạp chiếu phim PBL2.

## 1. Quyền và phạm vi

### 1.1. Tài khoản và phân quyền

- Hệ thống sử dụng chung Model `User` cho hai vai trò ADMIN và STAFF.
- Tài khoản bị vô hiệu hóa không được đăng nhập.
- Người dùng phải đăng nhập và có Permission tương ứng để thực hiện nghiệp vụ.
- Quyền được xác định thông qua cặp `(role, permissionCode)` trong file `role_permissions.txt`.
- Service sử dụng `AuthService::requirePermission()` để kiểm tra quyền.
- GUI sử dụng `hasPermission()` để điều chỉnh các chức năng được hiển thị.
- Vai trò ADMIN không tự động được cấp quyền nếu bảng quyền không chứa Permission tương ứng.
- Khi kiểm tra quyền, `AuthService` kiểm tra lại trạng thái hoạt động của tài khoản.

### 1.2. Bảng quyền mặc định

| Permission | ADMIN | STAFF |
|---|---|---|
| `MOVIE_VIEW` | Có | Có |
| `MOVIE_ADD` | Có | Không |
| `MOVIE_UPDATE` | Có | Không |
| `MOVIE_DELETE` | Có | Không |
| `ROOM_VIEW` | Có | Có |
| `ROOM_ADD` | Có | Không |
| `ROOM_UPDATE` | Có | Không |
| `ROOM_DELETE` | Có | Không |
| `SEAT_VIEW` | Có | Có |
| `SEAT_ADD` | Có | Không |
| `SEAT_UPDATE` | Có | Không |
| `SEAT_DELETE` | Có | Không |
| `SHOWTIME_VIEW` | Có | Có |
| `SHOWTIME_ADD` | Có | Không |
| `SHOWTIME_UPDATE` | Có | Không |
| `SHOWTIME_CANCEL` | Có | Không |
| `SHOWTIME_DELETE` | Có | Không |
| `STAFF_VIEW` | Có | Không |
| `STAFF_ADD` | Có | Không |
| `STAFF_UPDATE` | Có | Không |
| `STAFF_DEACTIVATE` | Có | Không |
| `MEMBER_VIEW` | Có | Có |
| `MEMBER_ADD` | Có | Có |
| `MEMBER_UPDATE` | Có | Có |
| `TICKET_SELL` | Có | Có |
| `TICKET_CANCEL` | Có | Không |
| `INVOICE_VIEW_OWN` | Có | Có |
| `INVOICE_VIEW_ALL` | Có | Không |
| `REPORT_VIEW` | Có | Không |
| `PRICING_VIEW` | Có | Có |
| `PRICING_UPDATE` | Có | Không |

Hệ thống có 31 mã Permission. Theo file `data/role_permissions.txt` mặc định:

- ADMIN có 31 quyền.
- STAFF có 10 quyền.

Quyền thực tế phụ thuộc vào dữ liệu phân quyền được nạp, không phụ thuộc vào các điều kiện role viết cứng trong Service.

### 1.3. Quy tắc kiểm tra quyền

- `INVOICE_VIEW_OWN`: Xem hóa đơn do chính tài khoản đang đăng nhập lập.
- `INVOICE_VIEW_ALL`: Xem hóa đơn của tất cả nhân viên.
- `PRICING_VIEW`: Xem bảng giá và sử dụng các hàm tính giá, tiền giảm, tiền thực trả và điểm tích lũy.
- `PRICING_UPDATE`: Cập nhật giá vé và tỷ lệ ưu đãi.
- Nghiệp vụ bán vé cần `TICKET_SELL` và quyền sử dụng các hàm tính giá của `PricingService`.
- Quyền hủy vé không thay thế các điều kiện nghiệp vụ khi hủy vé.

File quyền bị thiếu, sai định dạng hoặc có cặp quyền trùng lặp sẽ làm quá trình nạp thất bại. File rỗng không cấp quyền cho người dùng.

`RolePermissionRepository` hiện chưa kiểm tra mã Permission được nạp có thuộc danh mục 31 mã quyền hay không.

Hệ thống chỉ đọc cấu hình phân quyền từ file TXT, không có chức năng cấp hoặc thu hồi quyền trực tiếp trên giao diện.

### 1.4. Phạm vi hệ thống

- Quản lý và bán vé trực tiếp tại quầy.
- Sử dụng một bộ dữ liệu TXT trong một phiên làm việc.
- Khách hàng không cần tài khoản đăng nhập.
- Việc thu tiền và hoàn tiền được xác nhận tại quầy.
- Không hỗ trợ đặt vé trực tuyến, thanh toán điện tử, quản lý ca làm việc, phân hạng thành viên hoặc đổi điểm.

## 2. Phim, phòng chiếu, ghế và suất chiếu

### 2.1. Phim

- Mỗi phim có mã định danh duy nhất.
- Phim có tên, thể loại, thời lượng, độ tuổi tối thiểu, ngày bắt đầu chiếu, ngày kết thúc chiếu và trạng thái hoạt động.
- Thời lượng phim phải lớn hơn 0.
- Độ tuổi tối thiểu không được âm.
- Ngày bắt đầu chiếu không được sau ngày kết thúc chiếu.

Đối với phim đang hoạt động:

- Phim sắp chiếu: Ngày hiện tại trước ngày bắt đầu chiếu.
- Phim đang chiếu: Ngày hiện tại nằm trong khoảng từ ngày bắt đầu đến ngày kết thúc chiếu.

Nhân viên xác nhận khách hàng đáp ứng điều kiện độ tuổi trước khi bán vé.

### 2.2. Phòng chiếu

- Mỗi phòng chiếu có mã định danh duy nhất.
- Phòng có tên, số hàng, số cột và trạng thái hoạt động.
- Số hàng và số cột phải lớn hơn 0.
- Không thay đổi kích thước phòng đã có suất chiếu tham chiếu.
- Không thay đổi kích thước phòng làm vị trí ghế hiện có nằm ngoài sơ đồ.
- Không ngừng hoạt động phòng còn suất chiếu tương lai chưa bị hủy.
- Không xóa phòng còn ghế hoặc suất chiếu tham chiếu.

### 2.3. Ghế

- Ghế thuộc một phòng chiếu.
- Mã ghế là duy nhất trong phạm vi phòng.
- Vị trí ghế được xác định bằng hàng và cột.
- Vị trí ghế phải nằm trong kích thước phòng.
- Không có hai ghế cùng vị trí trong một phòng.
- Ô không có ghế được xem là ô trống.

Hệ thống hỗ trợ ba loại ghế:

| Loại ghế | Ý nghĩa |
|---|---|
| `STANDARD` | Ghế thường |
| `VIP` | Ghế VIP |
| `COUPLE` | Ghế đôi |

Ghế đôi được quản lý bằng một mã ghế và một vị trí logic, bán bằng một vé dành cho hai người.

Model `Room` quản lý danh sách ghế bằng danh sách liên kết đôi. Model `Seat` không lưu trạng thái đã bán.

Trạng thái ghế đã bán được xác định theo từng suất chiếu dựa trên dữ liệu Ticket.

Quy tắc cập nhật sơ đồ ghế:

- Không thêm, sửa hoặc xóa ghế nếu phòng có suất chiếu tương lai chưa bị hủy và suất đó đã từng phát sinh vé.
- Chỉ cập nhật loại ghế, không thay đổi mã và vị trí ghế thông qua chức năng sửa ghế.
- Không xóa ghế đã từng xuất hiện trong vé, kể cả vé đã hủy.

### 2.4. Suất chiếu

Mỗi suất chiếu thuộc một phim và một phòng chiếu, có thời điểm bắt đầu, thời điểm kết thúc và trạng thái.

| Trạng thái lưu trữ | Ý nghĩa |
|---|---|
| `SCHEDULED` | Suất chiếu chưa bị hủy |
| `CANCELLED` | Suất chiếu đã bị hủy |

Trạng thái sắp chiếu, đang chiếu và đã kết thúc được xác định dựa trên thời gian.

**Tạo và cập nhật suất chiếu**

- Phim và phòng chiếu phải tồn tại và đang hoạt động.
- Thời điểm bắt đầu phải nằm trong tương lai.
- Ngày chiếu phải thuộc khoảng ngày chiếu của phim.
- Thời điểm kết thúc bằng thời điểm bắt đầu cộng thời lượng phim.
- Không trùng lịch sử dụng cùng một phòng chiếu.
- Khoảng nghỉ tối thiểu giữa hai suất trong cùng phòng là 15 phút.
- Không tính suất đã hủy khi kiểm tra trùng lịch.
- Không tính chính suất đang sửa khi kiểm tra trùng lịch.
- Không cập nhật suất chiếu đã bắt đầu hoặc đã bị hủy.
- Không cập nhật suất chiếu đã từng phát sinh vé, kể cả vé đã hủy.

Thời điểm kết thúc được lưu riêng trong dữ liệu suất chiếu. Việc thay đổi thời lượng phim không tự động thay đổi thời điểm kết thúc của các suất đã tạo.

**Hủy suất chiếu**

- Suất chiếu phải có trạng thái `SCHEDULED`.
- Suất chiếu chưa bắt đầu.
- Không còn vé có trạng thái `SOLD` thuộc suất chiếu.
- Hủy suất chiếu không tự động hủy các vé đã bán.

**Xóa suất chiếu**

- Suất chiếu phải tồn tại.
- Suất chiếu chưa từng phát sinh Ticket, kể cả Ticket đã hủy.
- Không có Invoice tham chiếu đến suất chiếu.

`ShowtimeService::removeShowtime()` kiểm tra lịch sử Ticket và Invoice trước khi gọi Repository để xóa.

## 3. Giá vé, ưu đãi và thành viên

### 3.1. Giá vé

Giá vé được xác định dựa trên loại ghế.

Giá trị mặc định trong constructor `Pricing()`:

| Loại ghế | Giá mặc định |
|---|---:|
| STANDARD | 70.000 đồng |
| VIP | 100.000 đồng |
| COUPLE | 160.000 đồng |

Các giá trị trên là giá trị mặc định của Model `Pricing`. Giá sử dụng trong nghiệp vụ được lấy từ cấu hình đã nạp trong `pricing.txt`.

- Giá vé phải lớn hơn 0.
- Giá vé được lưu bằng kiểu `double`, đơn vị VND.
- Người có `PRICING_UPDATE` được phép cập nhật giá theo từng loại ghế.
- Cấu hình giá được ghi xuống file trước khi cập nhật dữ liệu trong RAM.

### 3.2. Loại vé và ưu đãi

Hệ thống hỗ trợ hai loại vé:

| Loại vé | Ý nghĩa |
|---|---|
| `REGULAR` | Vé thông thường |
| `STUDENT` | Vé học sinh, sinh viên |

Loại vé độc lập với loại ghế.

Tỷ lệ ưu đãi mặc định trong constructor `Pricing()`:

| Đối tượng | Tỷ lệ giảm |
|---|---:|
| Học sinh, sinh viên | 10% |
| Thành viên | 5% |

Quy tắc áp dụng:

- Tỷ lệ giảm giá nằm trong khoảng từ 0 đến 100%.
- Không cộng dồn các ưu đãi.
- Nếu khách hàng đủ điều kiện hưởng nhiều ưu đãi, áp dụng tỷ lệ giảm cao nhất.
- Nhân viên chịu trách nhiệm xác nhận điều kiện hưởng ưu đãi học sinh, sinh viên tại quầy.

Công thức tính:

```text
Tiền giảm = Giá gốc × Tỷ lệ giảm / 100

Tiền thực trả = Giá gốc - Tiền giảm
```

Giá gốc, tiền giảm và tiền thực trả được lưu trên từng vé tại thời điểm bán.

Thay đổi cấu hình giá hoặc tỷ lệ ưu đãi không làm thay đổi giá trị của các vé đã bán.

### 3.3. Thành viên

- Mỗi thành viên có mã định danh duy nhất.
- Thành viên có họ tên, số điện thoại và điểm tích lũy.
- Số điện thoại gồm 10 chữ số, bắt đầu bằng chữ số 0.
- Không có hai thành viên cùng số điện thoại.
- Thành viên mới có 0 điểm.
- Điểm tích lũy không được âm.
- Không chỉnh sửa điểm trực tiếp thông qua chức năng quản lý thành viên.
- Điểm được cập nhật thông qua nghiệp vụ bán vé và hủy vé.

### 3.4. Tích điểm

Thành viên được cộng một điểm cho mỗi 10.000 đồng thực trả trên từng vé.

```text
Điểm của vé = Phần nguyên(Tiền thực trả / 10000)

Điểm của hóa đơn = Tổng điểm của các vé
```

- Nếu giao dịch không có thành viên, điểm tích lũy bằng 0.
- Điểm được tính riêng trên từng vé rồi cộng lại.
- Điểm đã cộng được lưu trên từng vé.
- Điểm thành viên được cập nhật sau khi tạo thành công hóa đơn và toàn bộ vé trong RAM.
- Khi hủy vé, thu hồi đúng số điểm đã cộng của vé đó.

Quy tắc tích điểm được cài đặt trong `PricingService`, không phải một trường cấu hình của `pricing.txt`.

## 4. Bán vé

### 4.1. Điều kiện bán vé

- Người dùng có Permission cần thiết.
- Suất chiếu tồn tại, có trạng thái `SCHEDULED` và chưa bắt đầu.
- Ghế phải thuộc phòng của suất chiếu.
- Ghế chưa có vé `SOLD` trong suất chiếu.
- Danh sách ghế được chọn không được rỗng hoặc trùng lặp.
- Loại vé phải hợp lệ.
- Thành viên phải tồn tại nếu giao dịch có sử dụng thông tin thành viên.
- Khách hàng đã được xác nhận đáp ứng điều kiện độ tuổi.
- Nhân viên đã xác nhận thanh toán.

### 4.2. Chọn ghế

- Ghế đã bán không được chọn.
- Người dùng có thể chọn hoặc bỏ chọn ghế.
- Chức năng Undo bỏ lựa chọn ghế gần nhất.
- Khi đổi suất chiếu hoặc xóa lựa chọn, danh sách ghế đang chọn được làm mới.
- Các ghế đang chọn chỉ được lưu tạm trong bộ nhớ, chưa tạo Ticket hoặc Invoice.

### 4.3. Quy trình bán vé

1. Chọn phim và suất chiếu.
2. Chọn các ghế còn trống.
3. Chọn loại vé cho từng ghế.
4. Gắn thông tin thành viên nếu có.
5. Tính giá vé, ưu đãi, tổng tiền và điểm tích lũy.
6. Xác nhận điều kiện độ tuổi và thanh toán.
7. Kiểm tra lại các điều kiện nghiệp vụ.
8. Tạo hóa đơn và các vé tương ứng.
9. Cập nhật điểm thành viên nếu có.
10. Thông báo kết quả giao dịch.

### 4.4. Vé và hóa đơn

- Mỗi hóa đơn có ít nhất một vé.
- Tất cả vé trong cùng hóa đơn phải thuộc cùng một suất chiếu.
- Một hóa đơn được lập bởi một tài khoản và có thể liên kết với một thành viên.
- Mỗi vé tương ứng với một ghế trong suất chiếu.
- Vé mới có trạng thái `SOLD`.
- Tổng tiền hóa đơn bằng tổng tiền thực trả của các vé thuộc hóa đơn.
- Không có hai vé `SOLD` cùng ghế trong cùng suất chiếu.

### 4.5. Xử lý giao dịch thất bại

Nếu quá trình thêm vé thất bại, `BookingService` thực hiện rollback các vé đã thêm và hóa đơn vừa tạo.

Điểm thành viên chỉ được cập nhật sau khi tạo thành công toàn bộ vé và hóa đơn.

`BookingService` thực hiện các thay đổi trên dữ liệu trong RAM, không trực tiếp ghi file TXT.

## 5. Hủy vé

### 5.1. Điều kiện hủy vé

- Người dùng có Permission `TICKET_CANCEL`.
- Vé tồn tại và có trạng thái `SOLD`.
- Suất chiếu của vé chưa bắt đầu.
- Các liên kết giữa vé, hóa đơn, ghế và suất chiếu phải hợp lệ.
- Có lý do hủy vé hợp lệ.
- Nhân viên đã xác nhận hoàn tiền.
- Thành viên phải có đủ số điểm cần thu hồi nếu vé đã được tích điểm.

### 5.2. Xử lý hủy vé

- Cho phép hủy từng vé trong hóa đơn.
- Chuyển trạng thái vé từ `SOLD` sang `CANCELLED`.
- Tiền hoàn bằng toàn bộ tiền thực trả của vé.
- Lưu thời điểm hủy, mã người hủy, lý do hủy và tiền hoàn.
- Ghế của vé được giải phóng trong suất chiếu.
- Thu hồi số điểm đã cộng của vé nếu hóa đơn có thành viên.
- Giữ nguyên số điểm đã cộng ban đầu trên bản ghi vé để đối chiếu.
- Không xóa bản ghi vé đã hủy.
- Không cho phép hủy lại vé đã hủy.
- Không thay đổi tổng tiền ban đầu của hóa đơn.

Nếu điểm thành viên không đủ để thu hồi, hệ thống từ chối hủy vé.

### 5.3. Trạng thái hóa đơn

Trạng thái hóa đơn được xác định dựa trên trạng thái các vé thuộc hóa đơn.

| Trạng thái | Điều kiện |
|---|---|
| `ACTIVE` | Tất cả vé có trạng thái SOLD |
| `PARTIALLY_CANCELLED` | Có cả vé SOLD và CANCELLED |
| `CANCELLED` | Tất cả vé có trạng thái CANCELLED |

```text
Tổng tiền hoàn = Tổng tiền hoàn của các vé đã hủy

Tiền còn lại = Tổng tiền hóa đơn - Tổng tiền hoàn
```

Trạng thái hóa đơn, tổng tiền hoàn và tiền còn lại được tính từ dữ liệu vé, không lưu thành các trường riêng trong `invoices.txt`.

## 6. Lịch sử giao dịch và báo cáo

### 6.1. Lịch sử giao dịch

Lịch sử hóa đơn được tra cứu theo thời điểm lập hóa đơn.

Phạm vi truy cập:

- `INVOICE_VIEW_OWN`: Chỉ xem hóa đơn do chính tài khoản lập. Danh sách lịch sử giới hạn trong ngày hiện tại; có thể tra cứu hóa đơn cũ của mình theo mã.
- `INVOICE_VIEW_ALL`: Xem hóa đơn của tất cả nhân viên và tra cứu theo nhiều ngày.
- Nếu có cả hai quyền, áp dụng phạm vi `INVOICE_VIEW_ALL`.

Thông tin tra cứu gồm hóa đơn, danh sách vé, trạng thái hóa đơn, tổng tiền ban đầu, tiền hoàn và tiền còn lại.

### 6.2. Khoảng thời gian thống kê

Các hàm thống kê sử dụng khoảng thời gian `[from, to)`:

- Bao gồm thời điểm `from`.
- Không bao gồm thời điểm `to`.

Khi người dùng chọn khoảng ngày trên giao diện, ngày kết thúc được chuyển thành thời điểm 00:00 của ngày tiếp theo.

### 6.3. Thống kê doanh thu

**Tổng tiền bán vé**

Tổng tiền ban đầu của các hóa đơn được lập trong khoảng thời gian thống kê.

**Tổng tiền hoàn**

Tổng tiền hoàn của các vé có thời điểm hủy nằm trong khoảng thời gian thống kê.

**Doanh thu thực tế**

```text
Doanh thu thực tế = Tổng tiền bán vé - Tổng tiền hoàn
```

Doanh thu thực tế có thể âm nếu tiền hoàn trong kỳ lớn hơn tiền bán vé trong kỳ.

### 6.4. Thống kê số lượng vé

- Số vé bán: Tổng số vé thuộc các hóa đơn được lập trong khoảng thời gian thống kê, kể cả vé đã hủy.
- Số vé hủy: Tổng số vé có thời điểm hủy nằm trong khoảng thời gian thống kê.
- Một vé ghế đôi được tính là một vé.

### 6.5. Thống kê theo phim

- Doanh thu theo phim được tính bằng tổng tiền thực trả của các vé còn trạng thái `SOLD`, thuộc phim tương ứng và có hóa đơn được lập trong kỳ.
- Số vé bán theo phim được tính trên các vé còn trạng thái `SOLD` có hóa đơn được lập trong kỳ.
- Xếp hạng phim theo doanh thu giảm dần.
- Nếu hai phim có cùng doanh thu, sắp xếp theo mã phim tăng dần.
- Chỉ đưa phim có vé phù hợp vào kết quả xếp hạng.

Doanh thu theo phim có thể khác với doanh thu thực tế theo kỳ do cách xác định thời điểm bán và thời điểm hoàn tiền.

### 6.6. Điều kiện thống kê

- Người dùng phải có Permission `REPORT_VIEW`.
- Khoảng thời gian thống kê phải hợp lệ.
- Các Repository cần thiết phải được nạp dữ liệu.
- Mã phim phải tồn tại khi thống kê theo phim.
- Số lượng phim yêu cầu khi xếp hạng phải lớn hơn 0.
- Các liên kết giữa Invoice, Ticket và Showtime phải hợp lệ.
- Tổng tiền thực trả của các vé phải khớp với tổng tiền hóa đơn trong ngưỡng sai số được kiểm tra.
- Dữ liệu vé và thông tin hủy vé phải hợp lệ.

`ReportService` kiểm tra tính toàn vẹn của dữ liệu trước khi thống kê, kể cả dữ liệu nằm ngoài khoảng thời gian được yêu cầu.

## 7. Sửa, xóa và toàn vẹn dữ liệu

### 7.1. Mã định danh

- Mã định danh không được thay đổi thông qua chức năng cập nhật.
- Mã định danh phải duy nhất trong phạm vi quản lý tương ứng.
- Các mã được sinh bằng `IdGenerator` dựa trên những mã đang tồn tại trong dữ liệu.
- Mã mới được xác định bằng số lớn nhất hiện có cộng một.
- Nếu bản ghi có mã lớn nhất bị xóa, mã đó có thể được cấp lại.
- Không sử dụng file lưu bộ đếm ID riêng.

### 7.2. Sửa và xóa dữ liệu

**Phim**

- Không ngừng hoạt động phim còn suất chiếu tương lai chưa bị hủy.
- Không sửa khoảng ngày chiếu làm suất chiếu tương lai nằm ngoài khoảng ngày mới.
- Không xóa phim còn suất chiếu tham chiếu.

**Phòng chiếu, ghế và suất chiếu**

Thực hiện theo các điều kiện được quy định tại mục 2.

**Nhân viên**

- Chức năng quản lý nhân viên chỉ áp dụng đối với tài khoản STAFF.
- Không thay đổi role thông qua chức năng cập nhật nhân viên.
- Không xóa tài khoản nhân viên.
- Sử dụng trạng thái hoạt động để kích hoạt hoặc vô hiệu hóa tài khoản.

**Thành viên**

- Không chỉnh sửa trực tiếp điểm tích lũy.
- Không có chức năng xóa thành viên.

**Vé và hóa đơn**

- Không xóa vé hoặc hóa đơn đã tạo thành công thông qua các chức năng nghiệp vụ.
- Hủy vé bằng cách thay đổi trạng thái và lưu thông tin hủy.
- Các thao tác xóa trong quá trình rollback được sử dụng để xử lý giao dịch tạo vé và hóa đơn thất bại.

### 7.3. Toàn vẹn dữ liệu

- Kiểm tra dữ liệu trước khi thêm hoặc cập nhật.
- Các mã tham chiếu phải liên kết với đối tượng tương ứng.
- Duy trì liên kết giữa các đối tượng khi thêm, sửa hoặc xóa dữ liệu.
- Giữ nguyên giá vé, tiền giảm, tiền thực trả và điểm đã cộng tại thời điểm bán.
- Tên phim, phòng chiếu và nhân viên được hiển thị theo dữ liệu danh mục hiện tại.

### 7.4. Lưu dữ liệu

- Các nghiệp vụ quản lý, bán vé và hủy vé cập nhật dữ liệu trong RAM.
- `ApplicationContext::saveAll()` điều phối quá trình ghi dữ liệu xuống các file TXT.
- Cấu hình giá được lưu ngay khi cập nhật thành công.
- File cấu hình phân quyền chỉ được đọc trong quá trình hoạt động.
- Không thực hiện lưu toàn bộ dữ liệu nếu các Repository cần thiết chưa được nạp thành công.
- Khi phát hiện lỗi nghiêm trọng trong giao dịch hoặc quá trình lưu, ứng dụng có cơ chế khóa lưu để hạn chế các thay đổi tiếp theo.

`FileIO::writeLines()` ghi dữ liệu vào file tạm trước khi thay thế file gốc.

Các file TXT được lưu lần lượt, không có cơ chế giao dịch đồng thời trên nhiều file. Nếu quá trình lưu thất bại giữa chừng, dữ liệu giữa các file có thể không đồng nhất.

Chi tiết được mô tả trong [Định dạng dữ liệu](data_format.md).