# Công việc của Kiệt — giai đoạn refactor

## Tiến độ Data Access

Hoàng và Kiệt làm Backend song song trên nhánh riêng từ mốc chung `5d663e3`. Kiệt chuyển trọng tâm sang các Service đã tồn tại; Hoàng tiếp tục Data Access. Tránh chỉnh sửa chồng chéo và thống nhất trước khi đổi API chung.

- [x] Phối hợp CHỐT MARKDOWN và xây dựng `IRepository<T>`.
- [x] Cập nhật tài liệu dùng chung `Repository.md` theo code hiện tại; kết quả `test_irepository.cpp` xác nhận gián tiếp `Repository<Movie>`, chưa xác nhận các Model khác.
- [x] Triển khai DIP cho `RoomRepository` theo `IRepository<Room>`; Hoàng đã rà soát, chuẩn hóa tài liệu và kiểm thử lại `tests/test_room_repository.cpp` ngày 25/11/2026: 72 PASS, 0 FAIL.
- [x] `UserRepository` thuộc phạm vi phụ trách đã CHỐT MARKDOWN và triển khai DIP theo `IRepository<User>`; bỏ hai `unordered_map`, dùng `Repository<User>` làm lưu trữ duy nhất và chuẩn hóa validation. `tests/test_user_repository.cpp` ngày 25/11/2026 đạt 69 PASS, 0 FAIL.
- [x] `MemberRepository` thuộc phạm vi phụ trách đã CHỐT MARKDOWN, triển khai DIP theo `IRepository<Member>`, bỏ `membersById`, giữ `membersByPhone` và dùng `Validator::isValidPhone()`. Mã nguồn, tài liệu và `tests/test_member_repository.cpp` đã được chuẩn hóa, kiểm thử ngày 25/11/2026 đạt 204 PASS, 0 FAIL; liên kết Invoice chưa kiểm thử.
- [x] Ghi nhận dependency dùng chung `ShowtimeRepository` (Hoàng phụ trách) đã CHỐT MARKDOWN, triển khai DIP và kiểm thử `tests/test_showtime_repository.cpp` ngày 26/11/2026: Passed 85, Failed 0, Total 85. Kết quả chỉ xác nhận phạm vi Repository; bảo vệ lịch sử Ticket/Invoice đã được kiểm thử riêng tại ShowtimeService bằng fake Repository.
- [ ] Đối chiếu các Repository còn lại với kế hoạch sau khi hoàn tất nhóm Service ưu tiên; không mở thêm Repository trong giai đoạn song song hiện tại.

- [x] `SeatRepository` đã CHỐT MARKDOWN, triển khai DIP; `tests/test_seat_repository.cpp` ngày 26/11/2026 đạt Passed 81, Failed 0, Total 81 trong phạm vi bài test.
- [ ] Kiểm thử nhánh lỗi nội bộ/rollback và hồi quy liên quan của SeatRepository; SeatService đã kiểm tra lịch sử Ticket trước khi xóa ghế trong phạm vi test riêng.

Mẫu chuẩn đã hoàn thành: `MovieRepository.h/.cpp` và `MovieRepository.md` đã CHỐT MARKDOWN, refactor DIP và validation, kiểm thử qua `tests/test_irepository.cpp` ngày 24/11/2026 (81 PASS, 0 FAIL). Kiệt áp dụng mẫu theo `AGENTS.md` và điều chỉnh logic cho từng Model; RoomRepository, SeatRepository, UserRepository và MemberRepository đã được xác nhận trong phạm vi bài test riêng, các Repository khác của Kiệt chưa được xác nhận.

## Tiến độ Business Service

