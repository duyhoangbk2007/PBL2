#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include "../src/business/ReportService.h"
#include "../src/data_access/UserRepository.h"
#include "../src/models/Seat.h"

using namespace std;
namespace fs = std::filesystem;

int passed = 0;
int failed = 0;

void check(bool condition, const string& name)
{
    cout << (condition ? "[PASS] " : "[FAIL] ") << name << endl;
    (condition ? passed : failed)++;
}

template <typename F>
bool throwsError(F action)
{
    try { action(); }
    catch (const exception&) { return true; }
    return false;
}

void writeFile(const fs::path& path, const string& data)
{
    ofstream out(path, ios::binary | ios::trunc);
    if (!out || !(out << data)) throw runtime_error("Khong ghi duoc TXT test");
}

struct TestFiles
{
    fs::path dir;
    TestFiles()
    {
        static int sequence = 0;
        dir = fs::temp_directory_path() /
              ("pbl2_report_service_" +
               to_string(chrono::steady_clock::now().time_since_epoch().count()) +
               "_" + to_string(++sequence));
        fs::create_directories(dir);
    }
    ~TestFiles()
    {
        error_code error;
        fs::remove_all(dir, error);
    }
    fs::path path(const string& name) const { return dir / name; }
};

template <typename T>
struct FakeRepository : IRepository<T>
{
    vector<T*> items;
    bool loaded = true;
    bool nullFirst = false;
    int writes = 0;
    bool load() override { loaded = true; return true; }
    bool save() override { writes++; return true; }
    bool add(T* item) override { writes++; items.push_back(item); return true; }
    bool update(const T&) override { writes++; return false; }
    bool removeById(const string&) override { writes++; return false; }
    T* findById(const string& id) override
    {
        for (T* item : items)
        {
            if (item == nullptr) continue;
            if constexpr (is_same<T, Invoice>::value)
            {
                if (item->getInvoiceId() == id) return item;
            }
            else if constexpr (is_same<T, Ticket>::value)
            {
                if (item->getTicketId() == id) return item;
            }
            else if constexpr (is_same<T, Showtime>::value)
            {
                if (item->getShowtimeId() == id) return item;
            }
            else
            {
                if (item->getMovieId() == id) return item;
            }
        }
        return nullptr;
    }
    T* getAt(int index) override
    {
        if (nullFirst && index == 0) return nullptr;
        return index >= 0 && index < static_cast<int>(items.size()) ? items[index] : nullptr;
    }
    int count() override { return static_cast<int>(items.size()); }
    bool isLoaded() override { return loaded; }
};

const string FROM = "2026-11-29T00:00:00";
const string TO = "2026-11-30T00:00:00";
const string LATER = "2026-12-01T00:00:00";
const string RIGHTS = "ADMIN|REPORT_VIEW\nSTAFF|REPORT_VIEW\n";

struct Fixture
{
    TestFiles files;
    UserRepository users;
    RolePermissionRepository permissions;
    AuthService auth;
    FakeRepository<Invoice> invoices;
    FakeRepository<Ticket> tickets;
    FakeRepository<Movie> movies;
    FakeRepository<Showtime> showtimes;
    ReportService service;

    Fixture(const string& rights = RIGHTS)
        : users(files.path("users.txt").string()),
          permissions(files.path("permissions.txt").string()),
          auth(users, permissions),
          service(invoices, tickets, movies, showtimes, auth)
    {
        writeFile(files.path("users.txt"),
                  "USR0001|admin|secret|Admin|ADMIN|1\n"
                  "USR0002|staff|secret|Staff|STAFF|1\n");
        writeFile(files.path("permissions.txt"), rights);
        if (!users.load() || !permissions.load())
            throw runtime_error("Khong nap duoc dependency test");
    }
    void login(const string& name = "admin")
    {
        if (!auth.login(name, "secret"))
            throw runtime_error("Khong dang nhap duoc tai khoan test");
    }
};

Movie makeMovie(const string& id, bool active = true)
{
    return Movie(id, "Movie", "Drama", 120, 0,
                 "2020-01-01", "2028-12-31", active);
}

