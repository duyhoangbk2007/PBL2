# Kế hoạch refactor GUI – PBL2 Cinema

> Kế hoạch triển khai | Nhánh tích hợp `refactor/ui` | Backend nền `75ec4309002cf67010aaf0d713ea3eba19fb92f6`.

## 1. Quy trình dành cho AI

Đọc AGENTS.md, gui.md, Business_UI_Contract.md v1.1, kế hoạch này, wireframe HTML và source/test thực tế trước mỗi nhiệm vụ. Tài liệu B13 chỉ tham khảo. Tận dụng GUI cũ, không bắt buộc giữ cách tổ chức code. GUI áp dụng Vibe Coding theo AGENTS.md, không cần Markdown riêng từng View.

AI chủ động code GUI, QSS, helper, adapter, CMake, script chạy và test GUI; build, test, sửa lỗi và cập nhật checklist. Không tự sửa Backend, quyền, TXT, dữ liệu thật hoặc commit/push/merge. View chỉ gọi Service; ApplicationContext quản lý Repository và load/save. Không bỏ chức năng hay test để ép build thành công. Nếu cần sửa tương thích tối thiểu ở View thuộc bước sau để build toàn target, ghi rõ và vẫn nghiệm thu nghiệp vụ ở bước tương ứng.

## 2. Tiến độ

**Tích hợp hai nhánh vào `refactor/ui` (02/12/2026):** Đã merge Kiệt `311e3a65` rồi Hoàng `4d737496`. Cấu hình CMake mới thành công; `pbl2_gui` và 10 target test được chọn build thành công. Build toàn bộ còn FAIL (exit 1) tại `tests/GUI/test_navigation.cpp` vì gọi `AuthService::isAdmin()` và `isStaff()` đã bỏ. CTest từ build mới: 9/9 test đầu PASS; `gui_booking` FAIL ở kiểm tra giới hạn ô giá, `gui_restart` FAIL khi khởi động lại tiến trình. Hồi quy 11 Service đạt **528 PASS, 0 FAIL**, mọi exit code 0. Các kết quả build lỗi ở StaffManagementView phía dưới là mốc trước tích hợp; View này đã biên dịch trong `pbl2_gui` mới. Bước 16 vẫn REVIEW/TODO theo tiêu chí nghiệm thu, chưa DONE.

Theo báo cáo nhóm, đã khôi phục 61 file B13. Bước 02 đã chốt theo yêu cầu ngày 01/12/2026; Bước 03 đã kiểm thử riêng ApplicationContext nhưng target GUI đầy đủ còn lỗi ở StaffManagementView (Bước 10). Backend đã chạy lại 11 Service: 528 PASS, 0 FAIL, mọi exit code 0; G01, G02, G03 đã tích hợp trong các View của Kiệt nhưng chưa nghiệm thu GUI đầy đủ. Tiến độ 2/16 (12,5%). Trạng thái: TODO, IN_PROGRESS, REVIEW, BLOCKED, DONE. Chỉ DONE khi đạt nghiệm thu; bước 13 gồm A/B.

