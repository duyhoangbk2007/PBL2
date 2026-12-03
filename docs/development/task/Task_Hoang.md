# Công việc của Hoàng – Refactor GUI

## 1. Kết quả Backend đã ghi nhận

Hoàng phụ trách chính Data Access và phối hợp interface/kiểm thử; Backend áp dụng Markdown-first. Bằng chứng test đã ghi: `IRepository`/MovieRepository **81**, RoomRepository **72** (Kiệt triển khai DIP, Hoàng rà soát/test), UserRepository **69**, MemberRepository **204**, SeatRepository **81** (Kiệt phụ trách), ShowtimeRepository **85** PASS. Các số này là kết quả từng bài test, không cộng vào tổng 473 test Service.

`InvoiceRepository` và `TicketRepository` hiện có mã triển khai `IRepository<T>` và được dùng trong BookingService Simple. Ngày 01/12/2026, `tests/test_invoice_ticket_repository.cpp` đạt **16 PASS, 0 FAIL, exit code 0**, kiểm tra một phần load, CRUD, liên kết và rollback. `InvoiceRepository.md` ghi **CHỐT MARKDOWN** nhưng chưa cập nhật kết quả kiểm thử; `TicketRepository.md` còn ghi **REVIEW THIẾT KẾ** dù code đã tồn tại. Chưa xác nhận hai khối code tài liệu khớp source hoặc mọi nhánh ngoại lệ/rollback đã kiểm thử; không đánh dấu hoàn thành toàn bộ Repository chỉ từ 16 ca này.

11 Business Service đã hoàn thành trong phạm vi test riêng: **473 PASS, 0 FAIL**; BookingService Simple là bản chính thức, giữ bản cũ để tham chiếu. Giới hạn Data Access còn lại gồm nhánh lỗi nội bộ và rollback của Seat/Showtime/Invoice/Ticket, tích hợp lịch sử giao dịch, lỗi ghi file và tính nguyên tử khi lưu nhiều TXT. Kết quả chi tiết nằm tại [TongQuanTienDo.md](../TongQuanTienDo.md) và tài liệu từng Repository; không mở thêm công việc Backend ngoài phạm vi đã thống nhất.

## 2. Tiến độ GUI

Hoàng phụ trách các View độc lập ở Bước 06–11 theo [KeHoachRefactorUI.md](../../src(docs)/gui/KeHoachRefactorUI.md); GUI áp dụng Vibe Coding theo [AGENTS.md](../../../AGENTS.md). Tiêu chí kỹ thuật/test nằm trong kế hoạch, không lặp lại ở đây.

| Bước | View | Trạng thái |
|---|---|---|
| 06 | MovieManagementView | REVIEW: View và `test_catalog.cpp` đã cập nhật; chờ kiểm thử GUI tích hợp và kiểm tra trực quan |
| 07 | RoomManagementView | REVIEW: View và phần Room trong `test_catalog.cpp` đã cập nhật; chờ test GUI tích hợp và kiểm tra trực quan |
| 08 | SeatMapView | REVIEW: View và phần Seat trong `test_catalog.cpp` đã cập nhật; chờ test GUI tích hợp và kiểm tra trực quan |
| 09 | ShowtimeManagementView | REVIEW: View và phần Showtime trong `test_catalog.cpp` đã cập nhật; chờ GUI tích hợp, kiểm tra trực quan và refresh Booking |
| 10 | StaffManagementView | REVIEW: View và phần Staff trong `test_catalog.cpp` đã cập nhật; chờ GUI tích hợp, kiểm tra trực quan và kiểm tra phiên đăng nhập khi khóa tài khoản |
| 11 | MemberManagementView | REVIEW: View và phần Member trong `test_catalog.cpp` đã cập nhật; chờ GUI tích hợp, kiểm tra trực quan và refresh điểm với Booking |
| 16 | Kiểm thử tích hợp cùng Kiệt | Chưa hoàn thành |

Hoàng viết test GUI cho các View được giao và có thể làm song song với Kiệt từ cùng commit nền của `refactor/ui`. Không tự sửa `ApplicationContext`, `MainWindow`, CMake, `main.cpp`, script chạy hoặc helper dùng chung; thống nhất với Kiệt trước khi thay đổi chúng hay public API. Vấn đề Backend được báo cáo thay vì tự sửa hoặc bypass.

**Bước 06 (02/12/2026):** Hai file `.cpp` liên quan (`MovieManagementView.cpp`, `test_catalog.cpp`) đã biên dịch thành công; bài `tests/test_movie_service.cpp` đạt **41 PASS, 0 FAIL**. Chưa chạy được test GUI tích hợp và chưa kiểm tra trực quan vì target GUI còn lỗi build ở các thành phần ngoài phạm vi Hoàng. Nghiệm thu sau khi Kiệt tích hợp các thành phần GUI liên quan; hiện giữ REVIEW.

**Bước 07 (02/12/2026):** `RoomManagementView.h/.cpp` đã refactor và phần Room trong `tests/GUI/test_catalog.cpp` đã cập nhật. `RoomManagementView.cpp` và `test_catalog.cpp` biên dịch thành công; `tests/test_room_service.cpp` đạt **43 PASS, 0 FAIL**, hồi quy `tests/test_movie_service.cpp` đạt **41 PASS, 0 FAIL**. Target GUI tích hợp còn lỗi build ngoài phạm vi Bước 07, nên chưa chạy test GUI hoặc kiểm tra trực quan. Nghiệm thu sau khi tích hợp các thành phần liên quan; hiện giữ REVIEW.

