# AGENTS.md — Quy chuẩn phát triển PBL2

Áp dụng cho Hoàng, Kiệt và Codex khi thiết kế, viết code, kiểm thử và cập nhật tài liệu. Các quy định dưới đây là kiến trúc và quy trình mục tiêu; không mặc định code cũ đã tuân thủ.

## 1. Nguồn đối chiếu và phạm vi

- Đọc yêu cầu, code, test và tài liệu liên quan trước khi thực hiện.
- Đọc và tuân thủ `docs/architecture/validation_rules.md` trước khi viết hoặc refactor code.
- Đối chiếu `README.md`, `docs/overview/business_rules.md` và `docs/overview/data_format.md`.
- Phân biệt code hiện tại với thiết kế dự kiến. Không tự ý thay đổi API, schema, quy tắc nghiệp vụ hoặc cấu trúc thư mục.
- Khi có mâu thuẫn, báo cáo và thống nhất trước khi sửa.
- Chỉ thay đổi những file thuộc phạm vi yêu cầu.
- Ưu tiên C++17 đơn giản, dễ đọc; tránh thêm lớp, thư viện hoặc kỹ thuật phức tạp không cần thiết.

## 2. Kiến trúc và trách nhiệm

- **Models:** Quản lý thuộc tính, trạng thái và quan hệ đối tượng; không đọc/ghi file hoặc phân quyền.
- **Data Structures:** Chứa cấu trúc dữ liệu tự cài đặt, đặc biệt `DoublyLinkedList<T>`.
- **Utils:** Cung cấp các tiện ích dùng chung như Validator, FileIO, IdGenerator và DateTime.
- **Data Access:** Thực hiện CRUD, load/save, kiểm tra dữ liệu cơ bản, liên kết đối tượng và bảo đảm tính toàn vẹn dữ liệu.
- **Business:** Service kiểm tra Permission, xử lý nghiệp vụ và điều phối Repository.
- **GUI:** Hiển thị, tiếp nhận thao tác và gọi Service; không trực tiếp xử lý nghiệp vụ hoặc đọc/ghi TXT.
- **Tests:** Kiểm thử các thành phần và chức năng hệ thống.

**Nguyên tắc bắt buộc:**

- **DIP:** Chỉ sử dụng một interface chung `IRepository<T>`. Concrete Repository triển khai interface này và tiếp tục sử dụng `Repository<T>` để quản lý dữ liệu. Service phụ thuộc `IRepository<T>` thông qua Dependency Injection, không phụ thuộc trực tiếp Concrete Repository.
- **Ngoại lệ Pricing:** `PricingRepository` quản lý một cấu hình không có ID, không phù hợp CRUD của `IRepository<T>`. `PricingService` giữ `PricingRepository&` qua constructor; không tạo interface mới hoặc ép cấu hình này vào `IRepository<Pricing>`.
- **RBAC:** Kiểm tra quyền bằng `AuthService::hasPermission()` hoặc `requirePermission()` với mã Permission tương ứng. Không dùng `requireAdmin()`, `isAdmin()`, `isStaff()` hoặc kiểm tra role cứng để cấp quyền. `requireLogin()` không thay thế kiểm tra Permission. Không tự ý nuốt exception hoặc thay đổi hợp đồng trả lỗi.
- **Phân chia trách nhiệm:** Service xử lý nghiệp vụ; Repository quản lý dữ liệu và tính toàn vẹn; Model quản lý trạng thái và quan hệ; GUI chỉ tương tác với Service.

Các thành phần chưa tuân thủ sẽ được refactor theo kế hoạch, không tự ý sửa ngoài phạm vi công việc.

**Mẫu chuẩn cho Concrete Repository (áp dụng cho Hoàng và Kiệt):** Dùng `MovieRepository.h`, `MovieRepository.cpp` và `MovieRepository.md` làm mẫu về cấu trúc, thứ tự hàm, cách viết code, validation, lỗi, bộ nhớ và bố cục tài liệu. Điều chỉnh logic theo Model, không sao chép máy móc. Thực hiện: Rà soát → Thiết kế Markdown → CHỐT MARKDOWN → Code → Test → Cập nhật tài liệu.

