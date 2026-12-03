# PBL2 – Hệ thống quản lý bán vé rạp chiếu phim

## 1. Giới thiệu

PBL2 là đồ án xây dựng **hệ thống quản lý bán vé rạp chiếu phim**, được phát triển bằng **C++17 và Qt6 Widgets**.

Ứng dụng hoạt động trên máy tính, hỗ trợ quản lý các hoạt động của rạp chiếu phim và thực hiện nghiệp vụ bán vé trực tiếp tại quầy.

Hệ thống có hai vai trò người dùng:

- **ADMIN:** Quản lý các hoạt động của rạp chiếu phim.
- **STAFF:** Thực hiện nghiệp vụ bán vé và phục vụ khách hàng.

Khách hàng không cần tài khoản đăng nhập. Nhân viên trực tiếp thao tác trên hệ thống thay cho khách hàng.

Dữ liệu được lưu trữ bằng các file TXT với mã hóa UTF-8, không sử dụng hệ quản trị cơ sở dữ liệu.

## 2. Chức năng chính

### 2.1. Đăng nhập và phân quyền

- Đăng nhập, đăng xuất.
- Xác thực thông tin và trạng thái tài khoản.
- Phân quyền theo các mã Permission.
- Kiểm tra quyền thực hiện chức năng tại tầng Business.

### 2.2. Quản lý phim

- Thêm, cập nhật và xóa phim.
- Tìm kiếm và tra cứu phim.
- Xem danh sách phim đang chiếu và sắp chiếu.
- Kích hoạt hoặc ngừng hoạt động phim.

### 2.3. Quản lý phòng chiếu và ghế

- Thêm, cập nhật, xóa và tra cứu phòng chiếu.
- Kích hoạt hoặc ngừng hoạt động phòng chiếu.
- Quản lý sơ đồ ghế của từng phòng.
- Thêm, cập nhật loại ghế và xóa ghế.
- Hỗ trợ ba loại ghế: STANDARD, VIP và COUPLE.

### 2.4. Quản lý suất chiếu

- Thêm và cập nhật suất chiếu.
- Tra cứu lịch chiếu.
- Kiểm tra thời gian chiếu và trùng lịch sử dụng phòng.
- Hủy hoặc xóa suất chiếu khi đáp ứng điều kiện nghiệp vụ.

### 2.5. Quản lý nhân viên

- Thêm tài khoản nhân viên.
- Cập nhật thông tin nhân viên.
- Tìm kiếm và tra cứu nhân viên.
- Kích hoạt hoặc vô hiệu hóa tài khoản nhân viên.

### 2.6. Quản lý thành viên

- Đăng ký thành viên.
- Cập nhật thông tin thành viên.
- Tìm kiếm và tra cứu thành viên.
- Theo dõi điểm tích lũy.

### 2.7. Quản lý giá vé và ưu đãi

- Xem bảng giá vé.
- Cập nhật giá vé theo loại ghế.
- Cập nhật tỷ lệ giảm giá dành cho sinh viên và thành viên.
- Tính giá vé, số tiền giảm giá và điểm tích lũy.

### 2.8. Bán vé

Quy trình bán vé tại quầy:

1. Chọn phim và suất chiếu.
2. Chọn ghế và loại vé.
3. Nhập thông tin thành viên nếu có.
4. Tính giá vé và áp dụng ưu đãi.
5. Xác nhận điều kiện độ tuổi và thanh toán.
6. Tạo hóa đơn và các vé tương ứng.
7. Cập nhật điểm tích lũy nếu có thành viên.

### 2.9. Quản lý vé và hóa đơn

- Tra cứu hóa đơn và các vé thuộc hóa đơn.
- Xem lịch sử giao dịch.
- Xem trạng thái vé và hóa đơn.
- Hủy vé theo điều kiện nghiệp vụ.
- Ghi nhận tiền hoàn và điều chỉnh điểm tích lũy khi hủy vé.

### 2.10. Thống kê và báo cáo

- Thống kê tổng tiền bán vé.
- Thống kê tổng tiền hoàn.
- Thống kê doanh thu thực tế.
- Thống kê số lượng vé bán và vé hủy.
- Thống kê doanh thu và số lượng vé bán theo phim.
- Xếp hạng phim theo doanh thu.

Các chức năng thống kê được thực hiện theo khoảng thời gian.

## 3. Quy tắc nghiệp vụ cơ bản

