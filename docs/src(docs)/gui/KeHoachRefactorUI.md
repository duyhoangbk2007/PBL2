# Kế hoạch refactor GUI – PBL2 Cinema

> Kế hoạch triển khai | Nhánh tích hợp `refactor/ui` | Backend nền `75ec4309002cf67010aaf0d713ea3eba19fb92f6`.

## 1. Quy trình dành cho AI

Đọc AGENTS.md, gui.md, Business_UI_Contract.md v1.1, kế hoạch này, wireframe HTML và source/test thực tế trước mỗi nhiệm vụ. Tài liệu B13 chỉ tham khảo. Tận dụng GUI cũ, không bắt buộc giữ cách tổ chức code. GUI áp dụng Vibe Coding theo AGENTS.md, không cần Markdown riêng từng View.

AI chủ động code GUI, QSS, helper, adapter, CMake, script chạy và test GUI; build, test, sửa lỗi và cập nhật checklist. Không tự sửa Backend, quyền, TXT, dữ liệu thật hoặc commit/push/merge. View chỉ gọi Service; ApplicationContext quản lý Repository và load/save. Không bỏ chức năng hay test để ép build thành công. Nếu cần sửa tương thích tối thiểu ở View thuộc bước sau để build toàn target, ghi rõ và vẫn nghiệm thu nghiệp vụ ở bước tương ứng.

## 2. Tiến độ

Theo báo cáo nhóm, đã khôi phục 61 file B13. Bước 02 đã chốt theo yêu cầu ngày 01/12/2026; Bước 03 đã kiểm thử riêng ApplicationContext nhưng target GUI đầy đủ còn lỗi ở các màn hình cũ. Backend có mốc 473 PASS theo báo cáo, chưa chạy lại toàn bộ. Tiến độ 2/16 (12,5%). Trạng thái: TODO, IN_PROGRESS, REVIEW, BLOCKED, DONE. Chỉ DONE khi đạt nghiệm thu; bước 13 gồm A/B.

| Bước | Nhiệm vụ | Phụ trách | Trạng thái |
|---|---|---|---|
| 01 | Khôi phục GUI B13 | Kiệt | DONE theo báo cáo |
| 02 | Chốt tài liệu và Contract | Kiệt | DONE |
| 03 | ApplicationContext, CMake, main | Kiệt | REVIEW: Context đạt; GUI đầy đủ còn lỗi ở View/adapter cũ |
| 04 | Auth, LoginView, MainWindow | Kiệt | TODO |
| 05 | CatalogView và thành phần chung | Kiệt | TODO |
| 06 | MovieManagementView | Hoàng | REVIEW: View và test đã sửa; chờ build GUI tích hợp và kiểm tra trực quan |
| 07 | RoomManagementView | Hoàng | REVIEW: View và test đã sửa; chờ build GUI tích hợp và kiểm tra trực quan |
| 08 | SeatMapView | Hoàng | REVIEW: View và test đã sửa; chờ build GUI tích hợp và kiểm tra trực quan |
| 09 | ShowtimeManagementView | Hoàng | REVIEW: View và test đã sửa; chờ GUI tích hợp, kiểm tra trực quan và refresh Booking |
| 10 | StaffManagementView | Hoàng | REVIEW: View và test đã sửa; chờ build GUI tích hợp, kiểm tra trực quan và xác nhận phiên đăng nhập khi khóa tài khoản |
| 11 | MemberManagementView | Hoàng | REVIEW: View và test đã sửa; chờ GUI tích hợp, kiểm tra trực quan và refresh điểm với Booking |
| 12 | PricingManagementView | Kiệt | TODO |
| 13 | Lịch sử hóa đơn và báo cáo (13A/13B) | Kiệt | TODO |
| 14 | BookingAdapter, BookingView | Kiệt | TODO |
| 15 | TicketCancellationView | Kiệt | TODO |
| 16 | Kiểm thử tích hợp | Hoàng và Kiệt | TODO |

