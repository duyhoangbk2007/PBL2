# Công việc của Kiệt – Refactor GUI

## 1. Kết quả Backend đã ghi nhận

Kiệt phụ trách chính 11 Business Service đã refactor theo DIP/DI và Permission-only; Backend áp dụng Markdown-first. Kết quả kiểm thử riêng: Movie **41**, Room **43**, Auth **31**, Staff **32**, Member **45**, Pricing **67**, Seat **43**, Showtime **58**, Invoice **34**, Report **46**, Booking **33**. Tổng **473 PASS, 0 FAIL, mọi exit code 0**; hoàn thành **11/11 Service trong phạm vi kiểm thử**. `BookingService` dùng bản [Simple](../../src(docs)/business/BookingService_Simple.md), không tự ghi TXT; tài liệu BookingService cũ giữ để tham chiếu.

Data Access đã có bằng chứng test riêng: `IRepository`/Movie 81, Room 72, User 69, Member 204, Seat 81, Showtime 85 PASS. `InvoiceRepository` và `TicketRepository` hiện triển khai interface; bài `test_invoice_ticket_repository.cpp` ngày 01/12/2026 đạt 16/16 PASS, exit 0, nhưng chưa chứng minh toàn bộ nhánh lỗi hoặc tài liệu hai Repository khớp code. Không mở thêm `UserService`.

Giới hạn chưa kiểm chứng: hồi quy GUI/caller của các Service; một số ranh giới thời gian, lỗi ghi TXT và nhánh exception/rollback; tích hợp Repository thật của Invoice/Report trong test Service riêng; tràn số/ngưỡng sai số; phục hồi sau đóng bất thường và ghi đa file nguyên tử. BookingService đã kiểm tra bán/hủy với Repository thật, quyền, giá/điểm, rollback khi Ticket thứ hai trả `false` và không tự ghi TXT, nhưng chưa kiểm tra exception/rollback thất bại. Kết quả chi tiết giữ tại tài liệu từng Service và [TongQuanTienDo.md](../TongQuanTienDo.md).

## 2. Tiến độ GUI

Yêu cầu kỹ thuật và nghiệm thu theo [KeHoachRefactorUI.md](../../src(docs)/gui/KeHoachRefactorUI.md); GUI áp dụng Vibe Coding theo [AGENTS.md](../../../AGENTS.md). Kiệt chịu trách nhiệm chính `ApplicationContext`, `MainWindow`, CMake, `main.cpp`, script chạy và thành phần GUI dùng chung.

| Bước | Công việc | Trạng thái |
|---|---|---|
| 01 | Khôi phục GUI B13 | DONE theo báo cáo khôi phục |
| 02 | Chốt tài liệu và Contract | DONE |
| 03 | ApplicationContext, CMake, main | REVIEW: Context 17/17 PASS, BookingService 33/33 PASS, CTest 2/2; `pbl2_gui` chưa build thành công |
| 04–05 | Auth/Login/MainWindow; Catalog và thành phần chung | Chưa hoàn thành |
| 12 | PricingManagementView | Chưa hoàn thành |
| 13A/13B | Lịch sử hóa đơn và báo cáo; cùng thuộc Bước 13 | Chưa hoàn thành |
| 14–15 | Booking và hủy vé | Chưa hoàn thành |
| 16 | Kiểm thử tích hợp cùng Hoàng | Chưa hoàn thành |

Kiệt và Hoàng triển khai song song các View độc lập trên nhánh riêng từ cùng commit nền của `refactor/ui`. Kiệt phối hợp Contract, review và tích hợp; thống nhất trước khi thay đổi API hoặc thành phần dùng chung. Không tự sửa Backend để làm GUI biên dịch.