Ticket makeTicket(const string& id, const string& invoiceId,
                  const string& showtimeId, double paid,
                  TicketStatus status = TicketStatus::SOLD,
                  const string& cancelledAt = "", double refund = 0,
                  const string& cancelledBy = "USR0001",
                  const string& reason = "Khach yeu cau")
{
    return Ticket(id, invoiceId, showtimeId, "A1", TicketType::REGULAR,
                  paid, 0, paid, 0, status, cancelledAt,
                  status == TicketStatus::CANCELLED ? cancelledBy : "",
                  status == TicketStatus::CANCELLED ? reason : "", refund);
}

struct Ledger
{
    Movie movie;
    Showtime showtime;
    Invoice invoice;
    Ticket ticket;

    Ledger(const string& movieId = "MOV0001", const string& invoiceId = "INV0001",
           const string& created = "2026-11-29T10:00:00", double paid = 100,
           TicketStatus status = TicketStatus::SOLD,
           const string& cancelled = "", double refund = 0,
           const string& showtimeId = "SHW0001", bool active = true)
        : movie(makeMovie(movieId, active)),
          showtime(showtimeId, movieId, "ROM0001", "2026-12-05T10:00:00",
                   "2026-12-05T12:00:00", ShowtimeStatus::SCHEDULED),
          invoice(invoiceId, showtimeId, "USR0001", "", created, paid),
          ticket(makeTicket("TKT" + invoiceId.substr(3), invoiceId, showtimeId, paid,
                            status, cancelled, refund))
    {
        if (!showtime.linkMovie(&movie) || !invoice.linkShowtime(&showtime) ||
            !ticket.linkShowtime(&showtime) || !ticket.linkInvoice(&invoice))
            throw runtime_error("Khong tao duoc lien ket Model test");
    }
    ~Ledger()
    {
        ticket.unlinkReferences();
        invoice.unlinkReferences();
    }
    void addTo(Fixture& f)
    {
        f.movies.items.push_back(&movie);
        f.showtimes.items.push_back(&showtime);
        f.invoices.items.push_back(&invoice);
        f.tickets.items.push_back(&ticket);
    }
};

void testPermissionAndInputs()
{
    check((is_constructible<ReportService, IRepository<Invoice>&,
                            IRepository<Ticket>&, IRepository<Movie>&,
                            IRepository<Showtime>&, AuthService&>::value),
          "Constructor DIP/DI qua bon IRepository");
    check((is_same<decltype(declval<ReportService&>().getTopMovies(FROM, TO, 1)),
                   vector<const Movie*>>::value),
          "Top Movies tra con tro const");
    Fixture f;
    auto allThrow = [&](Fixture& x)
    {
        return throwsError([&] { x.service.getTotalSales(FROM, TO); }) &&
               throwsError([&] { x.service.getTotalRefund(FROM, TO); }) &&
               throwsError([&] { x.service.getActualRevenue(FROM, TO); }) &&
               throwsError([&] { x.service.getSoldTicketCount(FROM, TO); }) &&
               throwsError([&] { x.service.getCancelledTicketCount(FROM, TO); }) &&
               throwsError([&] { x.service.getMovieRevenue("MOV0001", FROM, TO); }) &&
               throwsError([&] { x.service.getTopMovies(FROM, TO, 1); });
    };
    check(allThrow(f), "Chua dang nhap: ca 7 API bi chan");
    Fixture denied("ADMIN|MOVIE_VIEW\nSTAFF|MOVIE_VIEW\n");
    denied.login();
    check(allThrow(denied), "ADMIN thieu REPORT_VIEW: ca 7 API bi chan");
    f.login("staff");
    Movie emptyMovie = makeMovie("MOV0001");
    f.movies.items.push_back(&emptyMovie);
    check(f.service.getTotalSales(FROM, TO) == 0 &&
          f.service.getTotalRefund(FROM, TO) == 0 &&
          f.service.getActualRevenue(FROM, TO) == 0 &&
          f.service.getSoldTicketCount(FROM, TO) == 0 &&
          f.service.getCancelledTicketCount(FROM, TO) == 0 &&
          f.service.getMovieRevenue("MOV0001", FROM, TO) == 0,
          "STAFF co REPORT_VIEW: bao cao rong hoat dong");
    check(f.service.getTopMovies(FROM, TO, 5).empty(),
          "Danh muc co phim nhung khong ve: top rong");
    check(throwsError([&] { f.service.getTotalSales("bad", TO); }) &&
          throwsError([&] { f.service.getTotalRefund(TO, FROM); }) &&
          throwsError([&] { f.service.getActualRevenue(FROM, FROM); }) &&
          throwsError([&] { f.service.getSoldTicketCount(FROM, FROM); }) &&
          throwsError([&] { f.service.getCancelledTicketCount(FROM, FROM); }) &&
          throwsError([&] { f.service.getMovieRevenue("MOV0001", FROM, FROM); }) &&
          throwsError([&] { f.service.getTopMovies(FROM, FROM, 1); }),
          "Khoang sai, dao, bang nhau: ca 7 API tu choi");
    check(throwsError([&] { f.service.getTopMovies(FROM, TO, 0); }) &&
          throwsError([&] { f.service.getTopMovies(FROM, TO, -1); }) &&
          throwsError([&] { f.service.getMovieRevenue("MOV9999", FROM, TO); }),
          "Limit khong duong va movieId khong ton tai");
    f.invoices.loaded = false;
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Invoice Repository chua load");
    f.invoices.loaded = true;
    f.tickets.loaded = false;
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Ticket Repository chua load");
    f.tickets.loaded = true;
    f.showtimes.loaded = false;
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Showtime Repository chua load");
    f.showtimes.loaded = true;
    f.movies.loaded = false;
    check(f.service.getTotalSales(FROM, TO) == 0 &&
          throwsError([&] { f.service.getTopMovies(FROM, TO, 1); }),
          "Movie Repository chua load: chi chan bao cao phim");
    f.users.findById("USR0002")->setActive(false);
    check(allThrow(f), "Tai khoan vua vo hieu hoa: ca 7 API bi chan");
}

