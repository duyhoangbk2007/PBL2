# Kế hoạch refactor GUI – PBL2 Cinema

> Kế hoạch triển khai | Nhánh tích hợp `refactor/ui` | Backend nền `75ec4309002cf67010aaf0d713ea3eba19fb92f6`.

## 1. Quy trình dành cho AI

Đọc AGENTS.md, gui.md, Business_UI_Contract.md v1.1, kế hoạch này, wireframe HTML và source/test thực tế trước mỗi nhiệm vụ. Tài liệu B13 chỉ tham khảo. Tận dụng GUI cũ, không bắt buộc giữ cách tổ chức code. GUI áp dụng Vibe Coding theo AGENTS.md, không cần Markdown riêng từng View.

AI chủ động code GUI, QSS, helper, adapter, CMake, script chạy và test GUI; build, test, sửa lỗi và cập nhật checklist. Không tự sửa Backend, quyền, TXT, dữ liệu thật hoặc commit/push/merge. View chỉ gọi Service; ApplicationContext quản lý Repository và load/save. Không bỏ chức năng hay test để ép build thành công. Nếu cần sửa tương thích tối thiểu ở View thuộc bước sau để build toàn target, ghi rõ và vẫn nghiệm thu nghiệp vụ ở bước tương ứng.

## 2. Tiến độ

Theo báo cáo nhóm, đã khôi phục 61 file B13. Bước 02 đã chốt theo yêu cầu ngày 01/12/2026; Bước 03 đã kiểm thử riêng ApplicationContext nhưng target GUI đầy đủ còn lỗi ở StaffManagementView (Bước 10). Backend đã chạy lại 11 Service: 528 PASS, 0 FAIL, mọi exit code 0; G01, G02, G03 đã tích hợp trong các View của Kiệt nhưng chưa nghiệm thu GUI đầy đủ. Tiến độ 2/16 (12,5%). Trạng thái: TODO, IN_PROGRESS, REVIEW, BLOCKED, DONE. Chỉ DONE khi đạt nghiệm thu; bước 13 gồm A/B.

| Bước | Nhiệm vụ | Phụ trách | Trạng thái |
|---|---|---|---|
| 01 | Khôi phục GUI B13 | Kiệt | DONE theo báo cáo |
| 02 | Chốt tài liệu và Contract | Kiệt | DONE |
| 03 | ApplicationContext, CMake, main | Kiệt | REVIEW: Context 20/20 PASS; GUI đầy đủ còn lỗi ở StaffManagementView |
| 04 | Auth, LoginView, MainWindow | Kiệt | REVIEW: LoginView 7/7 PASS; MainWindow biên dịch, chưa chạy nghiệm thu |
| 05 | CatalogView và thành phần chung | Kiệt | REVIEW: Catalog 13/13 PASS; GUI đầy đủ còn lỗi View khác |
| 06 | MovieManagementView | Hoàng | TODO |
| 07 | RoomManagementView | Hoàng | TODO |
| 08 | SeatMapView | Hoàng | TODO |
| 09 | ShowtimeManagementView | Hoàng | TODO |
| 10 | StaffManagementView | Hoàng | TODO |
| 11 | MemberManagementView | Hoàng | TODO |
| 12 | PricingManagementView | Kiệt | REVIEW: test riêng 18/18 PASS; khóa sau lỗi ghi, GUI đầy đủ chưa build |
| 13 | Lịch sử hóa đơn và báo cáo (13A/13B) | Kiệt | 13A REVIEW: G01 GUI 16/16 PASS; 13B REVIEW: G03 GUI 16/16 PASS; chưa build/chạy ứng dụng đầy đủ |
| 14 | BookingAdapter, BookingView | Kiệt | REVIEW: test riêng 23/23 PASS; GUI đầy đủ chưa build |
| 15 | TicketCancellationView | Kiệt | REVIEW: G02 GUI 30/30 PASS; chưa test rollback lỗi và ứng dụng đầy đủ |
| 16 | Kiểm thử tích hợp | Hoàng và Kiệt | TODO |