- [ ] Tiếp tục rà soát dependency thực tế của từng Service còn lại trước khi thiết kế.
- [x] `MovieService` đã CHỐT MARKDOWN, refactor DIP qua `IRepository<Movie>&`, DI qua constructor và Permission-only; giữ nguyên 12 hàm public. `.h/.cpp` khớp `MovieService.md` 100%. `tests/test_movie_service.cpp` ngày 26/11/2026 biên dịch C++17 và chạy đạt Passed: 41, Failed: 0, Total: 41; hoàn thành trong phạm vi đã kiểm thử.
- [x] `RoomService` đã CHỐT MARKDOWN, refactor DIP qua `IRepository<Room>&`, DI qua constructor và Permission-only; có 9 hàm public gồm `setRoomActive()`. `Room::getShowtimeAt()` đã bổ sung và ghi trong `models.md`; `.h/.cpp` của Service khớp `RoomService.md` 100%. `tests/test_room_service.cpp` ngày 27/11/2026 biên dịch C++17 và chạy đạt Passed: 43, Failed: 0, Total: 43; hoàn thành trong phạm vi đã kiểm thử.
- [x] `AuthService` đã CHỐT MARKDOWN và hoàn thành trong phạm vi kiểm thử: DIP qua `IRepository<User>&`, DI qua constructor, Permission-only; giữ `RolePermissionRepository&` đặc thù. Có 7 hàm public, 2 helper private, bỏ `isAdmin()`, `isStaff()`, `requireAdmin()`; `.h/.cpp` khớp `AuthService.md` 100%. Biên dịch C++17 ngày 27/11/2026 và chạy `tests/test_auth_service.cpp` đạt Passed: 31, Failed: 0, Total: 31; hồi quy MovieService 41/41 PASS, RoomService 43/43 PASS.
- [x] `StaffService` đã CHỐT MARKDOWN và hoàn thành trong phạm vi kiểm thử: DIP qua `IRepository<User>&`, DI, Permission-only; 9 hàm public, không có helper private. `setStaffActive()` thay `deactivateStaff()` và dùng `STAFF_DEACTIVATE` cho cả bật/tắt. `.h/.cpp` khớp `StaffService.md` 100%; biên dịch C++17 và chạy ngày 27/11/2026: StaffService 32/32 PASS, AuthService 31/31 PASS, MovieService 41/41 PASS, RoomService 43/43 PASS.
- [x] `MemberService` đã CHỐT MARKDOWN và hoàn thành trong phạm vi kiểm thử: DIP qua `IRepository<Member>&`, DI, Permission-only; giữ 8 hàm public, không có hàm private. Tìm phone qua `getAt()`, giữ nghiệp vụ thành viên/điểm; `.h/.cpp` khớp `MemberService.md` 100%. Biên dịch C++17 và chạy ngày 27/11/2026: MemberService 45/45 PASS, StaffService 32/32 PASS, AuthService 31/31 PASS, MovieService 41/41 PASS, RoomService 43/43 PASS. Đã kiểm thử rollback khi load phone trùng và load lại sau khi sửa TXT.
- [x] `PricingService` đã CHỐT MARKDOWN và hoàn thành trong phạm vi kiểm thử: giữ `PricingRepository&` là ngoại lệ DIP qua DI, Permission-only với `PRICING_VIEW`/`PRICING_UPDATE`; 8 hàm public, không có hàm private. Bỏ validation trùng ở update, dùng `numeric_limits<int>::max()` và hạn chế tràn trung gian; giữ nghiệp vụ, schema TXT và ghi file trước RAM. `.h/.cpp` khớp `PricingService.md` 100%; biên dịch C++17 ngày 28/11/2026: PricingService 67/67, MemberService 45/45, StaffService 32/32, AuthService 31/31, MovieService 41/41, RoomService 43/43 PASS; tổng 259 PASS, 0 FAIL.
- [x] `SeatService` đã CHỐT MARKDOWN và hoàn thành trong phạm vi kiểm thử: DIP qua `IRepository<Seat>&`, `IRepository<Showtime>&`, `IRepository<Ticket>&`, DI và Permission-only; 8 hàm public, bảo vệ sơ đồ phòng và lịch sử Ticket. `.h/.cpp` khớp `SeatService.md` 100%; biên dịch C++17 ngày 29/11/2026, SeatService 43/43 PASS và hồi quy bảy Service 302/302 PASS.
- [x] `ShowtimeService` đã CHỐT MARKDOWN và hoàn thành trong phạm vi kiểm thử: DIP qua `IRepository<Showtime>&`, `IRepository<Movie>&`, `IRepository<Ticket>&`, `IRepository<Invoice>&`, DI và Permission-only; 5 thuộc tính, 4 hàm private, 9 hàm public. Thêm/sửa/hủy/xóa suất và bảo vệ lịch sử Ticket/Invoice; `.h/.cpp` khớp `ShowtimeService.md` 100%. Biên dịch C++17 ngày 29/11/2026, ShowtimeService 58/58 PASS, hồi quy tám Service 360/360 PASS, tất cả exit code 0. Đã hoàn thành 8/11 Service trong phạm vi đã kiểm thử.
- [x] `InvoiceService` đã CHỐT MARKDOWN và hoàn thành trong phạm vi kiểm thử: DIP qua `IRepository<Invoice>&` và `IRepository<Ticket>&`, DI, Permission-only với `INVOICE_VIEW_OWN`/`INVOICE_VIEW_ALL` không xét role cứng; 3 thuộc tính, 6 hàm private, 5 hàm public, 1 hàm tự do. Thay `getByInvoice()` bằng duyệt `IRepository<Ticket>`; API truy vấn trả con trỏ const, giữ nghiệp vụ, công thức tiền và ngưỡng sai số. `.h/.cpp` khớp Markdown 100%. Biên dịch C++17 ngày 29/11/2026: InvoiceService 34/34 PASS, hồi quy chín Service 394/394 PASS, tất cả exit code 0. Đã hoàn thành 9/11 Service trong phạm vi đã kiểm thử.
- [x] `ReportService` đã CHỐT MARKDOWN và hoàn thành trong phạm vi kiểm thử: DIP qua bốn `IRepository<T>&`, DI và Permission-only với `REPORT_VIEW`, bỏ yêu cầu ADMIN; 5 thuộc tính, 5 hàm private, 7 hàm public, 1 hàm tự do. Đối chiếu Invoice–Ticket hai chiều, tổng tiền và dữ liệu lỗi ngoài kỳ; `.h/.cpp` khớp Markdown 100%. Biên dịch C++17 ngày 30/11/2026: ReportService 46/46 PASS, hồi quy chín Service 394/394 PASS; tổng 10 Service 440/440 PASS, tất cả exit code 0. Đã hoàn thành 10/11 Service trong phạm vi kiểm thử.
- [x] `BookingService` Simple đã tích hợp từ commit `6bc15d2` của Hoàng; tài liệu Simple đã CHỐT MARKDOWN và là phiên bản chính thức. Ngày 01/12/2026 biên dịch C++17, BookingService 33/33 PASS, hồi quy mười Service 440/440 PASS; tổng 11 Service 473 PASS, 0 FAIL, mọi exit code 0. Hoàn thành trong phạm vi đã kiểm thử.
- [ ] Với từng Service, thực hiện rà soát → thiết kế → CHỐT MARKDOWN → code → test → cập nhật tiến độ; kiểm tra DIP, Permission-only, quy tắc nghiệp vụ và quy ước code trong `AGENTS.md`.

