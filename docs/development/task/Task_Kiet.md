# Công việc của Kiệt – Refactor GUI

## 1. Kết quả Backend đã ghi nhận

Kiệt phụ trách chính 11 Business Service đã refactor theo DIP/DI và Permission-only; Backend áp dụng Markdown-first. Kết quả kiểm thử riêng hiện tại: Movie **41**, Room **43**, Auth **31**, Staff **32**, Member **45**, Pricing **67**, Seat **43**, Showtime **58**, Invoice **50** (34 cũ + 16 G01), Report **62** (46 cũ + 16 G03), Booking **56** (33 cũ + 23 G02). Tổng **528 PASS, 0 FAIL, mọi exit code 0**; hoàn thành **11/11 Service trong phạm vi kiểm thử**. `BookingService` dùng bản [Simple](../../src(docs)/business/BookingService_Simple.md), không tự ghi TXT; tài liệu BookingService cũ giữ để tham chiếu.

Data Access đã có bằng chứng test riêng: `IRepository`/Movie 81, Room 72, User 69, Member 204, Seat 81, Showtime 85 PASS. `InvoiceRepository` và `TicketRepository` hiện triển khai interface; bài `test_invoice_ticket_repository.cpp` ngày 01/12/2026 đạt 16/16 PASS, exit 0, nhưng chưa chứng minh toàn bộ nhánh lỗi hoặc tài liệu hai Repository khớp code. Không mở thêm `UserService`.

Giới hạn chưa kiểm chứng: hồi quy GUI/caller của các Service; một số ranh giới thời gian, lỗi ghi TXT và nhánh exception/rollback; G01 dùng fake Invoice/Ticket Repository, chưa kiểm thử tích hợp Repository thực hoặc lưu nạp TXT; tích hợp Repository thật của Report trong test Service riêng; tràn số/ngưỡng sai số; phục hồi sau đóng bất thường và ghi đa file nguyên tử. BookingService G02 đã kiểm tra với Repository thật trong fixture tạm và proxy, nhưng chưa mô phỏng mọi dạng liên kết sai hoặc xử lý rollback lỗi G05; luồng hủy qua GUI chưa kiểm thử. Kết quả chi tiết giữ tại tài liệu từng Service và [TongQuanTienDo.md](../TongQuanTienDo.md).

## 2. Tiến độ GUI

Yêu cầu kỹ thuật và nghiệm thu theo [KeHoachRefactorUI.md](../../src(docs)/gui/KeHoachRefactorUI.md); GUI áp dụng Vibe Coding theo [AGENTS.md](../../../AGENTS.md). Kiệt chịu trách nhiệm chính `ApplicationContext`, `MainWindow`, CMake, `main.cpp`, script chạy và thành phần GUI dùng chung.

| Bước | Công việc | Trạng thái |
|---|---|---|
| 01 | Khôi phục GUI B13 | DONE theo báo cáo khôi phục |
| 02 | Chốt tài liệu và Contract | DONE |
| 03 | ApplicationContext, CMake, main | REVIEW: Context 17/17 PASS, BookingService 33/33 PASS, CTest 2/2; `pbl2_gui` chưa build thành công |
| 04 | Auth, LoginView, MainWindow | REVIEW: LoginView 7/7 PASS; MainWindow biên dịch, chưa kiểm thử tương tác vì `pbl2_gui` còn lỗi View khác |
| 05 | Catalog và thành phần chung | REVIEW: Catalog 13/13 PASS, CTest 4/4; chưa nghiệm thu GUI đầy đủ |
| 12 | PricingManagementView | REVIEW: 16/16 PASS; GUI đầy đủ còn lỗi View khác |
| 13A/13B | Lịch sử hóa đơn và báo cáo; cùng thuộc Bước 13 | 13A REVIEW: 15/15 PASS, Backend G01 đã có nhưng GUI chưa tích hợp chi tiết vé; 13B REVIEW: 15/15 PASS, Backend G03 đã có nhưng GUI chưa tích hợp số vé theo phim |
| 14–15 | Booking và hủy vé | 14 REVIEW: 21/21 PASS; 15 BLOCKED ở GUI: Backend G02 đã có, View chưa tích hợp, test GUI cũ 18/18 PASS |
| 16 | Kiểm thử tích hợp cùng Hoàng | Chưa hoàn thành |