## 3. Quy trình phát triển Backend và GUI

### 3.1. Backend: Markdown-first bắt buộc

Áp dụng cho cả Hoàng, Kiệt và Codex khi tạo hoặc sửa lớp/hàm C++ trong Backend; không áp dụng cho `src/gui/` và `tests/GUI/`.

1. **Phân tích:** Đọc code, yêu cầu, test và tài liệu liên quan.
2. **Thiết kế:** Xác định thuộc tính, API, constructor/destructor, các hàm, dependency, Permission, xử lý lỗi và quan hệ dữ liệu.
3. **Viết Markdown:** Ghi đầy đủ code `.h` và `.cpp` dự kiến vào Markdown trước khi sửa mã nguồn. Template được định nghĩa trong header.
4. **Giải thích:** Mỗi hàm, kể cả constructor, destructor và helper/private, phải có:
   - **Tổng quan:** Mục đích, tham số, giá trị trả về và điều kiện quan trọng.
   - **Luồng hoạt động chi tiết:** Sơ đồ ASCII thể hiện đúng thứ tự và các nhánh xử lý.
   - **Giải thích chi tiết từng đoạn code:** Giải thích đầy đủ các đoạn code liên tiếp, biến, cú pháp C++, điều kiện, con trỏ, exception, rollback và thay đổi trạng thái khi liên quan. Không bỏ sót dòng code hoặc lặp lại nguyên hàm.
5. **Review:** Chỉnh sửa code trong Markdown đến khi nhóm xác nhận **CHỐT MARKDOWN**.
6. **Triển khai:** Sao chép code từ Markdown sang `.h/.cpp` giống **100%**, không tự ý thay đổi.
7. **Kiểm thử:** Biên dịch, chạy test và đối chiếu code với Markdown.
8. **Xử lý lỗi:** Nếu phát hiện lỗi, sửa và chốt lại Markdown trước khi cập nhật code.

**Quy định tài liệu:**

- Markdown thiết kế trước triển khai đặt trong `docs/architecture/` hoặc `docs/development/` tùy nội dung.
- `docs/src/` ghi nhận code đã triển khai và kiểm thử thành công.
- Phân biệt rõ trạng thái: dự kiến, đã chốt, đã triển khai và kiểm thử.
- Không đánh dấu hoàn thành khi chưa có kết quả kiểm thử thực tế.

### 3.2. GUI: Vibe Coding

- Áp dụng cho `src/gui/` và `tests/GUI/`; không yêu cầu viết Markdown thiết kế từng lớp, từng hàm trước khi code.
- Nguồn hướng dẫn chính thức là `docs/src(docs)/gui/`: `gui.md`, `Business_UI_Contract.md`, `KeHoachRefactorUI.md` và wireframe HTML. Tài liệu GUI cũ chỉ dùng để tham khảo.
- Chủ động triển khai, tổ chức code GUI, build, test và sửa lỗi theo từng bước trong `KeHoachRefactorUI.md`; cập nhật tiến độ trong file này sau mỗi bước.
- Bảo đảm giao diện đẹp, đồng bộ, đúng nghiệp vụ và hoạt động ổn định. Không tự ý sửa Backend, public API, Permission hoặc định dạng TXT; nếu Backend thiếu API hoặc có lỗi, báo cáo thay vì tự sửa hay bypass.

## 4. Quy chuẩn tài liệu

- `docs/architecture/`: Kiến trúc, sơ đồ và quyết định thiết kế.
- `docs/overview/`: Tổng quan, quy tắc nghiệp vụ và định dạng dữ liệu.
- `docs/development/`: Kế hoạch, phân công, tiến độ, nhiệm vụ và Markdown thiết kế.
- `docs/src/`: Tài liệu code Backend chi tiết theo module, cập nhật sau khi code được kiểm thử thành công.
- `docs/src(docs)/gui/`: Tài liệu chính thức và tiến độ refactor GUI theo mục 3.2.