Kiệt chỉ refactor Service đã tồn tại trong giai đoạn này, không triển khai Service mới. Các phần còn phụ thuộc Repository chưa sẵn sàng được thực hiện sau và chỉ đánh dấu hoàn thành khi có kết quả kiểm thử thực tế.

`MovieService.md` là mẫu chuẩn về cấu trúc, DIP/DI, Permission-only và cách trình bày cho các Service tiếp theo; không sao chép logic nghiệp vụ. Giới hạn kết quả hiện tại: chưa kiểm thử Repository giả lập, nhánh ngoại lệ nội bộ của add, lỗi ghi file, hồi quy GUI/caller và tích hợp load Showtime thực tế.

Giới hạn kết quả RoomService: chưa kiểm thử `startAt` bằng đúng thời điểm hiện tại, lỗi ghi file, tích hợp nạp Showtime thực tế và hồi quy GUI/caller.

Giới hạn kết quả AuthService: chưa kiểm thử tái sử dụng User ID, mọi dạng TXT quyền sai định dạng và hồi quy GUI/toàn ứng dụng. BookingService và các Service còn dùng API AuthService cũ sẽ được xử lý khi đến lượt refactor; ReportService đã chuyển sang Permission-only.

Giới hạn kết quả StaffService: chưa kiểm thử lỗi ghi TXT và tích hợp nạp Invoice từ Repository thực. `tests/legacy_test/test_staff_service.cpp` còn sáu lời gọi `deactivateStaff()`; sẽ xử lý khi cập nhật test legacy, không sửa test để ép PASS.

Giới hạn kết quả MemberService: chưa kiểm thử trực tiếp lỗi ghi TXT và chưa dùng công cụ dò rò rỉ bộ nhớ.

Giới hạn kết quả PricingService: đã kiểm thử lỗi ghi TXT khiến update trả false và RAM giữ nguyên; chưa kiểm chứng tính nguyên tử TXT khi lỗi ghi giữa chừng và tích hợp BookingService.

Giới hạn kết quả SeatService: chưa kiểm thử nạp lịch sử vé qua TicketRepository thực, ranh giới suất bắt đầu đúng thời điểm hiện tại, lỗi ghi TXT và rò rỉ bộ nhớ bằng công cụ chuyên dụng.

Giới hạn kết quả ShowtimeService: chưa kiểm thử lịch sử qua TicketRepository/InvoiceRepository thực, lỗi ghi TXT, ranh giới đúng giây bắt đầu suất và rò rỉ bộ nhớ bằng công cụ chuyên dụng. Các helper có thể trả kết quả sớm, không phải bộ kiểm tra toàn bộ tính toàn vẹn dữ liệu.

Giới hạn kết quả InvoiceService: chưa tích hợp InvoiceRepository/TicketRepository thực, chưa tạo được liên kết sai mã suất qua API Model và chưa kiểm tra chính xác tại hai ngưỡng sai số.


Giới hạn kết quả ReportService: chưa tích hợp Invoice/Ticket/Showtime/Movie Repository thật, chưa tạo liên kết Ticket trùng qua API Model; fake Repository chứa trùng con trỏ Ticket nằm ngoài giả định ID duy nhất của Repository thực. Chưa kiểm chứng tràn `double`, tràn `int` hoặc chính xác tại hai ngưỡng sai số.

Giới hạn kết quả BookingService Simple: đã kiểm tra bán/hủy vé với Repository thật, Permission, tính tiền, điểm, rollback RAM khi Ticket thứ hai trả `false`, và không tự ghi TXT. Chưa kiểm tra các nhánh Repository ném exception, rollback thất bại, tràn số, ranh giới thời gian, lưu khi thoát, load lại và phục hồi sau đóng ứng dụng bất thường. `BookingService_Simple.md` là tài liệu code chính thức; `BookingService.md` cũ được giữ để tham chiếu.