Hoàng và Kiệt có thể triển khai song song các View độc lập. Kiệt phụ trách `ApplicationContext`, `MainWindow`, CMake, `main.cpp`, script và thành phần GUI dùng chung; Hoàng chỉ sửa View/test ở Bước 06–11. Hai người thống nhất trước khi đổi API hoặc file dùng chung, review trước khi merge. Nhánh làm việc **dự kiến** là `refactor/kiet-ui` và `refactor/hoang-ui`, cùng tách từ **một commit nền** trên `refactor/ui`; chưa coi hai nhánh này đã được tạo.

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
- [x] Login đúng/sai, inactive và lỗi nạp lúc khởi động đã test; mật khẩu được xóa sau thử đăng nhập, không log. Đăng xuất và phiên hết hiệu lực trong MainWindow đã code nhưng chưa chạy nghiệm thu.
- [x] MainWindow dùng `hasPermission()` cho sidebar/điều hướng, bỏ `isAdmin()/isStaff()` khỏi cấp quyền; role chỉ để hiển thị. Khi phiên mất hiệu lực, tự trở lại LoginView; khi logout, xóa màn hình phiên. MainWindow đã biên dịch, chưa chạy kiểm thử tương tác.
- [x] `closeEvent` gọi `ApplicationContext::saveAll()`; nếu lỗi thì báo file/bước ghi từ Context và giữ cửa sổ mở. Chưa chạy kiểm thử đóng cửa sổ vì target GUI đầy đủ chưa build.
- Nghiệm thu: đăng nhập, điều hướng, quyền tùy chỉnh, đăng xuất, đóng ứng dụng đúng hành vi.

**Kết quả Bước 04 (01/12/2026):** Cấu hình CMake và build `test_login_view` thành công, **7 PASS / 0 FAIL / TOTAL 7, exit 0**; kiểm tra mật khẩu sai, tài khoản inactive, đăng nhập đúng, Permission tùy chỉnh, logout/reset và chặn login khi nạp lỗi. Hồi quy `test_application_context` **17/17 PASS**, `test_booking_service` **33/33 PASS**; CTest **3/3 PASS, exit 0**. `MainWindow.cpp`, `LoginView.cpp` và `main.cpp` biên dịch trong target `pbl2_gui`, nhưng build toàn target **FAIL, exit 1** tại `SalesHistoryAdapter`, `InvoiceHistoryView`, `TicketCancellationView`, `BookingAdapter/BookingView`, `StaffManagementView` do API cũ của các bước 10, 13–15. Chưa chạy kiểm thử điều hướng/closeEvent hoặc kiểm tra trực quan; Bước 04 giữ **REVIEW**, không đánh dấu DONE. Bước 03 vẫn REVIEW vì chưa khởi động GUI đầy đủ.

### 05 – CatalogView và thành phần chung
- [ ] Đồng bộ QSS, bảng, form, dialog, bộ lọc, trạng thái rỗng/lỗi, format ngày/tiền tiếng Việt theo wireframe.
- [ ] Layout co giãn, không cắt chữ, tránh signal lặp; giữ ID thay vì cache Model pointer; bỏ pending cũ nếu API đã hỗ trợ.
- Nghiệm thu: resize/điều hướng ổn định, widget nhất quán, không dữ liệu giả.

**Kết quả Bước 05 (01/12/2026):** Đã chuẩn hóa QSS dùng chung và CatalogView: bảng xen kẽ, nút hành động, form/dialog, ô tìm kiếm, trạng thái RAM/lỗi; lọc trên dữ liệu đang hiển thị, giữ ID thay vì Model pointer, không lộ exception kỹ thuật và không đổi API công khai. `test_catalog_view` **13 PASS / 0 FAIL / TOTAL 13, exit 0**; hồi quy BookingService 33/33, ApplicationContext 17/17, LoginView 7/7; CTest **4/4 PASS, exit 0**. Đã xem ảnh chụp CatalogView trong Qt offscreen; chưa kiểm tra format ngày/tiền ở từng View, resize/điều hướng trên ứng dụng đầy đủ hoặc giao diện desktop. Build `pbl2_gui` **FAIL, exit 1** ở `StaffManagementView` (Bước 10), `SalesHistoryAdapter`/`InvoiceHistoryView` (Bước 13), `BookingView` (Bước 14), `TicketCancellationView` (Bước 15) do API cũ. CatalogView biên dịch. Giữ **REVIEW** cho đến khi nghiệm thu GUI đầy đủ.

