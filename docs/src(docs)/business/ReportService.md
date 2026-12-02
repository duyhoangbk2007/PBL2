# ReportService

> Trạng thái: G03 đã CHỐT MARKDOWN, triển khai khớp mã nguồn và kiểm thử trong phạm vi bài test hiện có ngày 02/12/2026; ReportView chưa tích hợp API mới.

## 1. Tổng quan

ReportService thuộc Business Logic, thống kê dữ liệu đã nạp, không CRUD, không ghi TXT. G03 đã triển khai để đếm vé còn SOLD theo từng phim trong kỳ lập hóa đơn. Cơ sở: commit `893689f` nhánh `refactor/Kiet`, `business_rules.md` mục 1 và 6, thiết kế đã thống nhất. Ưu tiên code đơn giản, không map/unordered_map.

File liên quan: `src/business/ReportService.h`, `src/business/ReportService.cpp`, IRepository, Invoice, Ticket, Movie, Showtime, AuthService, DateTime, Validator.

## 2. Kiến trúc

```text
GUI --> ReportService --> AuthService
              +--> IRepository<Invoice>
              +--> IRepository<Ticket>
              +--> IRepository<Movie>
              +--> IRepository<Showtime>
```

DIP qua interface, DI qua constructor. GUI → BLL → DAL → DATA được giữ nguyên. DAL nạp TXT, sở hữu đối tượng và thiết lập liên kết; BLL chỉ lấy đối tượng qua IRepository rồi đọc getter của Model, không truy cập TXT hay sửa liên kết. Duyệt Invoice::getTicketAt() không bỏ qua DAL vì vé đã được DAL liên kết trong RAM. Không phụ thuộc BookingService/InvoiceService. Repository sở hữu đối tượng; kết quả truy vấn chỉ mượn con trỏ. Giả định một tiến trình, dữ liệu ổn định trong mỗi lần báo cáo.

## 3. Thuộc tính và API

| Thuộc tính | Trách nhiệm |
|---|---|
| invoiceRepo | Hóa đơn |
| ticketRepo | Vé |
| movieRepo | Phim |
| showtimeRepo | Suất chiếu |
| authService | Quyền REPORT_VIEW |

| Private | Trách nhiệm |
|---|---|
| validateRange | Khoảng thời gian |
| requireLoadedData | Trạng thái nạp |
| validateTicket | Vé và liên kết |
| validateReportData | Toàn vẹn và tổng tiền |
| calculateMovieRevenue | Tính doanh thu phim |

| Public | Kết quả |
|---|---|
| getTotalSales | double |
| getTotalRefund | double |
| getActualRevenue | double |
| getSoldTicketCount | int |
| getCancelledTicketCount | int |
| getMovieRevenue | double |
| getMovieSoldTicketCount (G03, đã triển khai) | int |
| getTopMovies | vector<const Movie*> |

Một constructor và một hàm tự do compareMovieRevenue. Tất cả nghiệp vụ public yêu cầu REPORT_VIEW (getActualRevenue gián tiếp). Khoảng [from,to); tổng bán theo createdAt, hoàn theo cancelledAt, thuần = bán - hoàn; `getSoldTicketCount()` đếm vé tạo trong kỳ kể cả đã hủy. Doanh thu phim và G03 chỉ xét vé còn SOLD thuộc hóa đơn lập trong kỳ; vé đôi tính một vé. Top giảm dần doanh thu, hòa theo mã tăng dần; chỉ phim có vé phù hợp. Quy tắc G03 phù hợp `business_rules.md` mục 6, không có mâu thuẫn về cách đếm.

## 4. Mã nguồn đã triển khai

Hai khối mã dưới đây khớp nguyên văn với `ReportService.h/.cpp` sau G03; bảy API cũ, constructor, năm thuộc tính và năm helper giữ nguyên.

### 4.1. ReportService.h

```cpp
#ifndef REPORT_SERVICE_H
#define REPORT_SERVICE_H

#include <string>
#include <vector>
#include "../data_access/IRepository.h"
#include "../models/Invoice.h"
#include "../models/Ticket.h"
#include "../models/Movie.h"
#include "../models/Showtime.h"
#include "AuthService.h"

class ReportService
{
private:
    IRepository<Invoice>& invoiceRepo;
    IRepository<Ticket>& ticketRepo;
    IRepository<Movie>& movieRepo;
    IRepository<Showtime>& showtimeRepo;
    AuthService& authService;

    void validateRange(const std::string& from,
                       const std::string& to) const;
    void requireLoadedData(bool requireMovie);
    void validateTicket(const Ticket* ticket);
    void validateReportData(bool requireMovie);
    double calculateMovieRevenue(const std::string& movieId,
                                 const std::string& from,
                                 const std::string& to,
                                 bool& hasSoldTicket);

public:
    ReportService(IRepository<Invoice>& invoiceRepo,
                  IRepository<Ticket>& ticketRepo,
                  IRepository<Movie>& movieRepo,
                  IRepository<Showtime>& showtimeRepo,
                  AuthService& authService);

    double getTotalSales(const std::string& from,
                         const std::string& to);
    double getTotalRefund(const std::string& from,
                          const std::string& to);
    double getActualRevenue(const std::string& from,
                            const std::string& to);
    int getSoldTicketCount(const std::string& from,
                           const std::string& to);
    int getCancelledTicketCount(const std::string& from,
                                const std::string& to);
    double getMovieRevenue(const std::string& movieId,
                           const std::string& from,
                           const std::string& to);
    int getMovieSoldTicketCount(const std::string& movieId,
                                const std::string& from,
                                const std::string& to);
    std::vector<const Movie*> getTopMovies(const std::string& from,
                                          const std::string& to,
                                          int limit);
};

#endif
```

