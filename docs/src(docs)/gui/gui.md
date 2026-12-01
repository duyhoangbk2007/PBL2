# GUI – PBL2 Cinema

> Trạng thái: DRAFT – hướng dẫn triển khai GUI trên nhánh `refactor/ui`.

## 1. Mục tiêu

Refactor ứng dụng quản lý rạp chiếu phim bằng C++17 và Qt6 Widgets, tích hợp 11 Service đã refactor. Ưu tiên đúng nghiệp vụ, giao diện nhất quán, thao tác thuận tiện, chạy ổn định và bảo vệ dữ liệu.

Tận dụng mã GUI đã khôi phục từ B13; không bắt buộc giữ nguyên cách tổ chức code cũ. Không viết lại toàn bộ nếu có thể tái sử dụng an toàn.

## 2. Tài liệu và nguồn tham chiếu

Trước khi thực hiện nhiệm vụ, AI đọc:

- `AGENTS.md` và các quy tắc dự án liên quan.
- `docs/src(docs)/gui/gui.md` (file này).
- `Business_UI_Contract.md` và `KeHoachRefactorUI.md` trong cùng thư mục, khi đã được tạo.
- Wireframe HTML hiện có trong thư mục GUI docs.
- `docs/overview/business_rules.md`, `docs/overview/data_format.md`.
- Header, implementation và test Backend liên quan trực tiếp đến nhiệm vụ.

Tài liệu GUI cũ trong `docs/development/gui_reference/` chỉ để tham khảo. Không dùng API cũ thay cho API hiện tại. Nếu tài liệu mới và mã Backend mâu thuẫn, báo cáo để thống nhất; không tự sửa nghiệp vụ.

Backend nền: commit `75ec4309002cf67010aaf0d713ea3eba19fb92f6`, 11 Service, 473 test PASS theo báo cáo kiểm thử. BookingService sử dụng phiên bản Simple. Đây không phải bằng chứng GUI đã tích hợp thành công.

## 3. Kiến trúc và tổ chức mã nguồn

```text
Qt GUI / View
    |
    v
Business / Service
    |
    v
Data Access / Repository
    |
    v
TXT
```

- `src/gui/`: View, adapter, helper, ApplicationContext và tài nguyên giao diện.
- `src/gui/resources/`: QSS và tài nguyên Qt.
- `tests/GUI/`: kiểm thử GUI và fixture riêng.
- `ApplicationContext`: sở hữu Repository và Service, inject dependency, quản lý load/save và vòng đời dữ liệu. Đây là nơi được phép gọi Repository để khởi tạo và lưu dữ liệu.
- `MainWindow`: điều hướng, phiên đăng nhập, quản lý màn hình và luồng đóng ứng dụng.
- View và adapter nghiệp vụ chỉ truy cập dữ liệu qua Service; không gọi Repository, đọc/ghi TXT trực tiếp hoặc sửa Model đã truy vấn.
- Có thể tách helper, widget và adapter khi giúp giảm lặp code; tránh abstraction không cần thiết.
- Quản lý vòng đời QObject bằng cơ chế parent-child phù hợp; không giữ con trỏ Model đã hết hiệu lực. Ưu tiên giữ ID và truy vấn lại khi làm mới màn hình.

## 4. Quy tắc giao diện

- Dùng wireframe HTML hiện có làm chuẩn bố cục, điều hướng và phong cách; không chuyển ứng dụng sang web.
- Giữ thống nhất màu sắc, font, khoảng cách, nút, bảng, dialog và trạng thái chọn giữa các màn hình; tập trung style dùng chung trong QSS.
- Giao diện tiếng Việt, thông báo rõ ràng, không hiển thị thông báo kỹ thuật thô cho người dùng.
- Dùng layout Qt thay vì tọa độ cố định khi phù hợp; kiểm tra resize, cuộn, nội dung dài và độ phân giải thực tế.
- Màn hình phải có trạng thái dữ liệu rỗng, lỗi nạp, thiếu quyền và thao tác thất bại; không dùng dữ liệu giả thay thế dữ liệu thật trong bản chạy chính thức.
- Xác nhận trước thao tác xóa, hủy vé, hủy suất chiếu và thao tác có hậu quả đáng kể.
- Chặn gửi lặp khi đang thực hiện giao dịch; làm mới dữ liệu liên quan sau khi thành công.
- AI được chủ động cải thiện chi tiết UX miễn không làm sai wireframe, phạm vi chức năng và nghiệp vụ đã thống nhất.