### 06 – MovieManagementView
- [ ] Danh sách, tìm tên, đang/sắp chiếu, thêm/sửa/xóa/bật tắt qua MovieService; ID do Service cấp; form đủ trường Model theo Contract.
- Nghiệm thu: CRUD, dữ liệu sai, phim có liên kết bị từ chối đúng nghiệp vụ; refresh lựa chọn suất.

### 07 – RoomManagementView
- [ ] Danh sách, thêm/sửa/xóa, setRoomActive; tên, kích thước, trạng thái; mở sơ đồ khi có quyền, không tự sửa ghế.
- Nghiệm thu: CRUD, thu nhỏ phòng, phòng còn ghế/suất tham chiếu, suất tương lai; refresh danh sách phòng.

### 08 – SeatMapView
- [ ] Hàng/cột, ô rỗng, STANDARD/VIP/COUPLE; ghế đôi một mã/một vé; add đúng ownership, sửa loại, xóa theo roomId + seatId.
- [ ] Giao kiểm tra khóa sơ đồ/lịch sử vé cho SeatService, không sao chép helper private.
- Nghiệm thu: trùng mã/vị trí, ngoài phòng, lịch sử vé, sơ đồ khóa, quyền và refresh.

### 09 – ShowtimeManagementView
- [ ] Danh sách/lọc, thêm/sửa/hủy/xóa; phim/phòng qua Service có quyền đọc; giờ kết thúc theo thời lượng, Service quyết định hợp lệ.
- [ ] Hủy khác xóa; không tự hủy vé/hoàn tiền, không sửa suất có lịch sử vé.
- Nghiệm thu: trùng lịch/khoảng nghỉ, ngày chiếu, suất quá giờ, lịch sử Ticket/Invoice và SOLD; refresh Booking.

### 10 – StaffManagementView
- [ ] Danh sách, tìm, thêm/sửa, setStaffActive hai chiều theo STAFF_DEACTIVATE; không hiển thị mật khẩu, giữ credential khi sửa hồ sơ nếu không đổi mật khẩu; không đổi role/xóa Staff/quản lý Admin.
- Nghiệm thu: username trùng, dữ liệu sai, inactive/reactivate, login tương ứng, thiếu quyền.

### 11 – MemberManagementView
- [ ] Danh sách, tìm mã/điện thoại, thêm/sửa tên và điện thoại; điểm chỉ đọc, mới 0 điểm; không thêm email/xóa/đổi điểm.
- Nghiệm thu: giữ số 0 đầu, điện thoại trùng/sai, điểm không đổi bởi form; refresh Booking.

### 12 – PricingManagementView
- [ ] Ba giá ghế và hai tỷ lệ; cập nhật từng trường qua PricingService, giá hữu hạn dương, tỷ lệ 0–100; ghi ngay theo Service.
- [ ] Nếu áp dụng nhiều trường, báo từng kết quả, đọc lại cấu hình thật; không tuyên bố atomic.
- Nghiệm thu: cập nhật, lỗi input/ghi, mở lại đúng giá, lịch sử giá vé không đổi.

**Kết quả Bước 12 (01/12/2026):** PricingManagementView hiển thị năm giá trị thật qua `getPricing()`, chỉ cho sửa khi có `PRICING_UPDATE` và đọc được bằng `PRICING_VIEW`; kiểm tra input trước khi gọi từng API update, dừng ở trường lỗi, báo các trường đã ghi TXT và đọc lại trạng thái Service. Test riêng **16 PASS / 0 FAIL / TOTAL 16, exit 0** với fixture tạm: quyền, giá bằng 0, ghi thành công, lỗi ghi và nạp lại từ TXT. CTest BookingService, ApplicationContext, LoginView, CatalogView, PricingView **5/5 PASS, exit 0**. `pbl2_gui` **FAIL, exit 1** do API cũ ở Bước 10, 13–15; PricingManagementView biên dịch. Chưa kiểm thử lỗi ở lần ghi thứ hai trong một lượt, ghi TXT bị cắt giữa chừng, lịch sử vé không đổi hoặc chạy GUI đầy đủ; giữ **REVIEW**.