### 4.2. ReportService.cpp

```cpp
#include "ReportService.h"
#include "../utils/DateTime.h"
#include "../utils/Validator.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>
using namespace std;

ReportService::ReportService(IRepository<Invoice>& invoiceRepo,
                             IRepository<Ticket>& ticketRepo,
                             IRepository<Movie>& movieRepo,
                             IRepository<Showtime>& showtimeRepo,
                             AuthService& authService)
    : invoiceRepo(invoiceRepo),
      ticketRepo(ticketRepo),
      movieRepo(movieRepo),
      showtimeRepo(showtimeRepo),
      authService(authService)
{
}

void ReportService::validateRange(const string& from,
                                  const string& to) const
{
    if (!Validator::isValidDateTime(from) ||
        !Validator::isValidDateTime(to) ||
        !DateTime::isBefore(from, to))
    {
        throw invalid_argument("Khoang thoi gian bao cao khong hop le");
    }
}

void ReportService::requireLoadedData(bool requireMovie)
{
    if (!invoiceRepo.isLoaded() || !ticketRepo.isLoaded() ||
        !showtimeRepo.isLoaded())
    {
        throw runtime_error("Chua nap du lieu hoa don, ve hoac suat chieu");
    }
    if (requireMovie && !movieRepo.isLoaded())
    {
        throw runtime_error("Chua nap du lieu phim");
    }
}

void ReportService::validateTicket(const Ticket* ticket)
{
    if (ticket == nullptr ||
        !isfinite(ticket->getPaidAmount()) || ticket->getPaidAmount() < 0 ||
        !isfinite(ticket->getRefundAmount()) || ticket->getRefundAmount() < 0)
    {
        throw runtime_error("Du lieu ve bao cao khong hop le");
    }
    const Invoice* invoice = invoiceRepo.findById(ticket->getInvoiceId());
    const Showtime* showtime = showtimeRepo.findById(ticket->getShowtimeId());
    if (invoice == nullptr || showtime == nullptr ||
        ticket->getInvoice() != invoice || ticket->getShowtime() != showtime ||
        invoice->getShowtimeId() != ticket->getShowtimeId())
    {
        throw runtime_error("Lien ket ve, hoa don hoac suat chieu khong hop le");
    }
    if (ticket->getStatus() == TicketStatus::SOLD)
    {
        if (ticket->getRefundAmount() != 0 ||
            !ticket->getCancelledAt().empty() ||
            !ticket->getCancelledBy().empty() ||
            !ticket->getCancelReason().empty())
        {
            throw runtime_error("Ve dang ban co du lieu huy");
        }
    }
    else if (ticket->getStatus() == TicketStatus::CANCELLED)
    {
        if (!Validator::isValidDateTime(ticket->getCancelledAt()) ||
            !Validator::isValidId(ticket->getCancelledBy(), "USR") ||
            !Validator::isValidText(ticket->getCancelReason()) ||
            !DateTime::isBefore(ticket->getCancelledAt(), showtime->getStartAt()) ||
            DateTime::isBefore(ticket->getCancelledAt(), invoice->getCreatedAt()) ||
            fabs(ticket->getRefundAmount() - ticket->getPaidAmount()) > 0.000001)
        {
            throw runtime_error("Du lieu huy ve khong hop le");
        }
    }
    else
    {
        throw runtime_error("Trang thai ve khong hop le");
    }
}

void ReportService::validateReportData(bool requireMovie)
{
    for (int i = 0; i < invoiceRepo.count(); i++)
    {
        Invoice* invoice = invoiceRepo.getAt(i);
        if (invoice == nullptr ||
            !Validator::isValidDateTime(invoice->getCreatedAt()) ||
            !isfinite(invoice->getTotalAmount()) || invoice->getTotalAmount() < 0)
        {
            throw runtime_error("Du lieu hoa don bao cao khong hop le");
        }
        if (invoice->getTicketCount() <= 0)
        {
            throw runtime_error("So luong ve hoa don khong hop le");
        }
        double totalPaid = 0;
        for (int j = 0; j < invoice->getTicketCount(); j++)
        {
            const Ticket* ticket = invoice->getTicketAt(j);
            if (ticket == nullptr ||
                ticketRepo.findById(ticket->getTicketId()) != ticket ||
                ticket->getInvoiceId() != invoice->getInvoiceId() ||
                ticket->getInvoice() != invoice)
            {
                throw runtime_error("Lien ket ve trong hoa don khong hop le");
            }
            if (!isfinite(ticket->getPaidAmount()) || ticket->getPaidAmount() < 0)
            {
                throw runtime_error("Du lieu ve bao cao khong hop le");
            }
            totalPaid += ticket->getPaidAmount();
        }
        if (!isfinite(totalPaid) ||
            fabs(totalPaid - invoice->getTotalAmount()) > 0.00001)
        {
            throw runtime_error("Tong tien hoa don khong khop voi cac ve");
        }
    }
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        validateTicket(ticket);
        Invoice* invoice = ticket->getInvoice();
        int linkedCount = 0;
        for (int j = 0; j < invoice->getTicketCount(); j++)
        {
            if (invoice->getTicketAt(j) == ticket)
            {
                linkedCount++;
            }
        }
        if (linkedCount != 1)
        {
            throw runtime_error("Lien ket ve trong hoa don khong hop le");
        }
        if (requireMovie)
        {
            const Showtime* showtime = ticket->getShowtime();
            const Movie* movie = movieRepo.findById(showtime->getMovieId());
            if (movie == nullptr || showtime->getMovie() != movie)
            {
                throw runtime_error("Suat chieu khong lien ket phim hop le");
            }
        }
    }
}

double ReportService::calculateMovieRevenue(const string& movieId,
                                            const string& from,
                                            const string& to,
                                            bool& hasSoldTicket)
{
    hasSoldTicket = false;
    double revenue = 0;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        const Invoice* invoice = ticket->getInvoice();
        const Showtime* showtime = ticket->getShowtime();
        if (ticket->getStatus() != TicketStatus::SOLD ||
            showtime->getMovieId() != movieId ||
            invoice->getCreatedAt() < from || invoice->getCreatedAt() >= to)
        {
            continue;
        }
        hasSoldTicket = true;
        revenue += ticket->getPaidAmount();
        if (!isfinite(revenue))
        {
            throw runtime_error("Doanh thu phim khong hop le");
        }
    }
    return revenue;
}

bool compareMovieRevenue(const pair<const Movie*, double>& first,
                         const pair<const Movie*, double>& second)
{
    if (first.second != second.second)
    {
        return first.second > second.second;
    }
    return first.first->getMovieId() < second.first->getMovieId();
}

double ReportService::getTotalSales(const string& from,
                                    const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(false);
    validateReportData(false);
    double total = 0;
    for (int i = 0; i < invoiceRepo.count(); i++)
    {
        const Invoice* invoice = invoiceRepo.getAt(i);
        if (invoice->getCreatedAt() >= from && invoice->getCreatedAt() < to)
        {
            total += invoice->getTotalAmount();
            if (!isfinite(total))
            {
                throw runtime_error("Tong tien ban khong hop le");
            }
        }
    }
    return total;
}

double ReportService::getTotalRefund(const string& from,
                                     const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(false);
    validateReportData(false);
    double totalRefund = 0;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket->getStatus() != TicketStatus::CANCELLED ||
            ticket->getCancelledAt() < from || ticket->getCancelledAt() >= to)
        {
            continue;
        }
        totalRefund += ticket->getRefundAmount();
        if (!isfinite(totalRefund))
        {
            throw runtime_error("Tong tien hoan khong hop le");
        }
    }
    return totalRefund;
}

double ReportService::getActualRevenue(const string& from,
                                       const string& to)
{
    double sales = getTotalSales(from, to);
    double refund = getTotalRefund(from, to);
    double revenue = sales - refund;
    if (!isfinite(revenue))
    {
        throw runtime_error("Doanh thu thuc te khong hop le");
    }
    return revenue;
}

int ReportService::getSoldTicketCount(const string& from,
                                      const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(false);
    validateReportData(false);
    int soldCount = 0;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        const Invoice* invoice = ticket->getInvoice();
        if (invoice->getCreatedAt() < from || invoice->getCreatedAt() >= to)
        {
            continue;
        }
        if (soldCount == numeric_limits<int>::max())
        {
            throw runtime_error("So ve ban vuot gioi han");
        }
        soldCount++;
    }
    return soldCount;
}

int ReportService::getCancelledTicketCount(const string& from,
                                           const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(false);
    validateReportData(false);
    int cancelledCount = 0;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        if (ticket->getStatus() != TicketStatus::CANCELLED ||
            ticket->getCancelledAt() < from || ticket->getCancelledAt() >= to)
        {
            continue;
        }
        if (cancelledCount == numeric_limits<int>::max())
        {
            throw runtime_error("So ve huy vuot gioi han");
        }
        cancelledCount++;
    }
    return cancelledCount;
}

double ReportService::getMovieRevenue(const string& movieId,
                                      const string& from,
                                      const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(true);
    validateReportData(true);
    if (movieRepo.findById(movieId) == nullptr)
    {
        throw invalid_argument("Khong tim thay phim: " + movieId);
    }
    bool hasSoldTicket = false;
    return calculateMovieRevenue(movieId, from, to, hasSoldTicket);
}

int ReportService::getMovieSoldTicketCount(const string& movieId,
                                            const string& from,
                                            const string& to)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    requireLoadedData(true);
    validateReportData(true);
    if (movieRepo.findById(movieId) == nullptr)
    {
        throw invalid_argument("Khong tim thay phim: " + movieId);
    }
    int soldCount = 0;
    for (int i = 0; i < ticketRepo.count(); i++)
    {
        const Ticket* ticket = ticketRepo.getAt(i);
        const Invoice* invoice = ticket->getInvoice();
        const Showtime* showtime = ticket->getShowtime();
        if (ticket->getStatus() != TicketStatus::SOLD ||
            showtime->getMovieId() != movieId ||
            invoice->getCreatedAt() < from || invoice->getCreatedAt() >= to)
        {
            continue;
        }
        if (soldCount == numeric_limits<int>::max())
        {
            throw runtime_error("So ve ban cua phim vuot gioi han");
        }
        soldCount++;
    }
    return soldCount;
}

vector<const Movie*> ReportService::getTopMovies(const string& from,
                                                const string& to,
                                                int limit)
{
    authService.requirePermission("REPORT_VIEW");
    validateRange(from, to);
    if (limit <= 0)
    {
        throw invalid_argument("Gioi han top phim phai duong");
    }
    requireLoadedData(true);
    validateReportData(true);
    vector<pair<const Movie*, double>> ranking;
    for (int i = 0; i < movieRepo.count(); i++)
    {
        const Movie* movie = movieRepo.getAt(i);
        if (movie == nullptr)
        {
            throw runtime_error("Du lieu phim khong hop le");
        }
        bool hasSoldTicket = false;
        double revenue = calculateMovieRevenue(movie->getMovieId(), from, to,
                                               hasSoldTicket);
        if (hasSoldTicket)
        {
            ranking.push_back({movie, revenue});
        }
    }
    sort(ranking.begin(), ranking.end(), compareMovieRevenue);
    vector<const Movie*> result;
    for (int i = 0; i < static_cast<int>(ranking.size()) && i < limit; i++)
    {
        result.push_back(ranking[i].first);
    }
    return result;
}
```