## 5. Tích hợp Backend

- Dùng đúng constructor, chữ ký hàm, kiểu trả về và quy tắc sở hữu con trỏ của Service hiện tại.
- Service là nguồn quyết định nghiệp vụ. GUI chỉ thu thập đầu vào, kiểm tra định dạng phục vụ UX, gọi Service và hiển thị kết quả.
- Không tự sinh ID, tính giá vé, giảm giá, điểm, hoàn tiền, doanh thu hoặc kiểm tra thay cho nghiệp vụ Backend.
- Không dùng `const_cast` để vượt qua API chỉ đọc. Không gọi setter trên Model do Service trả về.
- Với API nhận con trỏ khi thêm, kiểm tra chính xác hợp đồng sở hữu của từng Service trước khi giải phóng đối tượng; tránh leak và double delete.
- Xử lý cả `false`, `nullptr`, kết quả rỗng và exception theo hợp đồng từng API; không mặc định mọi kết quả rỗng đều là lỗi.
- Nếu thiếu API, giữ chức năng ở trạng thái chưa hỗ trợ an toàn và ghi vấn đề vào kế hoạch refactor. Không tự tạo nghiệp vụ thay thế.

## 6. Đăng nhập và phân quyền

- Dùng `AuthService::hasPermission()` để quyết định hiển thị hoặc cho phép thao tác trên UI.
- Service vẫn chịu trách nhiệm kiểm tra quyền khi thực hiện nghiệp vụ.
- Không cấp quyền theo role ADMIN/STAFF, không khôi phục `isAdmin()`, `isStaff()` hoặc `requireAdmin()` đã loại bỏ.
- Role chỉ dùng cho hiển thị thông tin tài khoản hoặc nội dung không quyết định quyền.
- Khi đăng xuất hoặc phiên không còn hợp lệ, xóa trạng thái màn hình nhạy cảm và quay về đăng nhập.
- Quyền xem hóa đơn OWN/ALL, báo cáo, bán vé và hủy vé phải tuân thủ Service hiện tại; không mở rộng quyền ngầm qua adapter.

## 7. Load, save và an toàn dữ liệu

### 7.1. Khởi tạo

ApplicationContext quản lý các Repository và Service dùng chung. Khởi tạo Repository trước Service; nạp theo dependency thực tế. Thứ tự nền: User và RolePermission; Pricing và Member; Movie, Room, Seat, Showtime; Invoice trước Ticket.

Lỗi nạp dữ liệu đăng nhập phải chặn đăng nhập. Với nhóm dữ liệu khác, khóa các chức năng phụ thuộc bị lỗi; không coi dữ liệu chưa nạp là danh sách rỗng hợp lệ. Không tự tạo dữ liệu mặc định hoặc ghi đè file lỗi.

### 7.2. Lưu dữ liệu

- BookingService Simple chỉ tạo/hủy giao dịch và cập nhật điểm trong RAM, không tự lưu TXT và không có `storageFailed`.
- Các Service quản lý danh mục có cơ chế save riêng; luồng ứng dụng phải thống nhất việc lưu khi thoát theo quy tắc hiện hành.
- PricingService ghi cấu hình ngay khi cập nhật thành công; không giả định mọi Service đều có cùng cơ chế lưu.
- ApplicationContext chịu trách nhiệm điều phối lưu khi thoát. Rà soát `saveAll()` để kiểm tra dữ liệu đã nạp, thứ tự lưu và kết quả từng bước; Invoice trước Ticket, các dữ liệu được tham chiếu trước dữ liệu tham chiếu.
- Không thông báo đã lưu TXT khi giao dịch mới chỉ thành công trong RAM.
- Khi lưu thất bại, không tự đóng ứng dụng như thể đã lưu thành công; thông báo file lỗi và các bước đã ghi. Không tuyên bố rollback hoặc lưu nguyên tử nếu chưa có cơ chế đó.
- Không tự động ghi lại dữ liệu có nguy cơ bất nhất sau rollback thất bại. Chặn thao tác liên quan, báo lỗi và yêu cầu xử lý an toàn.
- Lưu khi thoát không bảo đảm phục hồi sau mất điện hoặc đóng bất thường; không che giấu giới hạn này.