Hoàng và Kiệt có thể triển khai song song các View độc lập. Kiệt phụ trách `ApplicationContext`, `MainWindow`, CMake, `main.cpp`, script và thành phần GUI dùng chung; Hoàng chỉ sửa View/test ở Bước 06–11. Hai người thống nhất trước khi đổi API hoặc file dùng chung, review trước khi merge. Checkout Bước 06 đã xác nhận nhánh làm việc `refactor/hoang-ui`; `refactor/kiet-ui` và commit nền chung cần đối chiếu khi tích hợp, chưa ghi là đã xác nhận trong checkout này.

## 3. Checklist triển khai và nghiệm thu

### 01 – Khôi phục GUI
- [x] Khôi phục GUI, test, tài nguyên, cấu hình B13; giữ Backend mới; copy wireframe theo báo cáo nhóm.
- [x] Xác minh checkout và git status trước bước 03; giữ nguyên thay đổi `AGENTS.md` và thư mục tài liệu GUI chưa được theo dõi từ trước.

### 02 – Tài liệu
- [x] Soạn ba file Markdown nền.
- [x] Nhóm chốt, đối chiếu wireframe và checkout, thống nhất Contract chính thức thay tài liệu cũ. Không tạo thêm tài liệu từng class.

### 03 – ApplicationContext, CMake, main
- [x] Include Repository cụ thể; inject đúng 11 Service theo Contract, đặc biệt Seat/Showtime; dùng chung Auth và Repository.
- [x] Load đúng dependency; main định vị thư mục dữ liệu qua Qt và chuyển working directory trước khi mở tên file ASCII, tránh lỗi đường dẫn Unicode trên Windows. Test file Ticket thiếu và nạp lại đã đạt; chưa kiểm tra mọi dạng TXT sai.
- [x] saveAll preflight tất cả Repository và bảng quyền/Pricing, lưu theo dependency, báo file lỗi và các file đã ghi; không ghi lại bảng quyền/Pricing, có cờ chặn lưu RAM nghi bất nhất. Test với thư mục tạm đã đạt; chưa nối closeEvent (thuộc Bước 04).
- [x] CMake C++17, Qt6 Widgets/Test, AUTOMOC/AUTORCC, target và script theo file thật; bỏ tham chiếu ba test Backend B13 không còn tồn tại, thêm test ApplicationContext. Không sửa API GUI cũ ở bước này.
- Nghiệm thu: build, khởi động fixture hợp lệ, test load/save bằng thư mục tạm; nếu API gap chặn build, báo BLOCKED.

**Kết quả Bước 03 (01/12/2026):** Cấu hình CMake thành công (exit 0); build `test_application_context` thành công (exit 0), chạy **17 PASS / 0 FAIL / TOTAL 17, exit 0**. Build và chạy `test_booking_service` qua CMake thành công, **33 PASS / 0 FAIL / TOTAL 33, exit 0**; CTest hai target đạt 2/2, exit 0. Context đã kiểm tra nạp hợp lệ, file thiếu, chặn save khi load lỗi, lưu và load lại, không ghi Permission/Pricing, chặn RAM nghi bất nhất, và báo file cùng các bước đã ghi khi save thất bại. Fixture BookingService Simple xác nhận bán vé chỉ đổi RAM; `saveAll()` ghi Invoice/Ticket/Member, load lại giữ hóa đơn và điểm. Chưa chạy GUI vì target `pbl2_gui` build **FAIL, exit 1** do API cũ ở `SalesHistoryAdapter.cpp`, `InvoiceHistoryView.cpp`, `TicketCancellationView.cpp`, `BookingView.cpp`, `StaffManagementView.cpp`, `MainWindow.cpp`; chi tiết ở nhật ký cuối file. Chưa kiểm tra trực quan, đường dẫn Unicode bằng fixture thực hoặc đóng ứng dụng qua UI. `MainWindow::closeEvent` chưa gọi `saveAll()` và sẽ xử lý ở Bước 04; hiện không thể coi lưu khi thoát là đã tích hợp. Bước 03 ở REVIEW, có thể bắt đầu Bước 04 nhưng chưa nghiệm thu toàn GUI.

