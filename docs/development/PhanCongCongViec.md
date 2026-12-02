# Phân công công việc PBL2 – Giai đoạn refactor GUI

## 1. Tổng kết Backend

Giai đoạn Backend trước đây: Hoàng phụ trách chính Data Access, Kiệt phụ trách các Business Service; hai người phối hợp interface, Model và kiểm thử tích hợp. Backend tiếp tục áp dụng Markdown-first theo [AGENTS.md](../../AGENTS.md). Đây là kết quả trong phạm vi bài test, không phải xác nhận toàn hệ thống đã hoàn tất.

| Phạm vi | Bằng chứng và trạng thái |
|---|---|
| 11 Business Service | Movie 41, Room 43, Auth 31, Staff 32, Member 45, Pricing 67, Seat 43, Showtime 58, Invoice 34, Report 46, Booking 33: **473 PASS, 0 FAIL**, mọi exit code 0 trong đợt kiểm thử đã ghi. Hoàn thành **11/11 trong phạm vi kiểm thử**. |
| BookingService | Bản [Simple](../src(docs)/business/BookingService_Simple.md) từ commit `6bc15d2` là bản chính thức; bản [cũ](../src(docs)/business/BookingService.md) chỉ để tham chiếu. Bán/hủy và điểm đổi trong RAM, rollback khi Ticket thứ hai không thêm được, không tự ghi TXT; ApplicationContext lưu khi thoát còn chờ nối vào MainWindow và kiểm thử giao diện. |
| Data Access | `InvoiceRepository` và `TicketRepository` hiện triển khai `IRepository<T>`; `tests/test_invoice_ticket_repository.cpp` chạy ngày 01/12/2026 đạt **16 PASS, 0 FAIL, exit 0**, xác nhận một phần load, CRUD, liên kết và rollback. `InvoiceRepository.md` đã CHỐT MARKDOWN nhưng vẫn ghi chưa hoàn thành kiểm thử; `TicketRepository.md` còn ở REVIEW thiết kế. Chưa xác nhận hai tài liệu khớp code 100% hoặc mọi nhánh lỗi. |

Giới hạn còn lại: test Service riêng của Invoice/Report chủ yếu dùng fake Repository; test BookingService chưa bao phủ Repository ném exception, rollback thất bại, tràn số, ranh giới thời gian hoặc crash recovery. Ghi nhiều TXT không nguyên tử; build GUI đầy đủ hiện chưa đạt. Các giới hạn chi tiết giữ tại [Task_Kiet.md](task/Task_Kiet.md), [Task_Hoang.md](task/Task_Hoang.md) và tài liệu từng module. Không mở thêm `UserService` hay công việc Backend mới trong phân công GUI này.

## 2. Phân công GUI

GUI áp dụng Vibe Coding theo [AGENTS.md](../../AGENTS.md). Yêu cầu kỹ thuật, checklist và tiêu chí nghiệm thu nằm tại [KeHoachRefactorUI.md](../src(docs)/gui/KeHoachRefactorUI.md); không chép lại vào đây.

| Người phụ trách | Bước | Phạm vi chính |
|---|---|---|
| Kiệt | 01–05, 12–15 | Nền GUI, `ApplicationContext`, `MainWindow`, CMake, `main.cpp`, script chạy, thành phần dùng chung; Pricing, lịch sử hóa đơn/báo cáo (13A/13B), Booking và hủy vé. |
| Hoàng | 06–11 | Các View quản lý Movie, Room, Seat, Showtime, Staff, Member cùng test GUI thuộc View được giao. Không tự sửa `ApplicationContext`, `MainWindow`, CMake, `main.cpp`, script hoặc thành phần dùng chung. |
| Cả hai | 16 | Kiểm thử tích hợp, đối chiếu Contract/wireframe, xử lý xung đột và review chéo. |

Bước 13 gồm 13A và 13B nhưng vẫn là **một bước**; kế hoạch có tổng cộng **16 bước**. Kiệt và Hoàng được triển khai song song các View độc lập. Thống nhất trước khi đổi public API, Permission, định dạng TXT hoặc thành phần GUI dùng chung; vấn đề Backend được báo cáo, không tự sửa hoặc bypass. Không sửa chồng chéo module.

**Phối hợp Bước 06 (REVIEW, 02/12/2026):** Hoàng đã refactor `MovieManagementView.h/.cpp` và cập nhật `tests/GUI/test_catalog.cpp`. Hai file `.cpp` biên dịch thành công; MovieService test đạt **41 PASS, 0 FAIL**. Kiệt tiếp tục phụ trách các thành phần GUI dùng chung và lỗi build ngoài phạm vi Bước 06; sau khi tích hợp cần chạy test GUI và kiểm tra trực quan trước khi nghiệm thu. Chưa đánh dấu DONE.

**Phối hợp Bước 07 (REVIEW, 02/12/2026):** Hoàng đã refactor `RoomManagementView.h/.cpp` và cập nhật phần Room trong `tests/GUI/test_catalog.cpp`. Hai file `.cpp` biên dịch thành công; RoomService đạt **43 PASS, 0 FAIL**, hồi quy MovieService đạt **41 PASS, 0 FAIL**. Các lỗi build GUI ngoài phạm vi Bước 07 cần được xử lý khi tích hợp với phần Kiệt phụ trách; sau đó chạy test GUI và kiểm tra trực quan trước khi nghiệm thu. Chưa đánh dấu DONE.