| Bước | Nhiệm vụ | Phụ trách | Trạng thái |
|---|---|---|---|
| 01 | Khôi phục GUI B13 | Kiệt | DONE theo báo cáo |
| 02 | Chốt tài liệu và Contract | Kiệt | DONE |
| 03 | ApplicationContext, CMake, main | Kiệt | REVIEW: Context 20/20 PASS; GUI đầy đủ còn lỗi ở StaffManagementView |
| 04 | Auth, LoginView, MainWindow | Kiệt | REVIEW: LoginView 7/7 PASS; MainWindow biên dịch, chưa chạy nghiệm thu |
| 05 | CatalogView và thành phần chung | Kiệt | REVIEW: Catalog 13/13 PASS; GUI đầy đủ còn lỗi View khác |
| 06 | MovieManagementView | Hoàng | REVIEW: View/test đã sửa; chờ build tích hợp và kiểm tra trực quan |
| 07 | RoomManagementView | Hoàng | REVIEW: View/test đã sửa; chờ build tích hợp và kiểm tra trực quan |
| 08 | SeatMapView | Hoàng | REVIEW: View/test đã sửa; chờ build tích hợp và kiểm tra trực quan |
| 09 | ShowtimeManagementView | Hoàng | REVIEW: View/test đã sửa; chờ refresh Booking và kiểm tra trực quan |
| 10 | StaffManagementView | Hoàng | REVIEW: View/test đã sửa; chờ kiểm tra phiên khi khóa tài khoản |
| 11 | MemberManagementView | Hoàng | REVIEW: View/test đã sửa; chờ refresh điểm với Booking |
| 12 | PricingManagementView | Kiệt | REVIEW: test riêng 18/18 PASS; khóa sau lỗi ghi, GUI đầy đủ chưa build |
| 13 | Lịch sử hóa đơn và báo cáo (13A/13B) | Kiệt | 13A REVIEW: G01 GUI 16/16 PASS; 13B REVIEW: G03 GUI 16/16 PASS; chưa build/chạy ứng dụng đầy đủ |
| 14 | BookingAdapter, BookingView | Kiệt | REVIEW: test riêng 23/23 PASS; GUI đầy đủ chưa build |
| 15 | TicketCancellationView | Kiệt | REVIEW: G02 GUI 30/30 PASS; chưa test rollback lỗi và ứng dụng đầy đủ |
| 16 | Kiểm thử tích hợp | Hoàng và Kiệt | REVIEW: build sạch, CTest 13/13, Backend 528/528; còn nghiệm thu thủ công và G05 |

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

**Đồng bộ sơ đồ ghế (03/12/2026, REVIEW):** SeatMapView và BookingView dùng chung `SeatPalette.h` cho màu, kích thước 88×62, khoảng cách, bo góc, chữ và ký hiệu hàng/cột. Chú thích đã Việt hóa; ghế đôi rộng hơn trong cùng vị trí logic. SeatMapView giữ dấu `+` và thao tác thêm/sửa/xóa, không hiển thị trạng thái bán theo suất. Build toàn bộ target C++17/Qt6 và CTest **13/13 PASS, exit 0** tại `build/qt-seat-ui`; test GUI kiểm tra màu, nhãn, chú thích và CRUD hiện có. Chưa nghiệm thu trực quan trên desktop thật; Bước 08 vẫn REVIEW.

### 09 – ShowtimeManagementView
- [x] Đã refactor `ShowtimeManagementView.h/.cpp` và phần Showtime trong `tests/GUI/test_catalog.cpp`: bảng thời gian gộp, bộ lọc, số kết quả, trạng thái rỗng, thêm/xem/sửa/hủy/xóa qua ShowtimeService; chọn phim/phòng theo quyền đọc, tính `endAt` theo thời lượng bằng DateTime.
- [x] Phân biệt hủy và xóa, xác nhận riêng; không tự hủy vé/hoàn tiền. Service kiểm tra lịch, trạng thái và lịch sử Ticket/Invoice; form giữ dữ liệu khi `false` hoặc exception, refresh giữ bộ lọc/lựa chọn và hỗ trợ `refresh(movieId)`.
- [ ] Chạy test GUI tích hợp, kiểm tra trực quan và xác nhận refresh BookingView sau khi các thành phần GUI liên quan build được.
- Nghiệm thu: trùng lịch/khoảng nghỉ, ngày chiếu, suất quá giờ, lịch sử Ticket/Invoice và SOLD; refresh Booking.

**Trạng thái Bước 09: REVIEW (02/12/2026).** `ShowtimeManagementView.cpp` và `test_catalog.cpp` biên dịch thành công trong các target CMake tương ứng; `git diff --check` sạch. `tests/test_showtime_service.cpp` đạt **58 PASS, 0 FAIL**; `tests/test_showtime_repository.cpp` đạt **85 PASS, 0 FAIL**; hồi quy MovieService **41 PASS**, RoomService **43 PASS**, SeatService **43 PASS**. Tổng năm bài test **270 PASS, 0 FAIL**. Target `test_gui_navigation` và `pbl2_gui` vẫn build thất bại do API cũ trong `test_navigation.cpp`, `SalesHistoryAdapter.cpp`, `InvoiceHistoryView.cpp` và `TicketCancellationView.cpp`, ngoài phạm vi Bước 09. Chưa chạy test GUI tích hợp, kiểm tra trực quan hoặc xác nhận refresh BookingView; cần phối hợp Kiệt và chưa đánh dấu DONE. `ShowtimeRepository.md` và wireframe v8 còn mô tả ShowtimeService chưa hoàn thiện kiểm tra lịch sử/vé SOLD; ghi nhận để cập nhật riêng sau, không sửa hai tài liệu trong bước này.