void testCashFlowAndTop()
{
    Fixture f;
    f.login();
    Ledger first;
    first.addTo(f);
    check(f.service.getTotalSales(FROM, TO) == 100 &&
          f.service.getTotalRefund(FROM, TO) == 0 &&
          f.service.getActualRevenue(FROM, TO) == 100 &&
          f.service.getSoldTicketCount(FROM, TO) == 1 &&
          f.service.getCancelledTicketCount(FROM, TO) == 0 &&
          f.service.getMovieRevenue("MOV0001", FROM, TO) == 100,
          "Mot ve SOLD: ca sau chi tieu dong tien va phim");
    auto top = f.service.getTopMovies(FROM, TO, 1);
    check(top.size() == 1 && top[0] == &first.movie,
          "Top mot phim va con tro muon const");
    check(first.invoice.getTotalAmount() == 100 &&
          first.ticket.getStatus() == TicketStatus::SOLD &&
          f.invoices.writes == 0 && f.tickets.writes == 0 &&
          f.movies.writes == 0 && f.showtimes.writes == 0,
          "Bao cao chi doc, khong ghi Repository hoac sua Model");
    check(f.service.getTotalSales("2026-11-29T10:00:00", TO) == 100 &&
          f.service.getTotalSales(FROM, "2026-11-29T10:00:00") == 0 &&
          f.service.getTotalSales(TO, LATER) == 0,
          "Khoang [from,to): biên dau gom, biên cuoi loai");

    Fixture cancelledFixture;
    cancelledFixture.login();
    Ledger cancelled("MOV0002", "INV0002", "2026-11-28T10:00:00",
                     70, TicketStatus::CANCELLED, "2026-11-29T12:00:00", 70,
                     "SHW0002");
    cancelled.addTo(cancelledFixture);
    check(cancelledFixture.service.getTotalSales(FROM, TO) == 0 &&
          cancelledFixture.service.getTotalRefund(FROM, TO) == 70 &&
          cancelledFixture.service.getActualRevenue(FROM, TO) == -70 &&
          cancelledFixture.service.getSoldTicketCount(FROM, TO) == 0 &&
          cancelledFixture.service.getCancelledTicketCount(FROM, TO) == 1 &&
          cancelledFixture.service.getSoldTicketCount("2026-11-28T00:00:00", FROM) == 1 &&
          cancelledFixture.service.getMovieRevenue("MOV0002", "2026-11-28T00:00:00", TO) == 0,
          "Hoan khac ky: doanh thu am, ve ban dem theo hoa don");
    check(cancelledFixture.service.getTotalRefund(FROM, "2026-11-29T12:00:00") == 0 &&
          cancelledFixture.service.getTotalRefund("2026-11-29T12:00:00", TO) == 70,
          "Biên thoi diem huy [from,to)");
    check(cancelledFixture.service.getTopMovies("2026-11-28T00:00:00", TO, 5).empty(),
          "Ve CANCELLED khong xep hang phim");

    Fixture ranking;
    ranking.login();
    Ledger b("MOV0002", "INV0002", "2026-11-29T10:00:00", 40,
             TicketStatus::SOLD, "", 0, "SHW0002");
    Ledger a("MOV0001", "INV0001", "2026-11-29T10:00:00", 40,
             TicketStatus::SOLD, "", 0, "SHW0001", false);
    Ledger zero("MOV0003", "INV0003", "2026-11-29T10:00:00", 0,
                TicketStatus::SOLD, "", 0, "SHW0003");
    b.addTo(ranking);
    a.addTo(ranking);
    zero.addTo(ranking);
    top = ranking.service.getTopMovies(FROM, TO, 2);
    check(top.size() == 2 && top[0] == &a.movie && top[1] == &b.movie,
          "Top hoa doanh thu theo movieId tang, limit 2");
    top = ranking.service.getTopMovies(FROM, TO, 10);
    check(top.size() == 3 && top[2] == &zero.movie &&
          ranking.service.getMovieRevenue("MOV0003", FROM, TO) == 0,
          "Phim co ve gia 0 van xep hang; limit lon hon danh sach");
    check(ranking.service.getMovieRevenue("MOV0001", FROM, TO) == 40 &&
          !a.movie.isActive(),
          "Phim inactive van duoc bao cao lich su");
    Movie noTicket = makeMovie("MOV0004");
    ranking.movies.items.push_back(&noTicket);
    check(ranking.service.getTopMovies(FROM, TO, 10).size() == 3 &&
          ranking.service.getMovieRevenue("MOV0004", FROM, TO) == 0,
          "Phim khong ve khong vao top");
}