- Một hóa đơn có thể chứa nhiều vé thuộc cùng một suất chiếu.
- Mỗi vé tương ứng với một ghế trong một suất chiếu.
- Ghế đôi được quản lý như một vị trí ghế logic và bán bằng một vé dành cho hai người.
- Trạng thái ghế đã bán được xác định theo từng suất chiếu.
- Không bán trùng ghế trong cùng một suất chiếu.
- Không bán vé cho suất chiếu đã bắt đầu hoặc đã bị hủy.
- Hệ thống hỗ trợ hai loại vé: REGULAR và STUDENT.
- Các ưu đãi không cộng dồn, áp dụng mức giảm cao nhất đủ điều kiện.
- Thành viên được cộng một điểm cho mỗi 10.000 đồng thực trả, tính riêng trên từng vé và làm tròn xuống.
- Khi hủy vé, hệ thống giữ lại bản ghi vé và điều chỉnh điểm tích lũy tương ứng nếu có.
- Các thao tác thêm, sửa, xóa phải tuân thủ các ràng buộc nghiệp vụ và liên kết dữ liệu.
- Các chức năng được thực hiện theo Permission của người dùng.

Chi tiết được mô tả trong `docs/overview/business_rules.md`.

## 4. Kiến trúc hệ thống

### 4.1. Các thành phần chính

| Thành phần | Thư mục | Trách nhiệm |
|---|---|---|
| Models | `src/models/` | Biểu diễn dữ liệu và liên kết giữa các đối tượng |
| Data Structures | `src/data_structures/` | Cài đặt cấu trúc dữ liệu dùng trong dự án |
| Data Access | `src/data_access/` | Quản lý, kiểm tra, truy xuất, đọc và ghi dữ liệu |
| Business | `src/business/` | Kiểm tra quyền và xử lý nghiệp vụ |
| Utils | `src/utils/` | Kiểm tra dữ liệu, xử lý ngày giờ, sinh ID và thao tác file |
| GUI | `src/gui/` | Hiển thị giao diện và gọi các Service |
| Tests | `tests/` | Kiểm thử các thành phần của hệ thống |

### 4.2. Nguyên tắc thiết kế

**Dependency Inversion Principle (DIP)**

- Sử dụng interface chung `IRepository<T>` cho các Repository quản lý thực thể.
- Các Service tương ứng sử dụng `IRepository<T>` thay vì phụ thuộc trực tiếp vào Concrete Repository.
- Concrete Repository sử dụng `Repository<T>` để thực hiện các thao tác quản lý dữ liệu dùng chung.
- `PricingService` sử dụng trực tiếp `PricingRepository` do đặc điểm lưu trữ cấu hình giá.

**Phân quyền bằng Permission**

- Quyền của từng vai trò được cấu hình trong `role_permissions.txt`.
- Các Service sử dụng `AuthService` để kiểm tra Permission trước khi thực hiện nghiệp vụ.

**Phân chia trách nhiệm**

- Repository quản lý dữ liệu và kiểm tra tính toàn vẹn dữ liệu.
- Service xử lý nghiệp vụ và điều phối các thao tác với Repository.
- Các màn hình GUI tiếp nhận thao tác người dùng và gọi Service.
- `ApplicationContext` khởi tạo, kết nối các Repository và Service, đồng thời điều phối quá trình nạp và lưu dữ liệu.

## 5. Cấu trúc dữ liệu

| Cấu trúc dữ liệu | Nguồn | Mục đích sử dụng |
|---|---|---|
| `DoublyLinkedList<T>` | Nhóm tự cài đặt | Quản lý danh sách đối tượng và các liên kết giữa thực thể |
| `std::vector<T>` | Thư viện chuẩn C++ | Lưu trữ danh sách dữ liệu và kết quả truy xuất |
| `std::unordered_map<K, V>` | Thư viện chuẩn C++ | Quản lý và tra cứu dữ liệu theo khóa |

Trong đó, `DoublyLinkedList<T>` là cấu trúc dữ liệu do nhóm tự xây dựng, được sử dụng trong `Repository<T>` và các lớp Models có liên kết danh sách với những đối tượng khác.

## 6. Lưu trữ dữ liệu

### 6.1. Các file dữ liệu

| File | Nội dung |
|---|---|
| `users.txt` | Tài khoản |
| `role_permissions.txt` | Cấu hình phân quyền |
| `movies.txt` | Phim |
| `rooms.txt` | Phòng chiếu |
| `seats.txt` | Ghế |
| `showtimes.txt` | Suất chiếu |
| `members.txt` | Thành viên |
| `pricing.txt` | Cấu hình giá vé và ưu đãi |
| `invoices.txt` | Hóa đơn |
| `tickets.txt` | Vé |