## 5. Giải thích từng hàm

Header dùng include guard chống khai báo lặp; string/vector và các header Model/interface khai báo kiểu trực tiếp. CPP dùng algorithm (sort), cmath (isfinite, fabs), limits (numeric_limits), stdexcept (exception), utility (pair). using namespace std chỉ trong CPP.

### 5.1. Constructor()

**Tổng quan:**

Nhận năm dependency bằng tham chiếu; không sở hữu, không load, không kiểm tra quyền.

**Luồng hoạt động chi tiết:**

```text
Nhận dependency -> Khởi tạo tham chiếu -> Kết thúc
```

**Giải thích chi tiết từng đoạn code:**

Danh sách sau dấu `:` khởi tạo từng thuộc tính từ tham số cùng tên. `IRepository<T>&` cho phép truyền Repository thật hoặc fake. Thân rỗng vì không có công việc khác; các dependency phải sống lâu hơn Service.

### 5.2. validateRange()

**Tổng quan:**

Kiểm tra hai mốc DateTime và thứ tự; không trả giá trị.

**Luồng hoạt động chi tiết:**

```text
Kiểm tra from, to và from < to
|-- Sai -> throw invalid_argument
`-- Đúng -> kết thúc
```

**Giải thích chi tiết từng đoạn code:**

`const string&` tránh sao chép. `||` dừng ở toán hạng đầu tiên có giá trị true; chỉ so thời gian khi hai chuỗi hợp lệ. `const` cuối hàm không sửa thuộc tính. `throw` kết thúc nghiệp vụ với lỗi đầu vào.

### 5.3. requireLoadedData()

**Tổng quan:**

Kiểm tra ba Repository bắt buộc và Movie khi requireMovie=true.

**Luồng hoạt động chi tiết:**

```text
Ba repo đã load?
|-- Không -> throw
`-- Có -> cần Movie và chưa load?
    |-- Có -> throw
    `-- Không -> kết thúc