**Phối hợp Bước 08 (REVIEW, 02/12/2026):** Hoàng đã refactor `SeatMapView.h/.cpp`, giữ `SeatGrid`/`QTableView`/delegate và cập nhật phần Seat trong `tests/GUI/test_catalog.cpp`. Bỏ chặn theo số suất chiếu, để SeatService kiểm tra khóa sơ đồ và lịch sử vé. `SeatMapView.cpp` và `test_catalog.cpp` biên dịch thành công; `git diff --check` sạch. SeatService đạt **43 PASS, 0 FAIL**; hồi quy MovieService **41 PASS, 0 FAIL**, RoomService **43 PASS, 0 FAIL**. Kiệt phối hợp xử lý lỗi API cũ tại `test_navigation.cpp` và `SalesHistoryAdapter.cpp` trong phạm vi tích hợp GUI; sau đó chạy test GUI và kiểm tra trực quan. Chưa đánh dấu DONE. Nội dung lỗi thời tại `SeatRepository.md` được ghi nhận cho đợt rà soát Backend riêng.

**Phối hợp Bước 09 (REVIEW, 02/12/2026):** Hoàng đã refactor `ShowtimeManagementView.h/.cpp` và cập nhật phần Showtime trong `tests/GUI/test_catalog.cpp`; bảng, lọc, thêm/sửa/hủy/xóa, `endAt`, quyền và xử lý lỗi đã nối ShowtimeService. Hai file `.cpp` biên dịch thành công, `git diff --check` sạch. ShowtimeService **58 PASS**, ShowtimeRepository **85 PASS**; hồi quy MovieService **41 PASS**, RoomService **43 PASS**, SeatService **43 PASS**; tổng **270 PASS, 0 FAIL**. Kiệt phối hợp xử lý lỗi build tại `test_navigation.cpp`, `SalesHistoryAdapter.cpp`, `InvoiceHistoryView.cpp`, `TicketCancellationView.cpp` và kiểm tra refresh BookingView khi tích hợp. Chưa chạy GUI test hay kiểm tra trực quan, chưa đánh dấu DONE. Nội dung lỗi thời trong `ShowtimeRepository.md` và wireframe v8 sẽ được cập nhật riêng sau.

**Phối hợp Bước 10 (REVIEW, 02/12/2026):** Hoàng đã refactor `StaffManagementView.h/.cpp` và phần Staff trong `tests/GUI/test_catalog.cpp`: danh sách, tìm kiếm, xem chi tiết, thêm/sửa, khóa/mở khóa qua `setStaffActive()`; Permission-only, không hiển thị credential, giữ mật khẩu cũ khi không đổi và giữ form khi thất bại. Hai file `.cpp` biên dịch thành công; `git diff --check` sạch. StaffService **32 PASS**, AuthService **31 PASS**, UserRepository **69 PASS**; hồi quy MovieService **41 PASS**, RoomService **43 PASS**, SeatService **43 PASS**, ShowtimeService **58 PASS**; tổng **317 PASS, 0 FAIL**. Kiệt phối hợp xử lý lỗi `isAdmin()`/`isStaff()` cũ và kiểu `Invoice*` trong các thành phần GUI ngoài phạm vi, sau đó chạy test tích hợp, kiểm tra trực quan và xác nhận hành vi phiên đăng nhập khi tài khoản đang dùng bị khóa. Chưa đánh dấu DONE.

**Phối hợp Bước 11 (REVIEW, 02/12/2026):** Hoàng đã refactor `MemberManagementView.h/.cpp` và phần Member trong `tests/GUI/test_catalog.cpp`: giữ CatalogView, bổ sung danh sách/tìm kiếm, số kết quả, trạng thái rỗng, chi tiết chỉ đọc và form giữ dữ liệu khi thất bại; sửa hồ sơ lấy điểm mới nhất theo `memberId`, test bỏ `const_cast`. Hai file `.cpp` biên dịch thành công; `git diff --check` sạch. MemberRepository **204 PASS, 0 FAIL**; 11 Service Backend: Movie **41**, Room **43**, Auth **31**, Staff **32**, Member **45**, Pricing **67**, Seat **43**, Showtime **58**, Invoice **34**, Report **46**, Booking **33** PASS; tổng **473 PASS, 0 FAIL**. Build `pbl2_gui` và `test_gui_navigation` còn lỗi API quyền cũ và kiểu `Invoice*` ngoài phạm vi; chưa chạy GUI test tích hợp hoặc kiểm tra trực quan. Kiệt phối hợp xác nhận refresh dữ liệu thành viên và điểm giữa MemberManagementView với BookingView sau bán/hủy vé. Chưa đánh dấu DONE.

**Tổng kết phần Hoàng:** Đã triển khai code **6/6 View** ở Bước 06–11; tất cả đang **REVIEW**, chờ nghiệm thu tích hợp và kiểm tra trực quan.

## 3. Git và phối hợp

Nhánh tích hợp chung: `refactor/ui`. Checkout Bước 06 đã xác nhận Hoàng đang làm việc trên `refactor/hoang-ui`; nhánh `refactor/kiet-ui` và commit nền chung cần đối chiếu khi tích hợp. Mỗi người chỉ sửa phạm vi được giao, đồng bộ nhánh có kiểm tra xung đột, review code/test/tài liệu trước khi merge vào nhánh tích hợp; không làm việc trực tiếp trên `main`. Trạng thái bước và kết quả test thực tế được cập nhật trong [KeHoachRefactorUI.md](../src(docs)/gui/KeHoachRefactorUI.md).