void testBrokenLinks()
{
    Fixture f;
    f.login();
    Ledger data;
    data.addTo(f);
    f.tickets.items.clear();
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Ve thieu khoi Ticket Repository bi tu choi");
    f.tickets.items = {&data.ticket};
    f.invoices.items.clear();
    check(throwsError([&] { f.service.getTotalRefund(FROM, TO); }),
          "Ve mo coi khi Invoice Repository rong bi tu choi");
    f.invoices.items = {&data.invoice};
    f.invoices.nullFirst = true;
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Invoice null bi tu choi");
    f.invoices.nullFirst = false;
    f.tickets.nullFirst = true;
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Ticket null bi tu choi");
    f.tickets.nullFirst = false;
    check(data.ticket.linkInvoice(&data.invoice) &&
          data.invoice.getTicketCount() == 1,
          "Model chan lien ket Ticket trung con tro");
    Ticket sameId = makeTicket("TKT0001", "INV0001", "SHW0001", 100);
    f.tickets.items[0] = &sameId;
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Sai con tro Ticket cung ID bi tu choi");
    f.tickets.items[0] = &data.ticket;
    f.showtimes.items.clear();
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Thieu Showtime lien ket bi tu choi");
    f.showtimes.items = {&data.showtime};
    f.movies.items.clear();
    check(throwsError([&] { f.service.getTopMovies(FROM, TO, 1); }) &&
          f.service.getTotalSales(FROM, TO) == 100,
          "Movie thieu: phim throw, bao cao thuong van dung");
    f.movies.items = {&data.movie};
    Showtime replacement("SHW0001", "MOV0001", "ROM0001",
                         "2026-12-05T10:00:00", "2026-12-05T12:00:00",
                         ShowtimeStatus::SCHEDULED);
    f.showtimes.items = {&replacement};
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Sai con tro Showtime cung ID bi tu choi");
    f.showtimes.items = {&data.showtime};
    Movie other = makeMovie("MOV0001");
    f.movies.items = {&other};
    check(throwsError([&] { f.service.getMovieRevenue("MOV0001", FROM, TO); }),
          "Sai lien ket Showtime-Movie cung ID bi tu choi");
    f.movies.items = {&data.movie};
    data.invoice.unlinkTicket(&data.ticket);
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Hoa don rong sau unlink bi tu choi");
}