```

**Giải thích chi tiết từng đoạn code:**

`isLoaded()` chỉ kiểm tra trạng thái, không gọi load. `&&` chỉ kiểm tra Movie khi cần. runtime_error biểu thị dữ liệu chưa sẵn sàng.

### 5.4. validateTicket()

**Tổng quan:**

Kiểm tra vé và liên kết; không trả giá trị. Chỉ gọi sau khi đã kiểm tra thông tin cơ bản của toàn bộ Invoice.

**Luồng hoạt động chi tiết:**

```text
Ticket và tiền hợp lệ? -> Không: throw
|-- Có -> tìm Invoice, Showtime, đối chiếu con trỏ và mã
|-- Sai liên kết -> throw
|-- SOLD -> kiểm tra dữ liệu hủy rỗng, tiền hoàn 0
|-- CANCELLED -> kiểm tra ngày, người, lý do, thời điểm và tiền hoàn
|-- Trạng thái khác hoặc kiểm tra sai -> throw
`-- Hợp lệ -> kết thúc
```

**Giải thích chi tiết từng đoạn code:**

`isfinite` loại NaN/vô cực; kiểm tra nullptr trước khi dereference. `findById` lấy đối tượng chính thức; so con trỏ đảm bảo liên kết trỏ đúng đối tượng. SOLD không có dữ liệu hủy. CANCELLED yêu cầu mã USR đúng định dạng, lý do hợp lệ, hủy không trước lúc lập hóa đơn và phải trước giờ chiếu. `fabs` lấy trị tuyệt đối chênh lệch, giữ ngưỡng 0.000001. Không tra User người hủy vì không có UserRepository. Không trả con trỏ; các đối tượng vẫn do Repository quản lý.