Kiệt và Hoàng triển khai song song các View độc lập trên nhánh riêng từ cùng commit nền của `refactor/ui`. Kiệt phối hợp Contract, review và tích hợp; thống nhất trước khi thay đổi API hoặc thành phần dùng chung. Không tự sửa Backend để làm GUI biên dịch.

Ngày 01/12/2026 trên `refactor/kiet-ui`: Bước 04 đã bỏ role gate trong MainWindow, điều hướng theo Permission, dọn phiên khi logout/hết hiệu lực và gọi `saveAll()` khi đóng; lỗi lưu giữ cửa sổ mở. `test_login_view` 7/7 PASS, hồi quy Context 17/17 và BookingService 33/33 PASS, CTest 3/3 exit 0. MainWindow biên dịch nhưng chưa chạy do target `pbl2_gui` vẫn FAIL ở các View của Bước 10, 13–15; chưa kiểm chứng đóng/mở ứng dụng hoặc giao diện trực quan. Bước 03 vẫn REVIEW theo kế hoạch.

Ngày 01/12/2026: Bước 05 đã refactor CatalogView và theme dùng chung, giữ API GUI công khai, lọc theo dữ liệu bảng và hiển thị ID; thông báo thành công nêu rõ RAM chờ lưu khi thoát, lỗi không lộ exception kỹ thuật. `test_catalog_view` **13/13 PASS**, hồi quy Context **17/17**, BookingService **33/33**, LoginView **7/7**; CTest **4/4 PASS, exit 0**. Build `pbl2_gui` **FAIL, exit 1** tại các View Bước 10, 13–15 do API cũ; CatalogView biên dịch. Chưa kiểm tra resize/điều hướng trên ứng dụng đầy đủ, format ngày/tiền các View và giao diện desktop; Bước 05 giữ REVIEW.

Ngày 01/12/2026: Bước 12 đã đồng bộ PricingManagementView với PricingService: năm trường, quyền PRICING_VIEW/PRICING_UPDATE, ghi từng trường ngay qua Service, dừng khi lỗi và đọc lại giá thực; không tự tính giá/điểm. `test_pricing_management_view` **16 PASS / 0 FAIL / TOTAL 16, exit 0**; CTest liên quan **5/5 PASS, exit 0**. Build `pbl2_gui` **FAIL, exit 1** tại các View Bước 10, 13–15; PricingManagementView biên dịch. Đã kiểm thử quyền, giá 0, ghi thành công, lỗi ghi và nạp lại bằng fixture tạm. Chưa mô phỏng lỗi ở lần ghi thứ hai trong cùng lượt, TXT bị cắt giữa ghi, lịch sử vé hoặc chạy GUI đầy đủ; Bước 12 giữ REVIEW.

Ngày 01/12/2026: Bước 13A đã chuyển lịch sử hóa đơn sang InvoiceService trả `const Invoice*`, dùng Permission OWN/ALL, lọc ngày `[from,to)`, mã hóa đơn, mã nhân viên, phim/suất; trạng thái và tiền hoàn/còn lại lấy từ Service. Hộp thoại chi tiết chỉ hiển thị tóm tắt và ghi rõ thiếu API đọc vé const. Test riêng **15 PASS / 0 FAIL / TOTAL 15, exit 0**, CTest liên quan **6/6 PASS, exit 0**. `SalesHistoryAdapter.cpp` và `InvoiceHistoryView.cpp` biên dịch; `pbl2_gui` **FAIL, exit 1** tại `TicketCancellationView`, `BookingView`, `StaffManagementView`. Đã kiểm thử lỗi nạp Ticket không hiện lịch sử số 0; chưa kiểm thử dữ liệu vé hỏng sau khi nạp, chi tiết từng vé và GUI đầy đủ; 13A REVIEW, 13B chưa làm.

Ngày 02/12/2026: Backend G01 đã thêm `InvoiceService::getInvoiceTickets()` khớp Markdown; 16 test mới cùng 34 test cũ đạt **50/50 PASS**, hồi quy 11 Service **489/489 PASS**, mọi exit code 0. Test G01 dùng fake Repository; chưa kiểm thử tích hợp Invoice/Ticket Repository thực, lưu nạp TXT hoặc hiển thị chi tiết vé trên InvoiceHistoryView. Bước 13A tiếp tục REVIEW, không đánh dấu hoàn thành toàn bộ G01.