### 04 – Auth, LoginView, MainWindow
- [ ] Login đúng/sai, inactive, logout, phiên hết hiệu lực; không log mật khẩu.
- [ ] Menu theo hasPermission, bỏ isAdmin/isStaff/requireAdmin khỏi cấp quyền; khóa chức năng thiếu quyền/dữ liệu; xóa trạng thái nhạy cảm khi logout.
- [ ] closeEvent lưu qua ApplicationContext; không tự đóng khi lưu lỗi.
- Nghiệm thu: đăng nhập, điều hướng, quyền tùy chỉnh, đăng xuất, đóng ứng dụng đúng hành vi.

### 05 – CatalogView và thành phần chung
- [ ] Đồng bộ QSS, bảng, form, dialog, bộ lọc, trạng thái rỗng/lỗi, format ngày/tiền tiếng Việt theo wireframe.
- [ ] Layout co giãn, không cắt chữ, tránh signal lặp; giữ ID thay vì cache Model pointer; bỏ pending cũ nếu API đã hỗ trợ.
- Nghiệm thu: resize/điều hướng ổn định, widget nhất quán, không dữ liệu giả.

### 06 – MovieManagementView
- [x] Đã refactor `MovieManagementView.h/.cpp`, cập nhật `tests/GUI/test_catalog.cpp`: danh sách, tìm tên, lọc đang/sắp chiếu, thêm/sửa/xóa/bật tắt qua MovieService; ID do Service cấp, form đủ trường Model theo Contract.
- [ ] Chạy test GUI tích hợp và kiểm tra trực quan sau khi các thành phần GUI liên quan build được.
- Nghiệm thu: CRUD, dữ liệu sai, phim có liên kết bị từ chối đúng nghiệp vụ; refresh lựa chọn suất.

**Trạng thái Bước 06: REVIEW (02/12/2026).** `MovieManagementView.cpp` và `test_catalog.cpp` đã biên dịch thành công trong các target CMake tương ứng; `tests/test_movie_service.cpp` chạy đạt **41 PASS, 0 FAIL, Total 41**. Target `pbl2_gui` và `test_gui_navigation` vẫn build thất bại do API cũ trong các thành phần GUI ngoài phạm vi Bước 06, nên chưa chạy được test GUI tích hợp hoặc kiểm tra trực quan. Chỉ nghiệm thu hoàn toàn sau khi tích hợp các thành phần liên quan và chạy các kiểm tra còn thiếu; chưa đánh dấu DONE.

### 07 – RoomManagementView
- [x] Đã refactor `RoomManagementView.h/.cpp` và cập nhật phần Room trong `tests/GUI/test_catalog.cpp`: danh sách, thêm/sửa/xóa, `setRoomActive`; tên, kích thước, trạng thái; mở sơ đồ khi có quyền, không tự sửa ghế.
- [ ] Chạy test GUI tích hợp và kiểm tra trực quan sau khi các thành phần GUI liên quan build được.
- Nghiệm thu: CRUD, thu nhỏ phòng, phòng còn ghế/suất tham chiếu, suất tương lai; refresh danh sách phòng.

**Trạng thái Bước 07: REVIEW (02/12/2026).** `RoomManagementView.cpp` và `test_catalog.cpp` biên dịch thành công trong các target CMake tương ứng. `tests/test_room_service.cpp` đạt **43 PASS, 0 FAIL**; hồi quy `tests/test_movie_service.cpp` đạt **41 PASS, 0 FAIL**. Target `pbl2_gui` và `test_gui_navigation` vẫn build thất bại do API cũ ở các thành phần GUI ngoài phạm vi Bước 07, nên chưa chạy được test GUI tích hợp hoặc kiểm tra trực quan. Chỉ nghiệm thu hoàn toàn sau khi tích hợp các thành phần liên quan và chạy các kiểm tra còn thiếu; chưa đánh dấu DONE.