### 5.5. validateReportData()

**Tổng quan:**

Kiểm tra toàn bộ hóa đơn và vé trước khi tính báo cáo, kể cả ngoài kỳ. `requireMovie` quyết định có kiểm tra liên kết phim hay không. Hàm void, không thay đổi dữ liệu; ném runtime_error khi dữ liệu không nhất quán.

**Luồng hoạt động chi tiết:**

```text
Giai đoạn 1: duyệt InvoiceRepository
  Kiểm tra hóa đơn và số vé > 0
  Duyệt trực tiếp danh sách Ticket liên kết
    Kiểm tra vé tồn tại đúng đối tượng trong TicketRepository
    Kiểm tra mã và con trỏ Invoice, paidAmount
    Cộng paidAmount
  Kiểm tra tổng hữu hạn và khớp totalAmount
Giai đoạn 2: duyệt TicketRepository
  validateTicket -> kiểm tra dữ liệu và liên kết
  Duyệt danh sách vé của hóa đơn tương ứng
    Đếm số lần xuất hiện của đúng con trỏ
  Số lần khác 1 -> throw
  requireMovie?
    Có -> kiểm tra liên kết Movie qua Showtime
    Không -> bỏ qua
Kết thúc nếu tất cả hợp lệ; bất kỳ lỗi nào -> throw
```

**Giải thích chi tiết từng đoạn code:**

- Vòng đầu lấy `Invoice*` từ DAL. Dùng con trỏ không const vì `getTicketAt()` chưa const; không gọi setter hay sửa đối tượng. Kiểm tra nullptr trước khi gọi getter, ngày lập hợp lệ, tổng tiền hữu hạn và không âm.
- `getTicketCount() <= 0` loại hóa đơn không có vé. `totalPaid` bắt đầu từ 0 cho từng hóa đơn.
- Vòng j duyệt danh sách vé đã được DAL liên kết, không quét toàn bộ TicketRepository cho mỗi hóa đơn. `findById(ticket->getTicketId()) != ticket` phát hiện vé không thuộc Repository hoặc sai đối tượng. So mã và con trỏ Invoice để kiểm tra đúng hóa đơn. Điều kiện `||` ngắn mạch tránh dereference nullptr.
- Kiểm tra paidAmount trước khi cộng để không cộng giá âm, NaN hoặc vô cực. Cộng giá gốc thực trả của cả SOLD và CANCELLED; không trừ refund. `fabs` kiểm tra sai lệch tuyệt đối với ngưỡng 0.00001; `isfinite` kiểm tra tổng.
- Vòng thứ hai duyệt toàn bộ TicketRepository, kể cả khi không có Invoice. `validateTicket()` kiểm tra vé và xác nhận Invoice/Showtime tồn tại đúng liên kết trước khi lấy `ticket->getInvoice()`.
- `linkedCount` đếm số lần đúng con trỏ xuất hiện trong hóa đơn. Khác 1 nghĩa là thiếu hoặc trùng liên kết. Kết hợp hai chiều, mỗi vé chính thức phải xuất hiện đúng một lần và mọi vé liên kết phải thuộc Repository. Không cần vòng lặp thứ ba hoặc map. Giả định Repository đảm bảo ID duy nhất, con trỏ còn sống và dữ liệu ổn định.
- Khi `requireMovie` đúng, lấy Showtime đã kiểm tra, tìm Movie bằng mã và đối chiếu con trỏ. Kiểm tra một lần cho mỗi vé, trước mọi phép tính phim, kể cả khi danh mục Movie rỗng.

### 5.6. calculateMovieRevenue()

**Tổng quan:**

Tính doanh thu phim từ vé còn SOLD; `hasSoldTicket` là tham số đầu ra. Chỉ gọi sau `validateReportData(true)`.

**Luồng hoạt động chi tiết:**

```text
Reset cờ và tổng -> duyệt vé
|-- Không phù hợp phim/trạng thái/kỳ -> bỏ qua
`-- Phù hợp -> bật cờ, cộng tiền, kiểm tra hữu hạn
Hết vé -> trả tổng
```

**Giải thích chi tiết từng đoạn code:**

`bool&` cập nhật cờ bên gọi, phân biệt vé giá 0 với không có vé. Lấy Invoice/Showtime từ liên kết đã kiểm tra, không tìm lại Movie hay kiểm tra lại dữ liệu. `continue` bỏ vé không SOLD, khác mã phim hoặc ngoài [from,to). Chuỗi DateTime chuẩn có thứ tự từ điển tương ứng thời gian. Bật cờ khi có vé phù hợp, cộng paidAmount, kiểm tra hữu hạn sau mỗi phép cộng rồi trả tổng. Không thay đổi Model.

### 5.7. compareMovieRevenue()

**Tổng quan:**

Hàm tự do cho std::sort; hai pair gồm con trỏ phim và doanh thu.

**Luồng hoạt động chi tiết:**

```text
Doanh thu khác nhau?
|-- Có -> doanh thu lớn đứng trước
`-- Không -> mã nhỏ đứng trước
```

**Giải thích chi tiết từng đoạn code:**

`pair.first` là Movie*, `pair.second` là double. So sánh nghiêm ngặt, không dùng >= hay sai số trong comparator; doanh thu đã kiểm tra hữu hạn. Không truy cập thuộc tính Service.