Ngày 01/12/2026: Bước 13B đã nối ReportView với 7 API ReportService, quyền REPORT_VIEW, kỳ `[from,to)`, biểu đồ ngày/tháng và xếp hạng phim. Bỏ dữ liệu DEMO khỏi ReportView; cột số vé theo phim để `—` vì Service chưa có API. Test riêng **15 PASS / 0 FAIL / TOTAL 15, exit 0**; hồi quy InvoiceHistoryView **15/15 PASS**; CTest liên quan **7/7 PASS, exit 0**. `ReportView.cpp` và `SalesHistoryAdapter.cpp` biên dịch; `pbl2_gui` **FAIL, exit 1** tại View Bước 10, 14, 15. Đã kiểm thử kỳ rỗng, kỳ sai, doanh thu âm, xếp hạng hòa và lỗi nạp Ticket; chưa chạy GUI đầy đủ hoặc kiểm thử dữ liệu hỏng sau khi nạp. 13B REVIEW, Bước 13 chưa DONE.

Ngày 01/12/2026: Bước 14 đã đồng bộ BookingAdapter với `vector<const Seat*>`; BookingView dùng `getAvailableSeats()`, `calculateBooking()`, `createBooking()`, chặn gửi lặp, hiển thị hóa đơn thành công trong RAM và làm mới ghế sau bán. Lỗi hoặc trạng thái rollback không rõ khóa bán tiếp; exception lúc tạo giao dịch còn gọi `ApplicationContext::blockSaving()`. Lịch sử và báo cáo được làm mới khi chuyển màn hình. Test riêng **21 PASS / 0 FAIL / TOTAL 21, exit 0**; CTest liên quan **8/8 PASS, exit 0**. Đã kiểm tra bán vé, ưu đãi/thành viên, xác nhận, TXT chưa đổi trước `saveAll()`, nạp lại, ghế đã bán và refresh sau bán ngoài. `BookingView.cpp` và `MainWindow.cpp` biên dịch; `pbl2_gui` **FAIL, exit 1** tại View Bước 10 và 15. Chưa kiểm thử exception/rollback lỗi hoặc điều hướng ứng dụng đầy đủ; 14 REVIEW, 15 chưa làm.

Ngày 01/12/2026: Bước 15 đã bỏ DEMO và đường hủy dựa trên dữ liệu vé không được cấp phép. GUI cho tra tóm tắt hóa đơn qua InvoiceService khi có quyền đọc, nhưng khóa ô lý do, xác nhận hoàn và nút hủy vì thiếu API tra mã vé, trạng thái/điều kiện hủy và số tiền hoàn an toàn. Không gọi `cancelTicket()` mù khi nhân viên chưa thể xác minh khoản hoàn. Test riêng **18 PASS / 0 FAIL / TOTAL 18, exit 0**: GUI BLOCKED/Permission, hóa đơn không tồn tại, không ghi TXT; gọi BookingService trực tiếp trong fixture để kiểm tra hủy hợp lệ, hủy trùng, vé không tồn tại, suất đã bắt đầu, lý do sai, chưa xác nhận và thiếu quyền. CTest liên quan **9/9 PASS, exit 0**. TicketCancellationView và MainWindow biên dịch; `pbl2_gui` **FAIL, exit 1** tại StaffManagementView của Hoàng. Bước 15 **BLOCKED**, chưa có luồng hủy thành công từ GUI; cần API Backend như G02 trước khi nghiệm thu. Không tự sửa Backend.

Ngày 02/12/2026: Backend G02 đã triển khai `previewCancellation()`/`CancellationSummary` khớp Markdown; BookingService **56/56 PASS** (33 cũ + 23 mới), hồi quy 11 Service **512/512 PASS**, mọi exit code 0. Test dùng Repository thật trong fixture tạm và proxy; chưa mô phỏng mọi dạng liên kết sai. G05 rollback lỗi chưa xử lý; TicketCancellationView chưa tích hợp API, chưa kiểm thử luồng hủy vé qua GUI. Bước 15 tiếp tục **BLOCKED ở GUI**, chưa DONE.

Ngày 02/12/2026: Backend G03 đã triển khai `ReportService::getMovieSoldTicketCount()` khớp Markdown CHỐT; ReportService **62/62 PASS** (46 cũ + 16 mới), hồi quy **11/11 Service: 528 PASS, 0 FAIL**, mọi exit code 0. Test ReportService dùng fake Repository; chưa kiểm thử tích hợp Repository thực, tràn `int` hoặc mọi dạng liên kết sai. ReportView chưa tích hợp API mới; Bước 13B tiếp tục **REVIEW**, chưa DONE.