### 08 – SeatMapView
- [x] Đã refactor `SeatMapView.h/.cpp` và phần Seat trong `tests/GUI/test_catalog.cpp`; giữ `SeatGrid`, `QTableView`, delegate, bổ sung thông tin phòng và hướng dẫn theo wireframe. Hàng/cột, ô rỗng, STANDARD/VIP/COUPLE; ghế đôi một mã/một vị trí logic; thêm đúng ownership, sửa loại và xóa theo roomId + seatId.
- [x] Bỏ điều kiện khóa theo số suất chiếu và TODO cũ; giao kiểm tra khóa sơ đồ/lịch sử vé cho SeatService, không sao chép helper private. Dialog giữ dữ liệu khi Service từ chối hoặc ném exception.
- [ ] Chạy test GUI tích hợp và kiểm tra trực quan sau khi các thành phần GUI liên quan build được.
- Nghiệm thu: trùng mã/vị trí, ngoài phòng, lịch sử vé, sơ đồ khóa, quyền và refresh.

**Trạng thái Bước 08: REVIEW (02/12/2026).** `SeatMapView.cpp` và `test_catalog.cpp` biên dịch thành công trong các target CMake tương ứng; `git diff --check` sạch. `tests/test_seat_service.cpp` đạt **43 PASS, 0 FAIL**; hồi quy `tests/test_movie_service.cpp` đạt **41 PASS, 0 FAIL** và `tests/test_room_service.cpp` đạt **43 PASS, 0 FAIL**. Chưa chạy được test GUI tích hợp hoặc kiểm tra trực quan: `test_gui_navigation` lỗi API `isAdmin()`/`isStaff()` cũ tại `test_navigation.cpp`; `pbl2_gui` lỗi API quyền và kiểu `Invoice*` tại `SalesHistoryAdapter.cpp`. Các lỗi này ngoài phạm vi Bước 08 và cần phối hợp Kiệt khi tích hợp; chưa đánh dấu DONE. `SeatRepository.md` còn nội dung lỗi thời về trạng thái kiểm tra lịch sử Ticket tại SeatService, ghi nhận để rà soát tài liệu Backend riêng sau, không sửa trong bước này.

### 09 – ShowtimeManagementView
- [x] Đã refactor `ShowtimeManagementView.h/.cpp` và phần Showtime trong `tests/GUI/test_catalog.cpp`: bảng thời gian gộp, bộ lọc, số kết quả, trạng thái rỗng, thêm/xem/sửa/hủy/xóa qua ShowtimeService; chọn phim/phòng theo quyền đọc, tính `endAt` theo thời lượng bằng DateTime.
- [x] Phân biệt hủy và xóa, xác nhận riêng; không tự hủy vé/hoàn tiền. Service kiểm tra lịch, trạng thái và lịch sử Ticket/Invoice; form giữ dữ liệu khi `false` hoặc exception, refresh giữ bộ lọc/lựa chọn và hỗ trợ `refresh(movieId)`.
- [ ] Chạy test GUI tích hợp, kiểm tra trực quan và xác nhận refresh BookingView sau khi các thành phần GUI liên quan build được.
- Nghiệm thu: trùng lịch/khoảng nghỉ, ngày chiếu, suất quá giờ, lịch sử Ticket/Invoice và SOLD; refresh Booking.

**Trạng thái Bước 09: REVIEW (02/12/2026).** `ShowtimeManagementView.cpp` và `test_catalog.cpp` biên dịch thành công trong các target CMake tương ứng; `git diff --check` sạch. `tests/test_showtime_service.cpp` đạt **58 PASS, 0 FAIL**; `tests/test_showtime_repository.cpp` đạt **85 PASS, 0 FAIL**; hồi quy MovieService **41 PASS**, RoomService **43 PASS**, SeatService **43 PASS**. Tổng năm bài test **270 PASS, 0 FAIL**. Target `test_gui_navigation` và `pbl2_gui` vẫn build thất bại do API cũ trong `test_navigation.cpp`, `SalesHistoryAdapter.cpp`, `InvoiceHistoryView.cpp` và `TicketCancellationView.cpp`, ngoài phạm vi Bước 09. Chưa chạy test GUI tích hợp, kiểm tra trực quan hoặc xác nhận refresh BookingView; cần phối hợp Kiệt và chưa đánh dấu DONE. `ShowtimeRepository.md` và wireframe v8 còn mô tả ShowtimeService chưa hoàn thiện kiểm tra lịch sử/vé SOLD; ghi nhận để cập nhật riêng sau, không sửa hai tài liệu trong bước này.