### 5.8. getTotalSales()

**Tổng quan:**

Cộng tổng gốc hóa đơn theo createdAt, không trừ hoàn. Nhận from/to, yêu cầu REPORT_VIEW.

**Luồng hoạt động chi tiết:**

```text
Quyền -> khoảng -> load -> đối chiếu dữ liệu
|-- Lỗi -> throw
`-- Hợp lệ -> duyệt bản ghi -> lọc kỳ -> cộng/đếm -> kiểm tra giới hạn -> trả kết quả
```

**Giải thích chi tiết từng đoạn code:**

Bốn lệnh đầu kiểm tra quyền, đầu vào, trạng thái load và toàn vẹn. Khởi tạo total bằng 0 nên kỳ rỗng trả 0. Duyệt invoiceRepo bằng count/getAt, dùng con trỏ const đã kiểm tra. Cộng tổng gốc hóa đơn theo createdAt, không trừ hoàn. Mốc from được tính, to bị loại. isfinite kiểm tra tổng sau phép cộng. return trả kết quả, không ghi dữ liệu.

### 5.9. getTotalRefund()

**Tổng quan:**

Cộng tiền hoàn của vé CANCELLED theo cancelledAt, không phụ thuộc ngày bán. Nhận from/to, yêu cầu REPORT_VIEW.

**Luồng hoạt động chi tiết:**

```text
Quyền -> khoảng -> load -> đối chiếu dữ liệu
|-- Lỗi -> throw
`-- Hợp lệ -> duyệt bản ghi -> lọc kỳ -> cộng/đếm -> kiểm tra giới hạn -> trả kết quả
```

**Giải thích chi tiết từng đoạn code:**

Bốn lệnh đầu kiểm tra quyền, đầu vào, trạng thái load và toàn vẹn. Khởi tạo totalRefund bằng 0 nên kỳ rỗng trả 0. Duyệt ticketRepo bằng count/getAt, dùng con trỏ const đã kiểm tra. Cộng tiền hoàn của vé CANCELLED theo cancelledAt, không phụ thuộc ngày bán. Mốc from được tính, to bị loại. isfinite kiểm tra tổng sau phép cộng. return trả kết quả, không ghi dữ liệu.

### 5.10. getActualRevenue()

**Tổng quan:**

Doanh thu thuần theo kỳ, có thể âm. Quyền được kiểm tra gián tiếp.

**Luồng hoạt động chi tiết:**

```text
getTotalSales -> getTotalRefund -> lấy hiệu
|-- Lỗi hoặc không hữu hạn -> throw
`-- Hợp lệ -> trả doanh thu
```

**Giải thích chi tiết từng đoạn code:**

Hai hàm public đã kiểm tra quyền và dữ liệu; chấp nhận lặp kiểm tra để đơn giản. Hiệu sales - refund có thể âm do hoàn giao dịch kỳ trước. isfinite kiểm tra kết quả, không ép về 0.

### 5.11. getSoldTicketCount()

**Tổng quan:**

Đếm vé bán theo ngày lập hóa đơn, kể cả vé đã hủy. Nhận from/to, yêu cầu REPORT_VIEW.

**Luồng hoạt động chi tiết:**

```text
Quyền -> khoảng -> load -> đối chiếu dữ liệu
|-- Lỗi -> throw
`-- Hợp lệ -> duyệt bản ghi -> lọc kỳ -> cộng/đếm -> kiểm tra giới hạn -> trả kết quả
```

**Giải thích chi tiết từng đoạn code:**

Bốn lệnh đầu kiểm tra quyền, đầu vào, trạng thái load và toàn vẹn. Khởi tạo soldCount bằng 0 nên kỳ rỗng trả 0. Duyệt ticketRepo bằng count/getAt, dùng con trỏ const đã kiểm tra. Đếm vé bán theo ngày lập hóa đơn, kể cả vé đã hủy. Mốc from được tính, to bị loại. numeric_limits<int>::max() là giới hạn int; kiểm tra trước khi tăng để tránh tràn. return trả kết quả, không ghi dữ liệu.

### 5.12. getCancelledTicketCount()

**Tổng quan:**

Đếm vé CANCELLED theo ngày hủy. Nhận from/to, yêu cầu REPORT_VIEW.

**Luồng hoạt động chi tiết:**

```text
Quyền -> khoảng -> load -> đối chiếu dữ liệu
|-- Lỗi -> throw
`-- Hợp lệ -> duyệt bản ghi -> lọc kỳ -> cộng/đếm -> kiểm tra giới hạn -> trả kết quả
```

**Giải thích chi tiết từng đoạn code:**

Bốn lệnh đầu kiểm tra quyền, đầu vào, trạng thái load và toàn vẹn. Khởi tạo cancelledCount bằng 0 nên kỳ rỗng trả 0. Duyệt ticketRepo bằng count/getAt, dùng con trỏ const đã kiểm tra. Đếm vé CANCELLED theo ngày hủy. Mốc from được tính, to bị loại. numeric_limits<int>::max() là giới hạn int; kiểm tra trước khi tăng để tránh tràn. return trả kết quả, không ghi dữ liệu.

### 5.13. getMovieRevenue()

**Tổng quan:**

Tính doanh thu một phim theo kỳ bán; mã không tồn tại là lỗi đầu vào.

**Luồng hoạt động chi tiết:**

```text
Quyền -> khoảng -> load cả 4 repo -> đối chiếu
|-- Không có phim -> throw
`-- Có -> calculateMovieRevenue -> trả tổng
```