void testInvalidDataOutsideRange()
{
    Fixture f;
    f.login();
    Ledger good;
    good.addTo(f);
    Invoice bad("INV0009", "SHW0001", "USR0001", "",
                "2020-01-01T10:00:00", 1);
    f.invoices.items.push_back(&bad);
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Hoa don rong ngoai ky van bi tu choi");
    f.invoices.items.pop_back();
    Ticket invalid = makeTicket("TKT0009", "INV0001", "SHW0001",
                                1, static_cast<TicketStatus>(99));
    f.tickets.items.push_back(&invalid);
    check(throwsError([&] { f.service.getTotalSales(FROM, TO); }),
          "Ticket sai ngoai tap lien ket van bi tu choi");
    f.tickets.items.pop_back();
    f.invoices.items.push_back(&bad);
    check(throwsError([&] { f.service.getMovieRevenue("MOV0001", FROM, TO); }),
          "Bao cao phim doi chieu du lieu loi ngoai ky");
}

void testInvalidMoneyAndCancellation()
{
    Fixture f;
    f.login();
    auto invalid = [&](double total, double paid, TicketStatus status,
                       const string& cancelledAt, double refund,
                       const string& by = "USR0001",
                       const string& reason = "Khach yeu cau")
    {
        Movie movie = makeMovie("MOV0001");
        Showtime show("SHW0001", "MOV0001", "ROM0001",
                      "2026-12-05T10:00:00", "2026-12-05T12:00:00",
                      ShowtimeStatus::SCHEDULED);
        Invoice invoice("INV0001", "SHW0001", "USR0001", "",
                        "2026-11-29T10:00:00", total);
        Ticket ticket = makeTicket("TKT0001", "INV0001", "SHW0001",
                                   paid, status, cancelledAt, refund, by, reason);
        show.linkMovie(&movie);
        ticket.linkShowtime(&show);
        ticket.linkInvoice(&invoice);
        f.movies.items = {&movie};
        f.showtimes.items = {&show};
        f.invoices.items = {&invoice};
        f.tickets.items = {&ticket};
        bool result = throwsError([&] { f.service.getTotalSales(FROM, TO); });
        ticket.unlinkReferences();
        invoice.unlinkReferences();
        f.movies.items.clear();
        f.showtimes.items.clear();
        f.invoices.items.clear();
        f.tickets.items.clear();
        return result;
    };
    const double nan = numeric_limits<double>::quiet_NaN();
    const double inf = numeric_limits<double>::infinity();
    check(invalid(nan, 100, TicketStatus::SOLD, "", 0) &&
          invalid(-1, 100, TicketStatus::SOLD, "", 0) &&
          invalid(inf, 100, TicketStatus::SOLD, "", 0),
          "Invoice total NaN, am, infinity bi tu choi");
    check(invalid(100, nan, TicketStatus::SOLD, "", 0) &&
          invalid(100, -1, TicketStatus::SOLD, "", 0) &&
          invalid(100, inf, TicketStatus::SOLD, "", 0),
          "Ticket paid NaN, am, infinity bi tu choi");
    check(invalid(100, 100, TicketStatus::SOLD, "", nan) &&
          invalid(100, 100, TicketStatus::SOLD, "", -1) &&
          invalid(100, 100, TicketStatus::SOLD, "", inf),
          "Ticket refund NaN, am, infinity bi tu choi");
    check(invalid(101, 100, TicketStatus::SOLD, "", 0),
          "Tong paid khong khop Invoice bi tu choi");
    check(invalid(100, 100, TicketStatus::SOLD, "", 1) &&
          invalid(100, 100, static_cast<TicketStatus>(99), "", 0),
          "SOLD co refund va enum sai bi tu choi");
    check(invalid(100, 100, TicketStatus::CANCELLED, "bad", 100) &&
          invalid(100, 100, TicketStatus::CANCELLED, "2026-12-05T10:00:00", 100) &&
          invalid(100, 100, TicketStatus::CANCELLED, "2020-01-01T00:00:00", 100),
          "Thoi diem huy sai, tai gio suat, truoc hoa don bi tu choi");
    check(invalid(100, 100, TicketStatus::CANCELLED, "2026-11-29T11:00:00", 100, "bad") &&
          invalid(100, 100, TicketStatus::CANCELLED, "2026-11-29T11:00:00", 100, "USR0001", "") &&
          invalid(100, 100, TicketStatus::CANCELLED, "2026-11-29T11:00:00", 99),
          "Nguoi huy, ly do, tien hoan sai bi tu choi");
    check(!invalid(100, 100.000001, TicketStatus::SOLD, "", 0) &&
          invalid(100, 100.001, TicketStatus::SOLD, "", 0),
          "Sai so tong nho duoc chap nhan, lon bi tu choi");
}