### 10 – StaffManagementView
- [x] Đã refactor `StaffManagementView.h/.cpp` và phần Staff trong `tests/GUI/test_catalog.cpp`: danh sách, tìm kiếm, số kết quả, trạng thái rỗng, xem chi tiết, thêm/sửa, khóa/mở khóa qua `StaffService::setStaffActive(id, active)` thay cho `deactivateStaff()`.
- [x] Dùng Permission-only; không hiển thị credential; giữ mật khẩu cũ khi sửa hồ sơ mà không đổi mật khẩu, giữ dữ liệu form khi `false`/exception; chỉ quản lý STAFF, không đổi role hoặc xóa tài khoản.
- [ ] Chạy test GUI tích hợp, kiểm tra trực quan và xác nhận hành vi phiên đăng nhập khi tài khoản đang dùng bị khóa sau khi các thành phần GUI liên quan build được.
- Nghiệm thu: username trùng, dữ liệu sai, inactive/reactivate, login tương ứng, thiếu quyền.

**Trạng thái Bước 10: REVIEW (02/12/2026).** `StaffManagementView.cpp` và `test_catalog.cpp` biên dịch thành công; `git diff --check` sạch. Bảy bộ test Backend chạy đạt **317 PASS, 0 FAIL**: StaffService **32**, AuthService **31**, UserRepository **69**, MovieService **41**, RoomService **43**, SeatService **43**, ShowtimeService **58** PASS; mỗi bộ **0 FAIL**. Target `test_gui_navigation` và `pbl2_gui` vẫn build thất bại do lời gọi `isAdmin()`/`isStaff()` cũ và kiểu `Invoice*` không còn phù hợp tại `test_navigation.cpp`, `SalesHistoryAdapter.cpp`, `InvoiceHistoryView.cpp`, `TicketCancellationView.cpp` ngoài phạm vi Bước 10. Chưa chạy test GUI tích hợp hoặc kiểm tra trực quan. Cần phối hợp Kiệt kiểm tra hành vi phiên đăng nhập khi tài khoản đang dùng bị khóa; chưa đánh dấu DONE.

### 11 – MemberManagementView
- [x] Đã refactor `MemberManagementView.h/.cpp` và phần Member trong `tests/GUI/test_catalog.cpp`; giữ CatalogView, hoàn thiện danh sách, tìm kiếm, số kết quả, trạng thái rỗng và dialog chi tiết chỉ đọc.
- [x] Form thêm/sửa chỉ nhập tên và số điện thoại, giữ dữ liệu khi thao tác thất bại; khi sửa tra cứu lại theo `memberId` và lấy điểm mới nhất. Điểm chỉ đọc, thành viên mới 0 điểm; test Member đã bỏ `const_cast` sửa điểm trực tiếp.
- [ ] Chạy test GUI tích hợp, kiểm tra trực quan và xác nhận refresh thành viên/điểm với BookingView sau bán/hủy vé.
- Nghiệm thu: giữ số 0 đầu, điện thoại trùng/sai, điểm không đổi bởi form; refresh Booking.

**Trạng thái Bước 11: REVIEW (02/12/2026).** `MemberManagementView.cpp` và `test_catalog.cpp` biên dịch riêng thành công; `git diff --check` sạch. `tests/test_member_repository.cpp` đạt **204 PASS, 0 FAIL**. Toàn bộ 11 bộ test Service Backend đạt **473 PASS, 0 FAIL**: MovieService **41**, RoomService **43**, AuthService **31**, StaffService **32**, MemberService **45**, PricingService **67**, SeatService **43**, ShowtimeService **58**, InvoiceService **34**, ReportService **46**, BookingService **33** PASS; mỗi bộ **0 FAIL**. Build `pbl2_gui` và `test_gui_navigation` vẫn thất bại do API quyền `isAdmin()`/`isStaff()` cũ và kiểu `Invoice*` tại các thành phần ngoài phạm vi Bước 11. Chưa chạy test GUI tích hợp hoặc kiểm tra trực quan. Kiệt cần phối hợp xác nhận refresh dữ liệu thành viên và điểm giữa MemberManagementView và BookingView sau bán/hủy vé; chưa đánh dấu DONE.