**Yêu cầu tài liệu chi tiết Backend:**

- Mỗi file có tiêu đề, bố cục rõ ràng và liên kết chính xác.
- Không lặp nội dung hoặc tạo nhiều phiên bản code chuẩn khác nhau.
- Tài liệu chi tiết phải bao phủ mọi hàm đã triển khai, kể cả private/helper và template.
- Code trong tài liệu phải khớp 100% với mã nguồn tương ứng.
- Không mô tả chức năng chưa triển khai như đã hoàn thành.
- Khi cập nhật tài liệu cũ, giữ nội dung còn đúng và chỉnh sửa tại chỗ.

## 5. Quy ước C++ và API

- Sử dụng C++17, ưu tiên cách viết đơn giản, dễ hiểu.
- Tên lớp và file: `PascalCase`; tên hàm và biến: `camelCase`.
- Getter: `getXxx()`; hàm kiểm tra boolean: `isXxx()`.
- Service ưu tiên `addXxx()`, `updateXxx()`, `removeXxx()`, `findXxxById()`, `getXxxAt()`, `getXxxCount()`.
- Repository ưu tiên `load()`, `save()`, `add()`, `update()`, `removeById()`, `findById()`, `getAt()`, `count()`, `isLoaded()` khi phù hợp.
- Khai báo hàm trong `.h`, định nghĩa trong `.cpp`; template định nghĩa trong header.
- Ưu tiên `const string&` cho chuỗi đầu vào, `const T&` khi phù hợp; hạn chế cấp quyền sửa Model trực tiếp từ Service.
- Kiểm tra `nullptr` trước khi truy cập con trỏ.
- Sử dụng ngoặc nhọn cho `if`, `for`, `while`; thụt lề 4 dấu cách.
- Comment ngắn gọn, giải thích mục đích hoặc lý do xử lý.
- File `.h`: không dùng `using namespace std;`; viết đầy đủ `std::` cho thành phần thư viện chuẩn và khai báo trực tiếp các `#include` cần thiết, không phụ thuộc vào namespace hoặc include truyền tiếp từ header khác.
- File `.cpp`: nếu cần, đặt `using namespace std;` sau toàn bộ các dòng `#include`; không dùng tiền tố `std::` dư thừa khi đã có chỉ thị này.
- Tái sử dụng Validator, `Repository<T>` và các tiện ích hiện có; không viết lại chức năng trùng lặp.
- Không tự ý thêm hoặc thay đổi public API, quy tắc xóa/sửa, định dạng dữ liệu hay ID.

## 6. Dữ liệu, con trỏ và tính toàn vẹn

**Định dạng dữ liệu**

- Lưu trữ bằng TXT UTF-8, theo schema của từng file.
- Kiểm tra số trường, kiểu dữ liệu, boolean `0/1` và enum hợp lệ khi parse.
- Dữ liệu sai phải được xử lý rõ ràng; không âm thầm bỏ qua hoặc ghi đè dữ liệu lỗi.
- Tuân thủ quy tắc ID hiện hành; không tự ý thay đổi số chữ số, khóa hoặc thêm `#schema=1`.

**Quản lý con trỏ**

- Repository sở hữu đối tượng `T*` sau khi thêm thành công và chịu trách nhiệm giải phóng khi thích hợp.
- Nếu `add()` thất bại, caller vẫn chịu trách nhiệm giải phóng con trỏ.
- Các con trỏ liên kết không mặc định đồng nghĩa với quyền sở hữu.
- Trước khi xóa, clear hoặc reload, phải bảo đảm không tạo con trỏ treo.

**Tính toàn vẹn dữ liệu**