### 13A – InvoiceHistoryView, SalesHistoryAdapter, HistoryWidgets
- [ ] Lọc [from,to), mã, nhân viên/thành viên theo OWN/ALL; ALL ưu tiên, OWN chỉ liệt kê ngày hiện tại của mình, tra mã cũ của mình được.
- [ ] Tổng gốc/hoàn/còn lại/trạng thái từ InvoiceService; chi tiết vé chỉ qua API đọc const hợp lệ; không const_cast hay bypass quyền.
- Nghiệm thu: thứ tự, phạm vi quyền, khoảng ngày, hủy một phần/toàn bộ, dữ liệu lỗi không biến thành 0.

**Kết quả 13A (01/12/2026):** Lịch sử dùng `InvoiceService::getInvoiceHistory()`/`findInvoiceById()` trả con trỏ const, lấy trạng thái, tiền hoàn và còn lại qua Service; lọc mã nhân viên bằng API Service, phim/suất trong tập đã được Service phân quyền. OWN chỉ liệt kê hôm nay nhưng tra mã cũ của mình; ALL theo Permission, không theo role. Bỏ dữ liệu DEMO khỏi InvoiceHistoryView. Test riêng **15 PASS / 0 FAIL / TOTAL 15, exit 0** (quyền tùy chỉnh, ngày, mã, hóa đơn không tồn tại, hủy một phần/toàn bộ, lỗi nạp Ticket, hộp thoại API Gap); CTest liên quan **6/6 PASS, exit 0**. `SalesHistoryAdapter.cpp`/`InvoiceHistoryView.cpp` biên dịch; `pbl2_gui` **FAIL, exit 1** tại View Bước 10, 14, 15. Chưa test dữ liệu vé hỏng sau nạp, hóa đơn cũ OWN trong fixture này, chi tiết từng vé hoặc GUI đầy đủ; giữ **REVIEW**. Không triển khai 13B hay hủy vé.

**Cập nhật G01 (02/12/2026):** Backend `getInvoiceTickets()` đã khớp Markdown và đạt 16/16 test mới; InvoiceService đạt 50/50, hồi quy 11 Service 489/489 PASS, mọi exit code 0. Test G01 dùng fake Repository; chưa kiểm thử tích hợp Repository thực hoặc lưu nạp TXT. InvoiceHistoryView chưa gọi API mới, chưa hiển thị bảng vé; 13A vẫn **REVIEW**, G01 chưa hoàn tất ở GUI.

### 13B – ReportView
- [ ] Dùng 8 API ReportService, REPORT_VIEW, lọc ngày/tháng [from,to); tổng bán/hoàn/thuần (có thể âm), số vé bán/hủy, top phim đúng Contract; số vé theo phim lấy từ Service.
- Nghiệm thu: kỳ rỗng, hoàn khác kỳ, top hòa doanh thu, lỗi dữ liệu ngoài kỳ. Bước 13 DONE khi A/B đều đạt.