**Tổng kết phần Hoàng:** Đã triển khai code **6/6 View** của Bước 06–11; cả sáu đang **REVIEW**, chờ nghiệm thu GUI tích hợp và các kiểm tra trực quan/liên màn hình tương ứng.

### 12 – PricingManagementView
- [ ] Ba giá ghế và hai tỷ lệ; cập nhật từng trường qua PricingService, giá hữu hạn dương, tỷ lệ 0–100; ghi ngay theo Service.
- [ ] Nếu áp dụng nhiều trường, báo từng kết quả, đọc lại cấu hình thật; không tuyên bố atomic.
- Nghiệm thu: cập nhật, lỗi input/ghi, mở lại đúng giá, lịch sử giá vé không đổi.

### 13A – InvoiceHistoryView, SalesHistoryAdapter, HistoryWidgets
- [ ] Lọc [from,to), mã, nhân viên/thành viên theo OWN/ALL; ALL ưu tiên, OWN chỉ liệt kê ngày hiện tại của mình, tra mã cũ của mình được.
- [ ] Tổng gốc/hoàn/còn lại/trạng thái từ InvoiceService; chi tiết vé chỉ qua API đọc const hợp lệ; không const_cast hay bypass quyền.
- Nghiệm thu: thứ tự, phạm vi quyền, khoảng ngày, hủy một phần/toàn bộ, dữ liệu lỗi không biến thành 0.

### 13B – ReportView
- [ ] Dùng 7 API ReportService, REPORT_VIEW, lọc ngày/tháng [from,to); tổng bán/hoàn/thuần (có thể âm), số vé bán/hủy, top phim đúng Contract; không tự tính số vé theo phim nếu thiếu API.
- Nghiệm thu: kỳ rỗng, hoàn khác kỳ, top hòa doanh thu, lỗi dữ liệu ngoài kỳ. Bước 13 DONE khi A/B đều đạt.

### 14 – BookingAdapter, BookingView
- [ ] Chọn phim/suất, getAvailableSeats trả vector<const Seat*>; không suy vector rỗng luôn là hết ghế.
- [ ] Chọn ghế, stack undo, đổi suất/reset xóa lựa chọn; REGULAR/STUDENT từng ghế, tối đa một thành viên; preview giá/điểm qua calculateBooking, không tự tính.
- [ ] Xác nhận tuổi, học sinh và thu tiền tại quầy; createBooking một lần, chống double click; lấy invoiceId khi true; không tự save.
- [ ] Refresh ghế/hóa đơn/điểm/báo cáo; lỗi sau xác nhận thu tiền cần đối soát; nghi rollback lỗi thì khóa ghi/save.
- Nghiệm thu: các loại ghế/vé, ưu đãi, undo, ghế trùng/đã bán, suất hết hạn, thiếu quyền, từ chối xác nhận, điểm và hóa đơn đúng; TXT chưa đổi trước khi thoát.

### 15 – TicketCancellationView
- [ ] Tra vé qua đường đọc Service hợp lệ, TICKET_CANCEL và quyền đọc cần thiết; không role cứng; hiển thị snapshot tiền thực trả nếu có API hợp lệ.
- [ ] Nhập lý do, xác nhận hoàn tại quầy, cancelTicket một lần; không sửa vé/điểm trực tiếp; thiếu API tra cứu/preview an toàn thì báo BLOCKED, không giả lập.
- [ ] Refresh ghế/điểm/hóa đơn/báo cáo; lỗi sau xác nhận hoàn tiền cần đối soát.
- Nghiệm thu: hủy hợp lệ, hủy lần hai, quá giờ, thiếu điểm/quyền, từ chối xác nhận; bán lại ghế, giữ snapshot, lưu khi thoát.