Dữ liệu được lưu dưới dạng văn bản, các trường trong bản ghi được phân tách bằng ký tự `|`.

Chi tiết được mô tả trong `docs/overview/data_format.md`.

### 6.2. Cơ chế nạp và lưu dữ liệu

- Dữ liệu được nạp từ file TXT vào RAM khi khởi động ứng dụng.
- Các Repository kiểm tra dữ liệu và thiết lập liên kết giữa các đối tượng khi nạp.
- Các thao tác quản lý và xử lý giao dịch được thực hiện trên dữ liệu trong RAM.
- `ApplicationContext::saveAll()` điều phối việc ghi dữ liệu xuống các file TXT.
- Cấu hình giá được ghi vào `pricing.txt` ngay khi cập nhật thành công.
- `role_permissions.txt` không thuộc quá trình lưu dữ liệu của `saveAll()`.

### 6.3. Cơ chế ghi file

Hàm `FileIO::writeLines()` thực hiện ghi dữ liệu vào file tạm `.tmp`, kiểm tra kết quả ghi và thay thế file gốc nếu thành công.

Nếu xảy ra lỗi, hàm trả về `false` và thực hiện dọn file tạm nếu có thể.

### 6.4. Giới hạn lưu trữ

- Hệ thống được thiết kế cho một phiên làm việc trên một bộ dữ liệu tại một thời điểm.
- Các file TXT được lưu lần lượt. Nếu quá trình lưu thất bại giữa chừng, dữ liệu giữa các file có thể không đồng nhất.
- Chưa có cơ chế sao lưu và phục hồi đồng thời toàn bộ file dữ liệu.

## 7. Quy trình phát triển

### 7.1. Backend

- Phân tích yêu cầu và thiết kế.
- Viết và thống nhất tài liệu Markdown trước khi triển khai.
- Triển khai mã nguồn theo thiết kế.
- Biên dịch, kiểm thử và cập nhật tài liệu.

### 7.2. GUI

- Xây dựng và cải tiến giao diện bằng Qt Widgets.
- Kết nối giao diện với các Service theo Business – UI Contract.
- Kiểm thử giao diện và tích hợp với Backend.

Quy chuẩn phát triển được mô tả trong `AGENTS.md`.

## 8. Công nghệ sử dụng

- **Ngôn ngữ lập trình:** C++17.
- **Giao diện:** Qt6 Widgets.
- **Định dạng giao diện:** Qt Style Sheets (QSS).
- **Lưu trữ:** File TXT UTF-8.
- **Cấu hình và biên dịch:** CMake, MinGW.
- **Kiểm thử:** C++ Test, CTest và Qt Test.
- **Quản lý mã nguồn:** Git và GitHub.
- **Tài liệu kỹ thuật:** Markdown.

## 9. Tài liệu dự án

### Tổng quan

- [Quy tắc nghiệp vụ](docs/overview/business_rules.md)
- [Định dạng dữ liệu](docs/overview/data_format.md)

### Kiến trúc

- [Cấu trúc thư mục](docs/architecture/cauTrucThuMuc.md)
- [Dependency Inversion Principle](docs/architecture/dependency_inversion.md)
- [Thiết kế phân quyền](docs/architecture/PermissionDesign.md)
- [Quy tắc kiểm tra dữ liệu](docs/architecture/validation_rules.md)

### Tài liệu kỹ thuật

- [Data Structures](docs/src(docs)/data_structures/data_structures.md)
- [Models](docs/src(docs)/models/models.md)
- [Utils](docs/src(docs)/utils/utils.md)
- [Data Access](docs/src(docs)/data_access/data_access.md)
- [Business](docs/src(docs)/business/business.md)
- [GUI](docs/src(docs)/gui/gui.md)
- [Business – UI Contract](docs/src(docs)/gui/Business_UI_Contract.md)
- [Kế hoạch refactor GUI](docs/src(docs)/gui/KeHoachRefactorUI.md)

### Phát triển

- [Tổng quan tiến độ](docs/development/TongQuanTienDo.md)
- [Phân công công việc](docs/development/PhanCongCongViec.md)
- [Công việc của Hoàng](docs/development/task/Task_Hoang.md)
- [Công việc của Kiệt](docs/development/task/Task_Kiet.md)

### Quy chuẩn chung

- [AGENTS.md](AGENTS.md)

## 10. Thành viên thực hiện

- **Hoàng.**
- **Kiệt.**

Chi tiết công việc của từng thành viên được mô tả trong tài liệu phân công công việc.