**Kết quả 13B (01/12/2026):** ReportView chỉ hiển thị dữ liệu thật qua 7 API ReportService, kiểm tra `REPORT_VIEW` thay vì role, dùng khoảng `[from,to)` với ngày cuối trên UI chuyển thành 00:00 ngày kế. Biểu đồ dùng `getActualRevenue()` cho từng ngày hoặc từng tháng khi kỳ dài; bảng phim dùng `getTopMovies()` và `getMovieRevenue()`, cột số vé/phim hiển thị `—` theo G03. Đã bỏ chế độ DEMO khỏi ReportView và xóa số liệu cũ khi áp dụng kỳ mới. Test riêng **15 PASS / 0 FAIL / TOTAL 15, exit 0** (kỳ rỗng/sai, doanh thu âm, hoàn khác kỳ, xếp hạng hòa, quyền tùy chỉnh, lỗi nạp Ticket ngoài kỳ); hồi quy InvoiceHistoryView **15/15 PASS**; CTest liên quan **7/7 PASS, exit 0**. ReportView và adapter biên dịch; `pbl2_gui` **FAIL, exit 1** tại View Bước 10, 14, 15. Chưa kiểm thử dữ liệu hỏng sau nạp hay giao diện ứng dụng đầy đủ; 13B **REVIEW**, Bước 13 chưa DONE vì G01 chưa tích hợp GUI và build GUI chưa đạt.

### 14 – BookingAdapter, BookingView
- [ ] Chọn phim/suất, getAvailableSeats trả vector<const Seat*>; không suy vector rỗng luôn là hết ghế.
- [ ] Chọn ghế, stack undo, đổi suất/reset xóa lựa chọn; REGULAR/STUDENT từng ghế, tối đa một thành viên; preview giá/điểm qua calculateBooking, không tự tính.
- [ ] Xác nhận tuổi, học sinh và thu tiền tại quầy; createBooking một lần, chống double click; lấy invoiceId khi true; không tự save.
- [ ] Refresh ghế/hóa đơn/điểm/báo cáo; lỗi sau xác nhận thu tiền cần đối soát; nghi rollback lỗi thì khóa ghi/save.
- Nghiệm thu: các loại ghế/vé, ưu đãi, undo, ghế trùng/đã bán, suất hết hạn, thiếu quyền, từ chối xác nhận, điểm và hóa đơn đúng; TXT chưa đổi trước khi thoát.

**Kết quả Bước 14 (01/12/2026):** BookingAdapter dùng `vector<const Seat*>`; kết quả ghế rỗng được báo không xác định nguyên nhân, không gán tất cả đã bán. BookingView giữ ID ghế, dùng ba API BookingService Simple, không tự tính tiền/điểm; xác nhận tuổi, giấy tờ học sinh và thu tiền trước `createBooking()`. Kết quả thành công chỉ nằm trong RAM, chặn gửi lặp và tải lại danh mục/ghế; InvoiceHistoryView/ReportView refresh khi điều hướng từ MainWindow, SeatMapView/MemberManagementView đã có refresh khi điều hướng. `false` sau xác nhận thu tiền khóa lượt bán để đối soát; exception khóa bán và `saveAll()` qua `blockSaving()` vì không thể xác minh rollback. Test riêng **21 PASS / 0 FAIL / TOTAL 21, exit 0**: quyền, ghế đã bán, ghế rỗng, undo, vé REGULAR/STUDENT/COUPLE, thành viên, báo giá, xác nhận, tạo hóa đơn/điểm, TXT chưa đổi, chống bấm lặp, lưu/mở lại, refresh sau bán từ nguồn khác. CTest liên quan **8/8 PASS, exit 0**. `BookingView.cpp`/`MainWindow.cpp` biên dịch; `pbl2_gui` **FAIL, exit 1** tại StaffManagementView (Bước 10) và TicketCancellationView (Bước 15). Chưa test exception/rollback lỗi, refresh liên màn hình qua ứng dụng đầy đủ, hạn suất đã bắt đầu tại runtime hoặc kiểm tra trực quan desktop; giữ **REVIEW**. Bước 15 chưa triển khai.

### 15 – TicketCancellationView
- [ ] Tra vé qua đường đọc Service hợp lệ, TICKET_CANCEL và quyền đọc cần thiết; không role cứng; hiển thị snapshot tiền thực trả nếu có API hợp lệ.
- [ ] Nhập lý do, xác nhận hoàn tại quầy, cancelTicket một lần; không sửa vé/điểm trực tiếp; thiếu API tra cứu/preview an toàn thì báo BLOCKED, không giả lập.
- [ ] Refresh ghế/điểm/hóa đơn/báo cáo; lỗi sau xác nhận hoàn tiền cần đối soát.
- Nghiệm thu: hủy hợp lệ, hủy lần hai, quá giờ, thiếu điểm/quyền, từ chối xác nhận; bán lại ghế, giữ snapshot, lưu khi thoát.