**Bước 08 (02/12/2026):** `SeatMapView.h/.cpp` đã refactor, giữ `SeatGrid`, `QTableView` và delegate; phần Seat trong `tests/GUI/test_catalog.cpp` đã cập nhật. Bỏ điều kiện chặn theo số suất chiếu, giao ràng buộc khóa sơ đồ/lịch sử vé cho SeatService. `SeatMapView.cpp` và `test_catalog.cpp` biên dịch thành công, `git diff --check` sạch. SeatService đạt **43 PASS, 0 FAIL**; hồi quy MovieService **41 PASS, 0 FAIL**, RoomService **43 PASS, 0 FAIL**. Chưa chạy test GUI tích hợp hay kiểm tra trực quan do lỗi API cũ tại `test_navigation.cpp` và `SalesHistoryAdapter.cpp`; chờ phối hợp với Kiệt, giữ REVIEW. `SeatRepository.md` còn nội dung lỗi thời về kiểm tra lịch sử Ticket tại SeatService, xử lý riêng trong phạm vi tài liệu Backend sau.

**Bước 09 (02/12/2026):** Đã refactor `ShowtimeManagementView.h/.cpp` và cập nhật phần Showtime trong `tests/GUI/test_catalog.cpp`: bảng/lọc, thêm/xem/sửa/hủy/xóa, tính `endAt`, phân quyền, xử lý `false`/exception và refresh. `ShowtimeManagementView.cpp` và `test_catalog.cpp` biên dịch thành công, `git diff --check` sạch. ShowtimeService **58 PASS**, ShowtimeRepository **85 PASS**; hồi quy MovieService **41 PASS**, RoomService **43 PASS**, SeatService **43 PASS**; tổng **270 PASS, 0 FAIL**. Chưa chạy GUI tích hợp, kiểm tra trực quan hoặc xác nhận refresh BookingView do lỗi build ngoài phạm vi Bước 09; phối hợp Kiệt trước khi nghiệm thu, giữ REVIEW. Nội dung lỗi thời trong `ShowtimeRepository.md` và wireframe v8 cần cập nhật riêng sau.

**Bước 10 (02/12/2026):** Đã refactor `StaffManagementView.h/.cpp` và cập nhật phần Staff trong `tests/GUI/test_catalog.cpp`: danh sách, tìm kiếm, xem chi tiết, thêm/sửa, khóa/mở khóa bằng `setStaffActive()` thay `deactivateStaff()`. Permission-only; không hiển thị credential, giữ mật khẩu cũ khi không đổi và giữ dữ liệu form khi thất bại. `StaffManagementView.cpp` và `test_catalog.cpp` biên dịch thành công; `git diff --check` sạch. StaffService **32 PASS**, AuthService **31 PASS**, UserRepository **69 PASS**; hồi quy MovieService **41 PASS**, RoomService **43 PASS**, SeatService **43 PASS**, ShowtimeService **58 PASS**; tổng **317 PASS, 0 FAIL**. Chưa chạy GUI tích hợp hoặc kiểm tra trực quan do lỗi API quyền cũ và kiểu `Invoice*` ngoài phạm vi; phối hợp Kiệt kiểm tra phiên đăng nhập khi tài khoản đang dùng bị khóa. Giữ REVIEW, chưa DONE.

**Bước 11 (02/12/2026):** Đã refactor `MemberManagementView.h/.cpp` và phần Member trong `tests/GUI/test_catalog.cpp`; giữ CatalogView, hoàn thiện danh sách, tìm kiếm, số kết quả, trạng thái rỗng, xem chi tiết chỉ đọc và form giữ dữ liệu khi thất bại. Khi sửa lấy điểm mới nhất theo `memberId`; test Member bỏ `const_cast`. `MemberManagementView.cpp` và `test_catalog.cpp` biên dịch thành công, `git diff --check` sạch. MemberRepository **204 PASS, 0 FAIL**; 11 Service Backend: Movie **41**, Room **43**, Auth **31**, Staff **32**, Member **45**, Pricing **67**, Seat **43**, Showtime **58**, Invoice **34**, Report **46**, Booking **33** PASS; tổng **473 PASS, 0 FAIL**. Build `pbl2_gui` và `test_gui_navigation` còn lỗi quyền cũ/kiểu `Invoice*` ngoài phạm vi; chưa chạy test GUI tích hợp hoặc kiểm tra trực quan. Cần phối hợp Kiệt kiểm tra refresh thành viên và điểm giữa MemberManagementView/BookingView sau bán/hủy vé. Giữ REVIEW, chưa DONE.

**Tổng kết phần Hoàng:** Code của **6/6 View** Bước 06–11 đã triển khai; cả sáu ở trạng thái **REVIEW**, chưa nghiệm thu hoàn toàn.

**Phối hợp Bước 16 trên `refactor/ui` (02/12/2026, REVIEW):** Sáu View đã biên dịch trong build GUI sạch; test danh mục B13 chạy qua điều hướng với fixture Service thật. CTest toàn bộ **13/13 PASS, exit 0**; 11 Service **528/528 PASS**, tám bộ Repository/interface riêng **676/676 PASS**. Mốc 473 PASS ở các ghi chú Bước 06–11 là lịch sử trước Backend G01–G03. Còn kiểm tra desktop, script, khóa tài khoản đang đăng nhập, refresh liên màn hình và rollback lỗi trước nghiệm thu; không đánh dấu sáu View hoặc Bước 16 DONE.