**Cập nhật ShowtimeManagementView (03/12/2026, REVIEW):** SHW0001 ngày 25/11/2026 bị từ chối sửa vì đã bắt đầu trước ngày hiện tại 03/12/2026; bộ dữ liệu thử thủ công còn có Ticket tham chiếu. Test xác nhận ngay cả khi không có vé, Service vẫn từ chối sửa SHW0001 đã qua. View hiển thị Sắp chiếu/Đang chiếu/Đã kết thúc/Đã hủy theo thời gian và trạng thái, ngày giờ đầy đủ đến giây; khóa Sửa/Hủy suất khi không còn đủ điều kiện thời gian, còn Xóa xét riêng theo lịch sử Ticket/Invoice tại Service. Form thêm/sửa báo rõ đầu vào quá khứ và dùng nút Lưu thay đổi/Hủy bỏ. Build toàn bộ target C++17/Qt6 và CTest **13/13 PASS, exit 0** tại `build/qt-seat-ui`; test GUI xác nhận suất tương lai chưa có vé sửa được. Chưa mô phỏng trạng thái Đang chiếu theo đồng hồ thực hoặc nghiệm thu trực quan desktop; Bước 09 vẫn REVIEW.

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

**Kết quả Bước 12 (01/12/2026):** PricingManagementView hiển thị năm giá trị thật qua `getPricing()`, chỉ cho sửa khi có `PRICING_UPDATE` và đọc được bằng `PRICING_VIEW`; kiểm tra input trước khi gọi từng API update, dừng ở trường lỗi, báo các trường đã ghi TXT và đọc lại trạng thái Service. Test riêng **16 PASS / 0 FAIL / TOTAL 16, exit 0** với fixture tạm: quyền, giá bằng 0, ghi thành công, lỗi ghi và nạp lại từ TXT. CTest BookingService, ApplicationContext, LoginView, CatalogView, PricingView **5/5 PASS, exit 0**. `pbl2_gui` **FAIL, exit 1** do API cũ ở Bước 10, 13–15; PricingManagementView biên dịch. Chưa kiểm thử lỗi ở lần ghi thứ hai trong một lượt, ghi TXT bị cắt giữa chừng, lịch sử vé không đổi hoặc chạy GUI đầy đủ; giữ **REVIEW**.

**Cập nhật biểu mẫu giá (03/12/2026, REVIEW):** Ba ô giá chỉ nhập VND nguyên, nhóm nghìn theo locale Việt Nam, bước 1.000 đồng; hai ô ưu đãi bỏ số 0 thập phân dư nhưng giữ 6 chữ số hỗ trợ. Giá cũ có phần lẻ không bị làm tròn khi mở form hoặc lưu trường khác; thay giá cần xác nhận, dữ liệu vượt 6 chữ số bị khóa sửa. Test PricingManagementView **35 PASS, 0 FAIL** với fixture tạm; build toàn bộ target C++17/Qt6 và CTest **13/13 PASS, exit 0** tại `build/qt-seat-ui`. Chưa nghiệm thu trực quan trên desktop thật hoặc lỗi ghi TXT bị cắt giữa chừng; Bước 12 vẫn REVIEW.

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