**Kết quả Bước 15 (01/12/2026):** Đã gỡ preview DEMO và mọi nút hủy dựa trên dữ liệu vé không có đường đọc hợp lệ. TicketCancellationView cho nhập mã hóa đơn hoặc vé; mã hóa đơn chỉ hiện tóm tắt qua InvoiceService nếu có quyền đọc, mã vé báo thiếu API. Lý do, xác nhận hoàn và nút gửi đang khóa theo Contract vì không thể kiểm tra vé, điều kiện hủy hoặc số tiền phải hoàn trước thao tác tại quầy. Không gọi `cancelTicket()` từ GUI khi thiếu thông tin này; không tự truy cập Repository/const_cast. Test riêng **18 PASS / 0 FAIL / TOTAL 18, exit 0**: trạng thái BLOCKED/Permission và không ghi TXT ở GUI; trực tiếp kiểm thử BookingService trong fixture với hủy thành công, hủy lặp, vé không tồn tại, suất đã bắt đầu, lý do sai, thiếu xác nhận và thiếu quyền. Hồi quy liên quan **CTest 9/9 PASS, exit 0**. TicketCancellationView/MainWindow biên dịch; `pbl2_gui` **FAIL, exit 1** tại StaffManagementView (Bước 10). Chưa có E2E hủy qua GUI, làm mới các màn hình sau hủy qua GUI hoặc kiểm thử rollback lỗi; trạng thái **BLOCKED** theo G02, không đánh dấu DONE.

**Cập nhật G02 Backend (02/12/2026):** `BookingService::previewCancellation()` và `CancellationSummary` đã triển khai khớp Markdown; BookingService **56/56 PASS** (33 cũ + 23 mới), hồi quy **11/11 Service 512/512 PASS**, mọi exit code 0. Test dùng Repository thật trong fixture tạm và proxy để mô phỏng chưa load/đếm ghi; chưa mô phỏng mọi dạng liên kết sai, chưa xử lý rollback G05 hoặc kiểm thử hủy vé qua GUI. TicketCancellationView chưa gọi API mới, nên Bước 15 vẫn **BLOCKED ở GUI**, chưa DONE.

**Cập nhật GUI G01–G03, G05 (02/12/2026):** InvoiceHistoryView hiển thị bảng vé SOLD/CANCELLED qua `getInvoiceTickets()`; TicketCancellationView dùng `previewCancellation()`, chỉ hủy sau khi đủ điều kiện/lý do/xác nhận và làm mới preview; ReportView dùng `getMovieSoldTicketCount()` cùng kỳ với doanh thu. Exception trong giao dịch bán/hủy chặn `saveAll()` và khóa ngay các trang thao tác qua MainWindow; không tự retry. Test GUI riêng: Invoice **16/16**, Report **16/16**, Cancellation **25/25**, Booking **23/23**, Context **18/18** PASS; CTest liên quan **9/9 PASS, exit 0**. Hồi quy Backend **11/11 Service, 528 PASS, 0 FAIL**, mọi exit code 0. Build các target test đạt; `pbl2_gui` **FAIL, exit 1** tại `src/gui/StaffManagementView.cpp:123` của Hoàng do `StaffService` không có `deactivateStaff()`. Chưa mô phỏng rollback thất bại qua GUI, chưa test refresh liên màn hình hoặc kiểm tra trực quan ứng dụng đầy đủ; Bước 03–05, 13A/B, 14–15 tiếp tục **REVIEW**, G05 chưa hoàn tất.