## 8. Xử lý lỗi và trạng thái UI

- Bắt exception tại ranh giới xử lý sự kiện GUI phù hợp để tránh ứng dụng thoát bất ngờ.
- Thông báo đúng kết quả thực tế: thành công trong RAM, đã lưu file, bị từ chối, lỗi dữ liệu hoặc lỗi lưu.
- Không nuốt exception, không báo thành công giả, không tự thử lại giao dịch có thể đã thay đổi dữ liệu.
- Sau thao tác thất bại, làm mới trạng thái khi cần; nếu không xác định được tính nhất quán dữ liệu, khóa thao tác liên quan thay vì tiếp tục như bình thường.
- Không ghi mật khẩu hoặc dữ liệu nhạy cảm vào log/thông báo lỗi.

## 9. Phạm vi tự chủ của AI

AI được chủ động sửa code trong `src/gui/`, tài nguyên GUI, CMake, script chạy Qt và test GUI trong phạm vi nhiệm vụ; được tách/gộp helper, chỉnh layout, signal/slot, xử lý lỗi và sửa lỗi build GUI.

Không tự ý:

- Sửa Model, Repository, Service, Utils hoặc test Backend để ép GUI chạy.
- Đổi API, nghiệp vụ, phân quyền, định dạng TXT hoặc dữ liệu thật.
- Thêm dependency ngoài Qt/C++ hiện có nếu chưa thống nhất.
- Xóa chức năng hợp lệ chỉ để build/test thành công.
- Commit, push, merge hoặc thao tác Git phá hủy dữ liệu khi chưa được yêu cầu.

Nếu gặp blocker Backend, báo rõ API, file, nguyên nhân và đề xuất xử lý. Có thể tiếp tục phần GUI độc lập nếu an toàn.

## 10. Quy trình triển khai và kiểm thử

Không cần Markdown riêng cho từng class hoặc giải thích từng dòng code GUI.

1. Đọc tài liệu và mã liên quan; xác định phạm vi nhiệm vụ trong `KeHoachRefactorUI.md`.
2. Triển khai và tự rà soát code GUI.
3. Build C++17/Qt6 bằng cấu hình dự án; cập nhật CMake theo file thực tế, không tham chiếu test đã mất hoặc vô hiệu hóa test hợp lệ để che lỗi.
4. Chạy test GUI liên quan và hồi quy các phần đã hoàn thành; sử dụng fixture/thư mục tạm, không sửa dữ liệu thật.
5. Kiểm tra trực quan ứng dụng khi môi trường hỗ trợ; nếu không, ghi rõ cần người dùng kiểm tra thủ công.
6. Cập nhật checklist, kết quả và blocker trong `KeHoachRefactorUI.md`; báo cáo danh sách file thay đổi. Chờ yêu cầu trước khi commit/push.

### Tiêu chí nghiệm thu

- Build thành công, mở ứng dụng và điều hướng ổn định.
- Giao diện bám wireframe, không lỗi bố cục nghiêm trọng.
- API và phân quyền đúng; không vượt qua tầng Service.
- Thao tác hợp lệ thành công; thao tác sai hoặc thiếu quyền bị từ chối an toàn.
- Kiểm thử bán/hủy vé, hóa đơn, báo cáo và các màn hình quản lý theo phạm vi.
- Kiểm thử lưu khi thoát, lỗi ghi file, khởi động lại và tính nhất quán giao dịch bằng dữ liệu tạm.
- Chạy hồi quy Backend và GUI trước khi nghiệm thu toàn ứng dụng.
- Báo cáo số test PASS/FAIL, exit code, phần chưa kiểm thử và giới hạn thực tế. Không đánh dấu hoàn thành chỉ vì code đã viết hoặc build thành công.