- Link/unlink phải nhất quán hai chiều, không trùng hoặc liên kết sai.
- Khi thao tác thất bại, phải xử lý rollback phù hợp.
- Load các Repository theo đúng thứ tự phụ thuộc; xử lý rõ tham chiếu bị thiếu.
- Không tự động reload hoặc save nếu hợp đồng hiện tại không yêu cầu.
- Kiểm tra kết quả đọc/ghi file; không coi nhiều lần ghi TXT là transaction nguyên tử.
- Không giả định mọi đối tượng đều có một ID đơn duy nhất; các khóa ghép phải được thiết kế và thống nhất.
- Bảo vệ dữ liệu đã được tham chiếu và lịch sử giao dịch theo quy tắc nghiệp vụ.
- Nếu chưa bảo đảm được một ràng buộc, phải ghi rõ thay vì tự nhận đã hoàn thành.

## 7. Biên dịch, kiểm thử và bàn giao

- Mỗi file test có `main()` riêng; chỉ biên dịch một file test tại một thời điểm.
- Khi biên dịch test, lấy toàn bộ `.cpp` trong `src/`, trừ `main.cpp` và các file không phù hợp với cấu hình test.

Ví dụ trong Git Bash:

```bash
g++ -std=c++17 -I src tests/test_room_service.cpp $(find src -name "*.cpp" ! -name "main.cpp") -o test_room_service.exe

./test_room_service.exe
```

**Yêu cầu kiểm thử:**

- Kiểm tra trường hợp hợp lệ, không hợp lệ và các trường hợp biên.
- Kiểm tra dữ liệu trùng, chưa load, `nullptr`, exception và rollback khi liên quan.
- Kiểm tra Permission được cấp, bị từ chối và trạng thái chưa đăng nhập.
- Kiểm tra load/save, link/unlink và tính toàn vẹn dữ liệu.
- Dùng dữ liệu test riêng, không ghi đè dữ liệu thật.
- Không xóa hoặc sửa test chỉ để tạo kết quả PASS.
- Ghi nhận kết quả chạy thực tế và những phần chưa kiểm chứng.

Với Backend, chỉ bàn giao khi code khớp Markdown đã chốt, biên dịch thành công, test liên quan đạt yêu cầu và tài liệu được cập nhật. Với GUI, thực hiện build, test và ghi kết quả theo từng bước của `KeHoachRefactorUI.md`.

## 8. Git và cộng tác Hoàng–Kiệt–Codex

- Hoàng, Kiệt và Codex tuân thủ Markdown-first khi làm Backend; GUI theo mục 3.2.
- Làm việc trên nhánh riêng, không trực tiếp sửa `main` khi chưa thống nhất.
- Đồng bộ code mới nhất trước khi bắt đầu công việc.
- Chỉ sửa module và file thuộc phạm vi được giao.
- Trước khi thay đổi API, interface, schema, Permission hoặc quan hệ Model, phải thống nhất với người còn lại.
- Tạo Pull Request sau khi hoàn thành công việc.
- PR cần nêu nội dung thay đổi, tài liệu tương ứng với quy trình Backend hoặc GUI, kết quả test và vấn đề còn tồn tại.
- Người còn lại review code, tài liệu và khả năng tương thích trước khi merge.
- Kiểm tra xung đột, biên dịch và chạy test liên quan trước khi merge vào `main`.
- Codex không tự ý commit, push, merge hoặc sửa ngoài phạm vi khi chưa được yêu cầu.

## Quy tắc kiểm tra dữ liệu

- Repository chung kiểm tra các điều kiện lưu trữ chung.
- Concrete Repository kiểm tra tính hợp lệ và toàn vẹn dữ liệu của từng Model.
- Business Service kiểm tra phân quyền và điều kiện nghiệp vụ.
- Không kiểm tra lặp lại điều kiện mà tầng dưới đã bảo đảm, trừ khi cần thiết để xử lý an toàn tại tầng hiện tại.
- Không loại bỏ các kiểm tra cần thiết cho liên kết đối tượng và rollback.

Tuân thủ quy định chi tiết tại `docs/architecture/validation_rules.md`.