### 16 – Kiểm thử tích hợp
- [ ] Build sạch, chạy script, kiểm tra Qt runtime và data directory; chạy toàn bộ test Backend hiện có và GUI, ghi PASS/FAIL/exit code thật.
- [ ] E2E: login → tạo danh mục/suất → bán nhiều vé → hóa đơn/báo cáo → hủy → bán lại → đóng/mở → đối chiếu dữ liệu và điểm.
- [ ] Quyền mặc định/tùy chỉnh, dữ liệu rỗng, lỗi load/save giữa chừng, rollback lỗi nếu fixture hỗ trợ, chống gửi lặp; chỉ dùng fixture/thư mục tạm.
- [ ] Xác minh RAM lưu khi thoát, Pricing ghi ngay, không save RAM nghi bất nhất; không hứa crash recovery hoặc ghi đa file nguyên tử.
- [ ] Kiểm tra trực quan tất cả màn hình/dialog theo wireframe, resize, font tiếng Việt, cuộn, trạng thái lỗi; người dùng xác nhận trên máy thật nếu AI không có màn hình.
- [ ] Tổng hợp blocker và phần chưa test; không nghiệm thu toàn bộ nếu chức năng bắt buộc BLOCKED hoặc test liên quan FAIL.

## 4. API gap và rủi ro

| Mã | Vấn đề | Xử lý |
|---|---|---|
| G01 | const Invoice* nhưng getTicketAt không const | OPEN: xác minh Model, xin API đọc nếu cần |
| G02 | Thiếu tra cứu Ticket/preview hoàn tiền | OPEN: có thể chặn bước 15, không bypass |
| G03 | Thiếu số vé theo phim | LIMITATION: không tạo số liệu giả |
| G04 | Thiếu API preflight khóa sơ đồ | LIMITATION: dùng kết quả SeatService |
| G05 | Rollback lỗi, ghi TXT không nguyên tử | OPEN: khóa ghi khi nghi bất nhất, test lỗi |
| G06 | CMake/test cũ, API GUI đã bỏ | CMake đã bỏ tham chiếu test mất ở Bước 03; API cũ trong View/adapter còn OPEN và được xử lý ở Bước 04, 10, 13–15. `pbl2_gui` vẫn build FAIL. |
| G07 | Xóa Staff/Member, đổi điểm, quản trị quyền | OUT_OF_SCOPE |

Chỉ RESOLVED khi có đường tích hợp hợp lệ và test thực tế. Đề xuất API Backend kèm quyền, lý do, tác động; chờ nhóm duyệt trước khi sửa.

## 5. Báo cáo sau mỗi bước

Ghi bước/trạng thái, file thay đổi, chức năng đã làm, lệnh build/test và kết quả thực tế, kiểm tra trực quan, blocker/giới hạn, quyết định cần duyệt và bước tiếp theo. Không ghi PASS dự đoán. Nếu thiếu Qt/compiler, ghi lệnh chưa chạy và hướng dẫn người dùng chạy. Không tự chuyển bước hoặc commit/push.

Nhật ký ban đầu: bước 01 hoàn thành theo báo cáo khôi phục 61 file; bước 02 đã được chốt ngày 01/12/2026. Bước 03: sửa `ApplicationContext.h/.cpp`, `main.cpp`, `CMakeLists.txt`, `Chay-PBL2.cmd`, thêm `tests/GUI/test_application_context.cpp`; không sửa Backend. Lệnh: `cmake -S . -B build/qt-phase1 -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.11.2/mingw_64 -DBUILD_TESTING=ON`, `cmake --build build/qt-phase1 --target test_application_context test_booking_service`, `ctest --test-dir build/qt-phase1 -R '^(application_context|booking_service)$' --output-on-failure`. Cấu hình và hai test thành công như trên. `cmake --build build/qt-phase1 --target pbl2_gui -j 4 -- -k 0` exit 1: `SalesHistoryAdapter` dùng `isAdmin()` và kiểu Invoice mutable cũ (Bước 13/15), `InvoiceHistoryView` và `TicketCancellationView` dùng `isAdmin()` (Bước 13/15), `BookingView` dùng `vector<Seat*>` thay vì `vector<const Seat*>` (Bước 14), `StaffManagementView` gọi `deactivateStaff()` (Bước 10), `MainWindow` dùng `isAdmin()/isStaff()` (Bước 04). Các lỗi này không được bypass bằng sửa Backend; target GUI và GUI test chưa chạy được. Script chạy chỉ có thể thử sau khi build target GUI.