void testMovieSoldTicketCount()
{
    check((is_same<decltype(declval<ReportService&>().getMovieSoldTicketCount("", FROM, TO)),
                   int>::value), "G03: API tra int");
    Fixture f;
    auto readText = [](const fs::path& path)
    {
        ifstream input(path, ios::binary);
        return string(istreambuf_iterator<char>(input), istreambuf_iterator<char>());
    };
    const string usersTxt = readText(f.files.path("users.txt"));
    const string permissionsTxt = readText(f.files.path("permissions.txt"));
    check(throwsError([&] { f.service.getMovieSoldTicketCount("MOV0001", FROM, TO); }),
          "G03: chua dang nhap bi tu choi");
    Fixture denied("ADMIN|MOVIE_VIEW\nSTAFF|MOVIE_VIEW\n");
    denied.login();
    check(throwsError([&] { denied.service.getMovieSoldTicketCount("MOV0001", FROM, TO); }),
          "G03: thieu REPORT_VIEW bi tu choi");
    f.login("staff");
    Movie empty = makeMovie("MOV0009");
    f.movies.items.push_back(&empty);
    check(f.service.getMovieSoldTicketCount("MOV0009", FROM, TO) == 0,
          "G03: co REPORT_VIEW, phim khong ve tra 0");
    check(throwsError([&] { f.service.getMovieSoldTicketCount("MOV9999", FROM, TO); }),
          "G03: phim khong ton tai nem loi");
    check(throwsError([&] { f.service.getMovieSoldTicketCount("MOV0009", "bad", TO); }) &&
          throwsError([&] { f.service.getMovieSoldTicketCount("MOV0009", FROM, FROM); }) &&
          throwsError([&] { f.service.getMovieSoldTicketCount("MOV0009", TO, FROM); }),
          "G03: khoang sai, bang nhau, dao thu tu bi tu choi");
    auto unloaded = [&](auto& repo)
    {
        repo.loaded = false;
        bool rejected = throwsError([&] {
            f.service.getMovieSoldTicketCount("MOV0009", FROM, TO);
        });
        repo.loaded = true;
        return rejected;
    };
    check(unloaded(f.invoices) && unloaded(f.tickets) &&
          unloaded(f.movies) && unloaded(f.showtimes),
          "G03: tung Repository chua load bi tu choi");

    Ledger base("MOV0001", "INV0001", FROM, 50,
                TicketStatus::SOLD, "", 0, "SHW0001", false);
    Ledger other("MOV0002", "INV0004", "2026-11-29T11:00:00", 40,
                 TicketStatus::SOLD, "", 0, "SHW0002");
    Ledger cancelled("MOV0003", "INV0005", "2026-11-29T12:00:00", 20,
                     TicketStatus::CANCELLED, "2026-11-29T13:00:00", 20,
                     "SHW0003");
    base.addTo(f);
    other.addTo(f);
    cancelled.addTo(f);
    Invoice zeroInvoice("INV0002", "SHW0001", "USR0001", "",
                        "2026-11-29T20:00:00", 0);
    Ticket zeroTicket = makeTicket("TKT0002", "INV0002", "SHW0001", 0);
    Invoice toInvoice("INV0003", "SHW0001", "USR0001", "", TO, 30);
    Ticket toTicket = makeTicket("TKT0003", "INV0003", "SHW0001", 30);
    if (!zeroInvoice.linkShowtime(&base.showtime) ||
        !zeroTicket.linkShowtime(&base.showtime) ||
        !zeroTicket.linkInvoice(&zeroInvoice) ||
        !toInvoice.linkShowtime(&base.showtime) ||
        !toTicket.linkShowtime(&base.showtime) ||
        !toTicket.linkInvoice(&toInvoice))
    {
        throw runtime_error("Khong tao duoc lien ket G03 test");
    }
    f.invoices.items.push_back(&zeroInvoice);
    f.tickets.items.push_back(&zeroTicket);
    f.invoices.items.push_back(&toInvoice);
    f.tickets.items.push_back(&toTicket);
    Seat couple("ROM0001", "A1", 1, 1, SeatType::COUPLE);
    check(base.ticket.linkSeat(&couple) &&
          couple.getSeatType() == SeatType::COUPLE &&
          f.service.getMovieSoldTicketCount("MOV0001", FROM, TO) == 2,
          "G03: phim inactive, ve doi va ve gia 0 moi ve dem mot");
    check(f.service.getMovieSoldTicketCount("MOV0002", FROM, TO) == 1 &&
          f.service.getMovieSoldTicketCount("MOV0003", FROM, TO) == 0 &&
          f.service.getMovieSoldTicketCount("MOV0009", FROM, TO) == 0,
          "G03: chi dem SOLD dung phim, loai CANCELLED va phim khac");
    check(f.service.getMovieSoldTicketCount("MOV0001", FROM, TO) == 2 &&
          f.service.getMovieSoldTicketCount("MOV0001", FROM, "2026-11-29T20:00:00") == 1 &&
          f.service.getMovieSoldTicketCount("MOV0001", TO, LATER) == 1,
          "G03: from tinh, to loai, hoa don tai to thuoc ky sau");
    auto top = f.service.getTopMovies(FROM, TO, 10);
    check(f.service.getMovieRevenue("MOV0001", FROM, TO) == 50 &&
          f.service.getMovieRevenue("MOV0002", FROM, TO) == 40 &&
          top.size() == 2 && top[0] == &base.movie && top[1] == &other.movie &&
          f.service.getMovieSoldTicketCount("MOV0001", FROM, TO) == 2 &&
          f.service.getMovieSoldTicketCount("MOV0002", FROM, TO) == 1,
          "G03: so dem nhat quan voi doanh thu va top phim");
    check(base.ticket.getStatus() == TicketStatus::SOLD &&
          base.invoice.getTotalAmount() == 50 &&
          zeroTicket.getPaidAmount() == 0 &&
          f.invoices.writes == 0 && f.tickets.writes == 0 &&
          f.movies.writes == 0 && f.showtimes.writes == 0 &&
          readText(f.files.path("users.txt")) == usersTxt &&
          readText(f.files.path("permissions.txt")) == permissionsTxt,
          "G03: khong doi Model, khong goi ghi Repository hoac TXT");
    f.users.findById("USR0002")->setActive(false);
    check(throwsError([&] { f.service.getMovieSoldTicketCount("MOV0001", FROM, TO); }),
          "G03: tai khoan vo hieu hoa bi tu choi");
    zeroTicket.unlinkReferences();
    toTicket.unlinkReferences();
    zeroInvoice.unlinkReferences();
    toInvoice.unlinkReferences();
}