**Rà soát tiếp từ `644df92` (02/12/2026):** Đổi mã vé xóa preview, lý do và xác nhận hoàn; test thay đổi điều kiện giữa preview và hủy xác nhận Service từ chối và GUI không báo thành công. Lỗi ghi trong `saveAll()` khóa phiên, ngăn lần đóng kế tiếp ghi lại; lỗi ghi Pricing khóa form và chặn Context lưu. Test GUI riêng mới: Context **20/20**, Pricing **18/18**, Cancellation **30/30**; Invoice **16/16**, Report **16/16**, Booking **23/23**, Login **7/7**, Catalog **13/13**, tất cả exit 0. Chín target đã build mới đạt **CTest 9/9 PASS, exit 0**; hồi quy **11/11 Service 528 PASS, 0 FAIL**, mọi exit code 0. Build toàn bộ **FAIL, exit 1** ở `StaffManagementView.cpp:123` và test điều hướng cũ gọi `isAdmin()/isStaff()`; bốn executable tích hợp còn trên đĩa là bản cũ, nên lần `ctest` toàn bộ 13/13 exit 0 **không phải bằng chứng nghiệm thu hiện tại**. Chưa mô phỏng rollback thất bại thực qua View hoặc chạy closeEvent/desktop; G05 và các bước liên quan giữ REVIEW.

### 16 – Kiểm thử tích hợp
- [ ] Tích hợp hai nhánh từ cùng nền vào `refactor/ui` sau review; xử lý xung đột theo phạm vi file, đối chiếu Permission/API và bảo đảm không ghi đè Backend hay View của nhau.
- [ ] Hoàng cập nhật `StaffManagementView.cpp:123` theo API StaffService hiện có; nhóm sửa test điều hướng cũ dùng Permission-only và dữ liệu thật trong fixture, không xóa test DEMO chỉ để tạo PASS.
- [ ] Build sạch, chạy script, kiểm tra Qt runtime và data directory; chạy toàn bộ test Backend hiện có và GUI, ghi PASS/FAIL/exit code thật.
- [ ] E2E: login → tạo danh mục/suất → bán nhiều vé → hóa đơn/báo cáo → hủy → bán lại → đóng/mở → đối chiếu dữ liệu và điểm.
- [ ] Quyền mặc định/tùy chỉnh, dữ liệu rỗng, lỗi load/save giữa chừng, rollback lỗi nếu fixture hỗ trợ, chống gửi lặp; chỉ dùng fixture/thư mục tạm.
- [ ] Xác minh RAM lưu khi thoát, Pricing ghi ngay, không save RAM nghi bất nhất; không hứa crash recovery hoặc ghi đa file nguyên tử.
- [ ] Kiểm tra trực quan tất cả màn hình/dialog theo wireframe, resize, font tiếng Việt, cuộn, trạng thái lỗi; người dùng xác nhận trên máy thật nếu AI không có màn hình.
- [ ] Dùng fixture tạm để kiểm tra đóng/mở lại, lỗi ghi giữa chừng, khóa sau logout/login, preview hủy hết hiệu lực và refresh giữa View; thiết kế fixture rollback hỏng trước khi nhận G05 DONE.
- [ ] Tổng hợp blocker và phần chưa test; không nghiệm thu toàn bộ nếu chức năng bắt buộc BLOCKED hoặc test liên quan FAIL.

## 4. API gap và rủi ro