**Cập nhật sơ đồ ghế bán vé (03/12/2026, REVIEW):** BookingView tô màu theo loại ghế và trạng thái chọn/bán/ô trống, ghế đôi rộng hơn trong cùng ô logic, hiển thị chú thích và danh sách ghế đang chọn. Chọn lại ghế sẽ bỏ chọn; Undo, bỏ chọn tất cả và đổi suất khôi phục màu. Build toàn bộ C++17/Qt6 và CTest từ `build/qt-seat-ui` đạt **13/13 PASS, exit 0**. Chưa nghiệm thu trực quan trên desktop thật; không thay đổi trạng thái hoàn thành Bước 14/16.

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
- [x] Tích hợp hai nhánh từ cùng nền vào `refactor/ui`; không ghi đè Backend G01–G03 hoặc sáu View Bước 06–11.
- [x] StaffManagementView dùng `setStaffActive()`; test điều hướng dùng Permission-only và test lịch sử dùng fixture giao dịch thật, không còn DEMO/NotImplemented trong GUI.
- [ ] Build sạch và chạy toàn bộ CTest/Backend đã đạt; còn kiểm tra script và Qt runtime trên desktop thật.
- [ ] E2E: login → tạo danh mục/suất → bán nhiều vé → hóa đơn/báo cáo → hủy → bán lại → đóng/mở → đối chiếu dữ liệu và điểm.
- [ ] Quyền mặc định/tùy chỉnh, dữ liệu rỗng, lỗi load/save giữa chừng, rollback lỗi nếu fixture hỗ trợ, chống gửi lặp; chỉ dùng fixture/thư mục tạm.
- [ ] Xác minh RAM lưu khi thoát, Pricing ghi ngay, không save RAM nghi bất nhất; không hứa crash recovery hoặc ghi đa file nguyên tử.
- [ ] Kiểm tra trực quan tất cả màn hình/dialog theo wireframe, resize, font tiếng Việt, cuộn, trạng thái lỗi; người dùng xác nhận trên máy thật nếu AI không có màn hình.
- [ ] Fixture tạm đã kiểm tra đóng/mở lại, lỗi ghi, khóa sau logout/login, closeEvent, preview hủy và refresh hóa đơn/báo cáo; chưa mô phỏng rollback hỏng và kiểm tra mọi View ghi khi khóa.
- [ ] Tổng hợp blocker và phần chưa test; không nghiệm thu toàn bộ nếu chức năng bắt buộc BLOCKED hoặc test liên quan FAIL.

**Kết quả Bước 16 từ `9d030411` (02/12/2026, REVIEW):** Cấu hình và build toàn bộ target trong `build/qt-step16-20261202` thành công, exit 0. CTest từ executable mới **13 PASS, 0 FAIL, TOTAL 13, exit 0**. Hồi quy **11/11 Service: 528 PASS, 0 FAIL**, mọi exit code 0; tám bộ Repository/interface riêng đạt **676 PASS, 0 FAIL**, mọi exit code 0 (không cộng trùng Service). `gui_booking` cũ giả định giá chỉ giữ trong RAM và ô nhập không cho 0; fixture mới kiểm tra PricingService ghi ngay và lỗi ghi khóa lưu. `gui_restart` cũ thiếu TXT giao dịch nên closeEvent chờ thông báo lỗi; fixture đã đầy đủ. `gui_navigation` đã bỏ role API cũ, kiểm tra khóa lưu/điều hướng/logout-login/closeEvent. `gui_history` dùng hóa đơn/vé thật, kiểm tra hủy, quyền OWN, báo cáo, không ghi TXT trước save và đọc lại sau save. Test danh mục đã sửa con trỏ fixture Showtime có ownership sai và đồng bộ refresh khi Service bị gọi trực tiếp. Ảnh chụp Qt `offscreen` tạo được nhưng chữ tiếng Việt thành ô vuông vì môi trường Qt không tìm thấy thư mục font; không dùng ảnh này để nghiệm thu font/độ đẹp. Chưa kiểm tra desktop thật, script chạy, toàn bộ luồng E2E trong một phiên, tài khoản đang đăng nhập bị khóa từ View Staff, hoặc rollback thất bại thực qua GUI; **Bước 16 chưa DONE, G05 PARTIAL**.

## 4. API gap và rủi ro