**Giải thích chi tiết từng đoạn code:**

requireLoadedData(true) yêu cầu Movie. findById kiểm tra tồn tại, không yêu cầu phim active. Cờ hasSoldTicket là biến cục bộ để truyền tham chiếu, không cần dùng sau khi tính. Helper thực hiện lọc và cộng.

### 5.13a. getMovieSoldTicketCount() — G03 đã triển khai

**Tổng quan:**

Nhận `movieId`, `from`, `to`; trả `int` số Ticket còn SOLD của phim có `Invoice::createdAt` trong `[from,to)`. Yêu cầu `REPORT_VIEW`; phim không tồn tại hoặc kỳ sai ném `invalid_argument`, thiếu dữ liệu/toàn vẹn sai hoặc tràn bộ đếm ném `runtime_error`. Kỳ hợp lệ không có vé phù hợp trả 0. Không sửa Model hay ghi TXT.

**Luồng hoạt động chi tiết:**

```text
Kiểm tra REPORT_VIEW -> validateRange(from,to)
  -> requireLoadedData(true) -> validateReportData(true)
  -> tìm movieId: không có? invalid_argument
  -> soldCount = 0; duyệt toàn bộ TicketRepository
       vé không SOLD / khác phim / Invoice trước from hoặc từ to trở đi? -> bỏ qua
       soldCount == INT_MAX? -> runtime_error
       còn lại -> soldCount++
  -> trả soldCount
```

**Giải thích chi tiết từng đoạn code:**

`requirePermission("REPORT_VIEW")` kiểm tra quyền trước dữ liệu. `validateRange`, `requireLoadedData(true)` và `validateReportData(true)` dùng lại kiểm tra đầu vào, bốn Repository và toàn vẹn toàn tập, kể cả ngoài kỳ; sau đó các con trỏ Ticket–Invoice–Showtime trong vòng lặp đã hợp lệ. `movieRepo.findById(movieId)` kiểm tra phim tồn tại, không loại phim inactive. `soldCount` bắt đầu 0. Vòng `for` dùng `count()/getAt()`; điều kiện `||` bỏ qua vé CANCELLED, phim khác hoặc hóa đơn ngoài `[from,to)`, đúng bộ lọc của `calculateMovieRevenue()`. Mỗi Ticket phù hợp tăng một lần, kể cả vé ghế đôi; không cộng tiền hoặc xét `cancelledAt`. So `numeric_limits<int>::max()` trước `++` theo `getSoldTicketCount()` để không tràn `int`. `return` chỉ trả số đếm, không gọi add/update/remove/save.

### 5.14. getTopMovies()

**Tổng quan:**

Xếp hạng tối đa limit phim có vé SOLD phù hợp; trả con trỏ mượn const.

**Luồng hoạt động chi tiết:**