| Mã | Vấn đề | Xử lý |
|---|---|---|
| G01 | `InvoiceService::getInvoiceTickets(invoiceId)` theo INVOICE_VIEW_OWN/ALL | Đã tích hợp trong InvoiceHistoryView; GUI 16/16 PASS với Repository thật trong fixture tạm, Backend 50/50 PASS. Chưa kiểm tra desktop/ứng dụng đầy đủ; 13A REVIEW. |
| G02 | `previewCancellation()`/`CancellationSummary` với `TICKET_CANCEL` | Đã tích hợp trong TicketCancellationView; GUI 30/30 PASS, hủy trong RAM, đổi mã xóa xác nhận cũ và Service kiểm tra lại điều kiện, Backend 56/56 PASS. Chưa kiểm thử rollback lỗi qua View hoặc ứng dụng đầy đủ; Bước 15 REVIEW. |
| G03 | `getMovieSoldTicketCount(movieId,from,to)` với `REPORT_VIEW` | Đã tích hợp trong ReportView; GUI 16/16 PASS, Backend 62/62 PASS, hồi quy 11 Service 528/528 PASS. Chưa kiểm thử tràn int, mọi dạng liên kết sai hoặc giao diện đầy đủ; 13B REVIEW. |
| G04 | Thiếu API preflight khóa sơ đồ | LIMITATION: dùng kết quả SeatService |
| G05 | Rollback lỗi, ghi TXT không nguyên tử | PARTIAL: exception bán/hủy và lỗi ghi giá/lưu khóa `saveAll()` và trang thao tác; khóa không tự xóa khi logout/login. Context 20/20, Pricing 18/18, Booking 23/23, Cancellation 30/30 PASS. Chưa mô phỏng rollback thất bại qua GUI hoặc kiểm thử closeEvent thật; ghi TXT đa file chưa nguyên tử. Cần phối hợp Hoàng với các View ghi Bước 06–11. |
| G06 | CMake/test cũ, API GUI đã bỏ | OPEN: `StaffManagementView.cpp:123` của Hoàng gọi `deactivateStaff()` không có; test điều hướng cũ còn gọi `AuthService::isAdmin()/isStaff()` và dựa vào DEMO. `pbl2_gui`/hai target test tích hợp build FAIL. Cần cập nhật View Hoàng và test tích hợp ở Bước 16, không bỏ test để ép PASS. |
| G07 | Xóa Staff/Member, đổi điểm, quản trị quyền | OUT_OF_SCOPE |
| G08 | `BookingSummary` chỉ có tiền thực trả từng vé, tổng tiền và tổng điểm; không có giá gốc/giảm/điểm theo từng vé cho preview | LIMITATION: bảng xem lại hiển thị `—` ở ba cột này; nếu bắt buộc, cần API preview có chi tiết vé và quyền TICKET_SELL + PRICING_VIEW, không tự tính trong GUI |

Chỉ RESOLVED khi có đường tích hợp hợp lệ và test thực tế. Đề xuất API Backend kèm quyền, lý do, tác động; chờ nhóm duyệt trước khi sửa.

## 5. Báo cáo sau mỗi bước

Ghi bước/trạng thái, file thay đổi, chức năng đã làm, lệnh build/test và kết quả thực tế, kiểm tra trực quan, blocker/giới hạn, quyết định cần duyệt và bước tiếp theo. Không ghi PASS dự đoán. Nếu thiếu Qt/compiler, ghi lệnh chưa chạy và hướng dẫn người dùng chạy. Không tự chuyển bước hoặc commit/push.

Nhật ký ban đầu: bước 01 hoàn thành theo báo cáo khôi phục 61 file; bước 02 đã được chốt ngày 01/12/2026. Bước 03: sửa `ApplicationContext.h/.cpp`, `main.cpp`, `CMakeLists.txt`, `Chay-PBL2.cmd`, thêm `tests/GUI/test_application_context.cpp`; không sửa Backend. Lệnh: `cmake -S . -B build/qt-phase1 -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.11.2/mingw_64 -DBUILD_TESTING=ON`, `cmake --build build/qt-phase1 --target test_application_context test_booking_service`, `ctest --test-dir build/qt-phase1 -R '^(application_context|booking_service)$' --output-on-failure`. Cấu hình và hai test thành công như trên. `cmake --build build/qt-phase1 --target pbl2_gui -j 4 -- -k 0` exit 1: `SalesHistoryAdapter` dùng `isAdmin()` và kiểu Invoice mutable cũ (Bước 13/15), `InvoiceHistoryView` và `TicketCancellationView` dùng `isAdmin()` (Bước 13/15), `BookingView` dùng `vector<Seat*>` thay vì `vector<const Seat*>` (Bước 14), `StaffManagementView` gọi `deactivateStaff()` (Bước 10), `MainWindow` dùng `isAdmin()/isStaff()` (Bước 04). Các lỗi này không được bypass bằng sửa Backend; target GUI và GUI test chưa chạy được. Script chạy chỉ có thể thử sau khi build target GUI.