| Mã | Vấn đề | Xử lý |
|---|---|---|
| G01 | `InvoiceService::getInvoiceTickets(invoiceId)` theo INVOICE_VIEW_OWN/ALL | Đã tích hợp trong InvoiceHistoryView; GUI 16/16 PASS với Repository thật trong fixture tạm, Backend 50/50 PASS. Chưa kiểm tra desktop/ứng dụng đầy đủ; 13A REVIEW. |
| G02 | `previewCancellation()`/`CancellationSummary` với `TICKET_CANCEL` | Đã tích hợp trong TicketCancellationView; GUI 30/30 PASS, hủy trong RAM, đổi mã xóa xác nhận cũ và Service kiểm tra lại điều kiện, Backend 56/56 PASS. Chưa kiểm thử rollback lỗi qua View hoặc ứng dụng đầy đủ; Bước 15 REVIEW. |
| G03 | `getMovieSoldTicketCount(movieId,from,to)` với `REPORT_VIEW` | Đã tích hợp trong ReportView; GUI 16/16 PASS, Backend 62/62 PASS, hồi quy 11 Service 528/528 PASS. Chưa kiểm thử tràn int, mọi dạng liên kết sai hoặc giao diện đầy đủ; 13B REVIEW. |
| G04 | Thiếu API preflight khóa sơ đồ | LIMITATION: dùng kết quả SeatService |
| G05 | Rollback lỗi, ghi TXT không nguyên tử | PARTIAL: exception bán/hủy và lỗi ghi giá/lưu khóa `saveAll()` và trang thao tác; khóa giữ sau logout/login. Test tích hợp mới kiểm tra closeEvent từ chối đóng và TXT không đổi khi khóa. Chưa mô phỏng rollback thất bại qua GUI hoặc mọi View ghi; ghi TXT đa file chưa nguyên tử. |
| G06 | CMake/test cũ, API GUI đã bỏ | Đã giải quyết lỗi build/API cũ và DEMO trong GUI; build sạch và CTest 13/13 PASS. Còn kiểm tra script/desktop thật trong Bước 16. |
| G07 | Xóa Staff/Member, đổi điểm, quản trị quyền | OUT_OF_SCOPE |
| G08 | `BookingSummary` chỉ có tiền thực trả từng vé, tổng tiền và tổng điểm; không có giá gốc/giảm/điểm theo từng vé cho preview | LIMITATION: bảng xem lại hiển thị `—` ở ba cột này; nếu bắt buộc, cần API preview có chi tiết vé và quyền TICKET_SELL + PRICING_VIEW, không tự tính trong GUI |

Chỉ RESOLVED khi có đường tích hợp hợp lệ và test thực tế. Đề xuất API Backend kèm quyền, lý do, tác động; chờ nhóm duyệt trước khi sửa.

## 5. Báo cáo sau mỗi bước

Ghi bước/trạng thái, file thay đổi, chức năng đã làm, lệnh build/test và kết quả thực tế, kiểm tra trực quan, blocker/giới hạn, quyết định cần duyệt và bước tiếp theo. Không ghi PASS dự đoán. Nếu thiếu Qt/compiler, ghi lệnh chưa chạy và hướng dẫn người dùng chạy. Không tự chuyển bước hoặc commit/push.

Nhật ký ban đầu: bước 01 hoàn thành theo báo cáo khôi phục 61 file; bước 02 đã được chốt ngày 01/12/2026. Bước 03: sửa `ApplicationContext.h/.cpp`, `main.cpp`, `CMakeLists.txt`, `Chay-PBL2.cmd`, thêm `tests/GUI/test_application_context.cpp`; không sửa Backend. Lệnh: `cmake -S . -B build/qt-phase1 -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.11.2/mingw_64 -DBUILD_TESTING=ON`, `cmake --build build/qt-phase1 --target test_application_context test_booking_service`, `ctest --test-dir build/qt-phase1 -R '^(application_context|booking_service)$' --output-on-failure`. Cấu hình và hai test thành công như trên. `cmake --build build/qt-phase1 --target pbl2_gui -j 4 -- -k 0` exit 1: `SalesHistoryAdapter` dùng `isAdmin()` và kiểu Invoice mutable cũ (Bước 13/15), `InvoiceHistoryView` và `TicketCancellationView` dùng `isAdmin()` (Bước 13/15), `BookingView` dùng `vector<Seat*>` thay vì `vector<const Seat*>` (Bước 14), `StaffManagementView` gọi `deactivateStaff()` (Bước 10), `MainWindow` dùng `isAdmin()/isStaff()` (Bước 04). Các lỗi này không được bypass bằng sửa Backend; target GUI và GUI test chưa chạy được. Script chạy chỉ có thể thử sau khi build target GUI.