```text
Quyền -> khoảng -> limit dương -> load -> đối chiếu
Duyệt Movie -> null: throw -> tính doanh thu
|-- Có vé phù hợp -> thêm pair
`-- Không -> bỏ qua
Sort -> lấy tối đa limit -> trả vector
```

**Giải thích chi tiết từng đoạn code:**

limit <= 0 là lỗi. ranking lưu pair phim/doanh thu; mỗi phim gọi helper một lần, không dùng map. hasSoldTicket giữ cả phim có vé giá 0. `push_back({movie, revenue})` khởi tạo trực tiếp pair và thêm vào cuối vector, không cần make_pair(). sort dùng begin (đầu) và end (sau cuối) cùng comparator. static_cast<int> đổi size sang int (số phim bị giới hạn bởi count kiểu int). Vòng cuối lấy first của từng pair, không sao chép Movie, không delete con trỏ.

## 6. Nội dung thay đổi và điểm cần chốt

- Sau G03: 5 thuộc tính, 5 private, 8 public, 1 constructor, 1 hàm tự do. Bảy API cũ, constructor và các helper giữ nguyên; chỉ thêm một API public.
- Tổng bán nay yêu cầu cả Invoice, Ticket, Showtime đã load. Mọi báo cáo từ chối dữ liệu hóa đơn/vé lỗi kể cả ngoài kỳ. Ngưỡng tuyệt đối 0.000001 tiền hoàn và 0.00001 tổng gốc.
- Kiểm tra mỗi vé xuất hiện đúng một lần trong danh sách liên kết; giả định Repository đảm bảo ID duy nhất. Không sửa Model để thêm const cho getTicketAt.
- Duyệt liên kết Invoice–Ticket và đối chiếu ngược từ TicketRepository; không quét toàn bộ TicketRepository cho từng Invoice. Giữ tính từng phim, không dùng map. getActualRevenue kiểm tra hai lần. Chi phí duyệt có thể lớn với dữ liệu nhiều, nhất là getAt trên danh sách liên kết.
- Chuyển kiểm tra Movie vào validateReportData(true), phát hiện liên kết mất ngay cả khi danh mục phim rỗng. Giữ <limits> và kiểm tra tràn int theo quyết định người dùng; giữ <utility> cho pair, bỏ make_pair.
- API top trả const Movie*, GUI phải tương thích. G03 chỉ đọc dữ liệu, không thay đổi TXT; hai khối mã ở mục 4 đã khớp nguyên văn với source sau G03.

## 7. Kiểm thử

Đã tạo `tests/test_report_service.cpp` theo form InvoiceService. Dùng TXT riêng cho UserRepository và bảng quyền thực, fake IRepository cho Invoice/Ticket/Movie/Showtime để mô phỏng dữ liệu lỗi. Biên dịch C++17 với các dependency cần thiết.

| Nhóm | Ca kiểm thử |
|---|---|
| Quyền | Bảy API cũ: chưa login, thiếu/có REPORT_VIEW, tài khoản vô hiệu hóa; G03 đã kiểm tra riêng các trạng thái này cho API thứ 8 |
| Đầu vào | from/to sai, bằng nhau, đảo thứ tự; limit 0/âm; mã phim không tồn tại |
| Load | Từng repo chưa load; báo cáo thường không cần Movie |
| Dòng tiền | Kỳ rỗng, bán/hoàn cùng kỳ và khác kỳ, doanh thu âm, biên from/to |
| Đếm vé | SOLD/CANCELLED, vé đôi tính một, biên thời gian |
| Phim | Vé đã hủy bị loại, vé giá 0 vẫn xếp hạng, phim không có vé, phim inactive, hòa doanh thu theo mã, limit lớn hơn số phim |
| Toàn vẹn | Invoice/Ticket null, vé mồ côi kể cả Invoice repo rỗng, liên kết sai, hóa đơn rỗng, số lượng vé sai, vé thiếu hoặc lặp liên kết (kể cả vé giá 0), vé liên kết không thuộc repo, sai con trỏ cùng ID |
| Tiền | NaN/vô cực/âm, tổng paid lệch totalAmount, ngưỡng sai số, tổng tràn double |
| Hủy | SOLD có dữ liệu hủy, CANCELLED sai thời điểm/mã/lý do/tiền hoàn, enum sai |
| Phạm vi | Dữ liệu lỗi ngoài kỳ vẫn bị từ chối; Movie mất liên kết; top với danh mục rỗng và vé tham chiếu phim mất phải throw; danh mục rỗng và không có vé trả vector rỗng |
| Chỉ đọc | Kiểu const, không thay đổi dữ liệu, không gọi save/add/update/remove |
| G03 — 16 test mới | Đã kiểm tra quyền, từng Repository chưa load, kỳ sai và biên `[from,to)`, phim không tồn tại/rỗng/inactive, vé SOLD/CANCELLED đúng phim, vé đôi và giá 0, liên kết sai/dữ liệu lỗi ngoài kỳ, nhất quán với doanh thu/top, chỉ đọc. Chưa kiểm thử tràn `int` hoặc mọi dạng liên kết sai |

Kết quả thực tế ngày 30/11/2026 trước G03: ReportService **Passed: 46, Failed: 0, Total: 46**; hồi quy riêng 9 Service đã hoàn thành **394/394 PASS**. Tổng 10 Service **440/440 PASS**, tất cả exit code 0. Mã nguồn `.h/.cpp` khi đó khớp hai khối code đã chốt 100%; chưa kiểm thử tích hợp ReportService với Invoice/Ticket/Showtime/Movie Repository thật, chưa tạo được liên kết Ticket trùng qua API Model. Fake Repository chứa trùng con trỏ Ticket không bị ReportService phát hiện vì thiết kế giả định Repository bảo đảm ID duy nhất. Chưa kiểm chứng tràn `double`, tràn bộ đếm `int` hoặc chính xác tại hai ngưỡng sai số.

Kết quả G03 ngày 02/12/2026: `.h/.cpp` khớp nguyên văn mục 4; biên dịch C++17 thành công. `tests/test_report_service.cpp` đạt **62 PASS, 0 FAIL, TOTAL 62, exit code 0**, gồm **46 test cũ** và **16 test G03**. Hồi quy **11/11 Service: 528 PASS, 0 FAIL, TOTAL 528**, mọi exit code 0. Test ReportService dùng fake Repository; chưa kiểm chứng tích hợp Repository thực, chưa kiểm thử tràn `int` vì không khả thi để tạo hơn `INT_MAX` vé, và chưa mô phỏng mọi dạng liên kết sai nếu phải phá encapsulation Model. ReportView chưa gọi API mới, nên chưa nghiệm thu toàn bộ G03 trên GUI.

## 8. Bàn giao

1. Đã CHỐT MARKDOWN và triển khai 7 API cũ; mốc kiểm thử ReportService 46/46 PASS, hồi quy 10 Service 440/440 PASS ngày 30/11/2026.
2. G03 đã CHỐT MARKDOWN và triển khai, không thay đổi hành vi 7 API cũ; hai file nguồn khớp mục 4.
3. Đã biên dịch C++17; ReportService 62/62 PASS (46 cũ + 16 G03), hồi quy 11 Service 528/528 PASS, mọi exit code 0. ReportView chưa tích hợp API mới; chưa đánh dấu Bước 13B DONE.