**Phối hợp Bước 08 (REVIEW, 02/12/2026):** Phần SeatMapView và test Seat của Hoàng đã biên dịch thành công; SeatService **43 PASS, 0 FAIL**, hồi quy MovieService **41 PASS, 0 FAIL**, RoomService **43 PASS, 0 FAIL**. Khi tích hợp GUI, cần xử lý lời gọi `isAdmin()`/`isStaff()` cũ trong `tests/GUI/test_navigation.cpp` và API quyền/kiểu `Invoice*` cũ trong `src/gui/SalesHistoryAdapter.cpp`, rồi chạy test GUI tích hợp và kiểm tra trực quan. Bước 08 vẫn REVIEW, chưa nghiệm thu DONE. Vấn đề nội dung lỗi thời trong `SeatRepository.md` thuộc rà soát tài liệu Backend riêng.

**Phối hợp Bước 09 (REVIEW, 02/12/2026):** ShowtimeManagementView và phần test Showtime của Hoàng đã biên dịch thành công; ShowtimeService **58 PASS**, ShowtimeRepository **85 PASS**, hồi quy MovieService **41 PASS**, RoomService **43 PASS**, SeatService **43 PASS**; tổng **270 PASS, 0 FAIL**. Khi tích hợp, xử lý lỗi API cũ tại `tests/GUI/test_navigation.cpp`, `src/gui/SalesHistoryAdapter.cpp`, `src/gui/InvoiceHistoryView.cpp` và `src/gui/TicketCancellationView.cpp`, rồi chạy GUI test, kiểm tra trực quan và xác nhận BookingView nạp lại danh sách suất sau thêm/sửa/hủy/xóa. Bước 09 vẫn REVIEW, chưa DONE. Nội dung lỗi thời trong `ShowtimeRepository.md` và wireframe v8 được ghi nhận để cập nhật riêng.

**Phối hợp Bước 10 (REVIEW, 02/12/2026):** StaffManagementView và phần Staff trong `test_catalog.cpp` của Hoàng đã biên dịch thành công; `git diff --check` sạch. View đã có danh sách, tìm kiếm, xem chi tiết, thêm/sửa, khóa/mở khóa qua `setStaffActive()` thay `deactivateStaff()`; Permission-only, không hiển thị credential, giữ mật khẩu cũ và giữ form khi thất bại. StaffService **32 PASS**, AuthService **31 PASS**, UserRepository **69 PASS**, hồi quy MovieService **41 PASS**, RoomService **43 PASS**, SeatService **43 PASS**, ShowtimeService **58 PASS**; tổng **317 PASS, 0 FAIL**. Khi tích hợp, xử lý lỗi API quyền `isAdmin()`/`isStaff()` cũ và kiểu `Invoice*` tại các thành phần ngoài phạm vi Bước 10, chạy GUI test, kiểm tra trực quan và xác nhận hành vi phiên đăng nhập khi tài khoản đang dùng bị khóa. Bước 10 vẫn REVIEW, chưa DONE.

**Phối hợp Bước 11 (REVIEW, 02/12/2026):** MemberManagementView và phần Member trong `test_catalog.cpp` của Hoàng đã biên dịch thành công; `git diff --check` sạch. View giữ CatalogView, có danh sách, tìm kiếm, số kết quả, trạng thái rỗng, chi tiết chỉ đọc và form giữ dữ liệu khi thất bại; khi sửa lấy điểm mới nhất theo `memberId`, test đã bỏ `const_cast`. MemberRepository **204 PASS, 0 FAIL**; 11 Service Backend: Movie **41**, Room **43**, Auth **31**, Staff **32**, Member **45**, Pricing **67**, Seat **43**, Showtime **58**, Invoice **34**, Report **46**, Booking **33** PASS; tổng **473 PASS, 0 FAIL**. Khi tích hợp cần xử lý lỗi API quyền cũ và kiểu `Invoice*` ngoài phạm vi Bước 11, chạy GUI test, kiểm tra trực quan và xác nhận refresh dữ liệu thành viên/điểm giữa MemberManagementView với BookingView sau bán/hủy vé. Bước 11 vẫn REVIEW, chưa DONE.

Hoàng đã triển khai code **6/6 View** thuộc Bước 06–11; cả sáu đang **REVIEW**, chờ nghiệm thu GUI tích hợp và các kiểm tra liên màn hình.