void testMovieSoldTicketCountBrokenData()
{
    Fixture f;
    f.login();
    Ledger data;
    data.addTo(f);
    data.ticket.unlinkReferences();
    check(throwsError([&] { f.service.getMovieSoldTicketCount("MOV0001", FROM, TO); }),
          "G03: lien ket ve hong bi tu choi");
    Fixture missing;
    missing.login();
    Ledger linked;
    linked.addTo(missing);
    missing.tickets.items.clear();
    check(throwsError([&] { missing.service.getMovieSoldTicketCount("MOV0001", FROM, TO); }),
          "G03: ve thieu khoi Repository bi tu choi");
    Fixture outside;
    outside.login();
    Ledger good;
    good.addTo(outside);
    Invoice bad("INV0009", "SHW0001", "USR0001", "",
                "2020-01-01T10:00:00", 1);
    outside.invoices.items.push_back(&bad);
    check(throwsError([&] { outside.service.getMovieSoldTicketCount("MOV0001", FROM, TO); }),
          "G03: du lieu loi ngoai ky van bi tu choi");
}

int main()
{
    try
    {
        testPermissionAndInputs();
        testCashFlowAndTop();
        testBrokenLinks();
        testInvalidDataOutsideRange();
        testInvalidMoneyAndCancellation();
        testMovieSoldTicketCount();
        testMovieSoldTicketCountBrokenData();
    }
    catch (const exception& error)
    {
        check(false, string("Ngoai le ngoai du kien: ") + error.what());
    }
    cout << "\nPassed: " << passed << ", Failed: " << failed
         << ", Total: " << passed + failed << endl;
    return failed == 0 ? 0 : 1;
}
