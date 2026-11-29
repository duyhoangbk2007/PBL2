#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
#include "../src/business/ShowtimeService.h"
#include "../src/data_access/MovieRepository.h"
#include "../src/data_access/RoomRepository.h"
#include "../src/data_access/ShowtimeRepository.h"
#include "../src/data_access/UserRepository.h"
#include "../src/utils/DateTime.h"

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

string readFile(const fs::path& path)
{
    ifstream in(path, ios::binary);
    return string(istreambuf_iterator<char>(in), istreambuf_iterator<char>());
}

struct TestFiles
{
    fs::path dir;
    TestFiles()
    {
        static int sequence = 0;
        dir = fs::temp_directory_path() /
              ("pbl2_showtime_service_" +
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
struct FakeHistory : IRepository<T>
{
    vector<T*> items;
    bool loaded = true;
    bool nullFirst = false;
    bool load() override { loaded = true; return true; }
    bool save() override { return loaded; }
    bool add(T* item) override { items.push_back(item); return true; }
    bool update(const T&) override { return false; }
    bool removeById(const string&) override { return false; }
    T* findById(const string& id) override
    {
        for (T* item : items)
        {
            if (item == nullptr) continue;
            if constexpr (is_same<T, Ticket>::value)
            {
                if (item->getTicketId() == id) return item;
            }
            else
            {
                if (item->getInvoiceId() == id) return item;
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

struct ThrowingShowtimes : IRepository<Showtime>
{
    bool load() override { return true; }
    bool save() override { return true; }
    bool add(Showtime*) override { throw runtime_error("Mock add failure"); }
    bool update(const Showtime&) override { return false; }
    bool removeById(const string&) override { return false; }
    Showtime* findById(const string&) override { return nullptr; }
    Showtime* getAt(int) override { return nullptr; }
    int count() override { return 0; }
    bool isLoaded() override { return true; }
};

const string MOVIES =
    "MOV0001|First Movie|Action|120|13|2026-01-01|2028-12-31|1\n"
    "MOV0002|Second Movie|Comedy|90|0|2026-01-01|2028-12-31|1\n"
    "MOV0003|Inactive Movie|Drama|100|0|2026-01-01|2028-12-31|0\n"
    "MOV0004|Old Movie|Drama|120|0|2020-01-01|2020-12-31|1\n";
const string ROOMS =
    "ROM0001|Room One|8|12|1\n"
    "ROM0002|Room Two|8|12|1\n"
    "ROM0003|Inactive Room|8|12|0\n";
const string USERS =
    "USR0001|admin|secret|Admin|ADMIN|1\n"
    "USR0002|staff|secret|Staff|STAFF|1\n";
const string RIGHTS =
    "ADMIN|SHOWTIME_VIEW\nADMIN|SHOWTIME_ADD\n"
    "ADMIN|SHOWTIME_UPDATE\nADMIN|SHOWTIME_CANCEL\nADMIN|SHOWTIME_DELETE\n"
    "STAFF|SHOWTIME_VIEW\nSTAFF|SHOWTIME_ADD\n"
    "STAFF|SHOWTIME_UPDATE\nSTAFF|SHOWTIME_CANCEL\nSTAFF|SHOWTIME_DELETE\n";
const string START = "2027-01-10T10:00:00";
const string END = "2027-01-10T12:00:00";

Showtime makeShow(const string& id = "INPUT", const string& movie = "MOV0001",
                  const string& room = "ROM0001", const string& start = START,
                  const string& end = END,
                  ShowtimeStatus status = ShowtimeStatus::SCHEDULED)
{
    return Showtime(id, movie, room, start, end, status);
}

Ticket makeTicket(const string& id, const string& showtimeId, TicketStatus status)
{
    const bool cancelled = status == TicketStatus::CANCELLED;
    return Ticket(id, "INV0001", showtimeId, "A1", TicketType::REGULAR,
                  100000, 0, 100000, 0, status,
                  cancelled ? "2026-11-28T10:00:00" : "",
                  cancelled ? "USR0001" : "",
                  cancelled ? "Khach yeu cau" : "", cancelled ? 100000 : 0);
}

struct Fixture
{
    TestFiles files;
    MovieRepository movies;
    IRepository<Movie>& movieInterface;
    RoomRepository rooms;
    IRepository<Room>& roomInterface;
    ShowtimeRepository showtimes;
    IRepository<Showtime>& showtimeInterface;
    FakeHistory<Ticket> tickets;
    FakeHistory<Invoice> invoices;
    UserRepository users;
    RolePermissionRepository permissions;
    AuthService auth;
    ShowtimeService service;

    Fixture(const string& showData = "", const string& rights = RIGHTS)
        : movies(files.path("movies.txt").string()), movieInterface(movies),
          rooms(files.path("rooms.txt").string()), roomInterface(rooms),
          showtimes(files.path("showtimes.txt").string(), movieInterface,
                    roomInterface), showtimeInterface(showtimes),
          users(files.path("users.txt").string()),
          permissions(files.path("permissions.txt").string()),
          auth(users, permissions),
          service(showtimeInterface, movieInterface, tickets, invoices, auth)
    {
        writeFile(files.path("movies.txt"), MOVIES);
        writeFile(files.path("rooms.txt"), ROOMS);
        writeFile(files.path("showtimes.txt"), showData);
        writeFile(files.path("users.txt"), USERS);
        writeFile(files.path("permissions.txt"), rights);
        if (!movies.load() || !rooms.load() || !users.load() ||
            !permissions.load())
            throw runtime_error("Khong nap duoc dependency test");
    }
    void login(const string& name = "admin")
    {
        if (!auth.login(name, "secret"))
            throw runtime_error("Khong dang nhap duoc tai khoan test");
    }
};

void testLoadPermissionAndQuery()
{
    check(is_constructible<ShowtimeService, IRepository<Showtime>&,
                           IRepository<Movie>&, IRepository<Ticket>&,
                           IRepository<Invoice>&, AuthService&>::value,
          "Constructor DIP/DI qua bon IRepository");
    Fixture f;
    check(!f.service.save() && f.showtimes.count() == 0,
          "Save truoc load false; Repository rong");
    Showtime input = makeShow();
    check(throwsError([&] { f.service.addShowtime(&input); }) &&
          throwsError([&] { f.service.getShowtimeCount(); }),
          "Chua dang nhap: ADD va VIEW nem exception");
    f.login("staff");
    check(!f.service.addShowtime(&input), "Showtime chua load: add false");
    check(f.service.load(), "Load TXT suat rong");
    check(f.service.getShowtimeCount() == 0 &&
          f.service.getShowtimeAt(-1) == nullptr &&
          f.service.findShowtimeById("SHW9999") == nullptr,
          "Query rong va index am");
    check(f.service.save(), "Save sau load thanh cong");
    f.tickets.loaded = false;
    check(!f.service.updateShowtime(input) &&
          !f.service.cancelShowtime("SHW0001") &&
          !f.service.removeShowtime("SHW0001"),
          "Ticket chua load: update/cancel/remove false");
    f.tickets.loaded = true;
    f.invoices.loaded = false;
    check(!f.service.removeShowtime("SHW0001"),
          "Invoice chua load: remove false");
    check(f.service.getShowtimeCount() == 0,
          "Query khong phu thuoc Ticket/Invoice load");
    Fixture bad("SHW0001|MOV0001|ROM0001|wrong|2027-01-10T12:00:00|SCHEDULED\n");
    check(throwsError([&] { bad.service.load(); }) && !bad.showtimes.isLoaded(),
          "TXT suat sai: load nem exception va rollback");

    Fixture denied("", "ADMIN|ROOM_VIEW\nSTAFF|SHOWTIME_VIEW\n");
    denied.login();
    check(denied.service.load(), "ADMIN thieu quyen van load duoc");
    check(throwsError([&] { denied.service.addShowtime(&input); }) &&
          throwsError([&] { denied.service.updateShowtime(input); }) &&
          throwsError([&] { denied.service.cancelShowtime("SHW0001"); }) &&
          throwsError([&] { denied.service.removeShowtime("SHW0001"); }) &&
          throwsError([&] { denied.service.getShowtimeCount(); }),
          "ADMIN khong mac nhien co ADD/UPDATE/CANCEL/DELETE/VIEW");
    denied.auth.logout();
    denied.login("staff");
    check(denied.service.getShowtimeCount() == 0 &&
          throwsError([&] { denied.service.addShowtime(&input); }),
          "STAFF chi co VIEW, khong duoc ADD");
}

void testAddAndSchedule()
{
    Fixture f;
    f.login();
    check(f.service.load(), "Load truoc add");
    Showtime input = makeShow("SHW9999");
    check(f.service.addShowtime(&input), "Add suat hop le");
    const Showtime* first = f.service.findShowtimeById("SHW0001");
    check(first && first->getMovie() == f.movies.findById("MOV0001") &&
          first->getRoom() == f.rooms.findById("ROM0001"),
          "Sinh ID SHW va lien ket Movie/Room");
    check(input.getShowtimeId() == "SHW9999" && input.getMovie() == nullptr,
          "Add khong doi input va khong lay quyen so huu input");
    check(f.service.getShowtimeAt(0) == first &&
          f.service.getShowtimeAt(1) == nullptr && f.service.getShowtimeCount() == 1,
          "getAt/count sau add");
    check(readFile(f.files.path("showtimes.txt")).empty(),
          "Add khong tu dong save");
    check(f.service.save() && readFile(f.files.path("showtimes.txt")).find("SHW0001") != string::npos,
          "Save tuong minh ghi TXT");
    check(!f.service.addShowtime(nullptr), "Add nullptr false");
    Showtime cancelled = makeShow("", "MOV0001", "ROM0002", START, END,
                                  ShowtimeStatus::CANCELLED);
    check(!f.service.addShowtime(&cancelled), "Add trang thai CANCELLED false");
    Showtime oldMovie = makeShow("", "MOV0004", "ROM0002");
    check(!f.service.addShowtime(&oldMovie), "Add ngoai lich phat hanh false");
    Showtime past = makeShow("", "MOV0001", "ROM0002",
                             "2020-01-10T10:00:00", "2020-01-10T12:00:00");
    check(!f.service.addShowtime(&past), "Add suat qua khu false");
    Showtime wrongEnd = makeShow("", "MOV0001", "ROM0002", START,
                                 "2027-01-10T11:00:00");
    check(!f.service.addShowtime(&wrongEnd), "Add end khong khop thoi luong false");
    Showtime inactiveMovie = makeShow("", "MOV0003", "ROM0002", START,
                                      "2027-01-10T11:40:00");
    check(!f.service.addShowtime(&inactiveMovie), "Phim inactive bi Repository tu choi");
    Showtime inactiveRoom = makeShow("", "MOV0001", "ROM0003");
    check(!f.service.addShowtime(&inactiveRoom), "Phong inactive bi Repository tu choi");
    Showtime overlap = makeShow("", "MOV0001", "ROM0001",
                                "2027-01-10T11:00:00", "2027-01-10T13:00:00");
    check(!f.service.addShowtime(&overlap), "Trung lich cung phong bi tu choi");
    Showtime shortBreak = makeShow("", "MOV0002", "ROM0001",
                                   "2027-01-10T12:14:00", "2027-01-10T13:44:00");
    check(!f.service.addShowtime(&shortBreak), "Khoang nghi 14 phut bi tu choi");
    Showtime enoughBreak = makeShow("", "MOV0002", "ROM0001",
                                    "2027-01-10T12:15:00", "2027-01-10T13:45:00");
    check(f.service.addShowtime(&enoughBreak) &&
          f.service.findShowtimeById("SHW0002") != nullptr,
          "Khoang nghi 15 phut duoc chap nhan");
}

void testUpdateCancelRemoveAndHistory()
{
    Fixture f;
    f.login();
    check(f.service.load(), "Load truoc update/cancel/remove");
    Showtime input = makeShow();
    check(f.service.addShowtime(&input), "Add suat de thao tac");
    Showtime* current = f.showtimes.findById("SHW0001");
    Showtime moved = makeShow("SHW0001", "MOV0002", "ROM0002",
                              "2027-01-10T15:00:00", "2027-01-10T16:30:00");
    check(f.service.updateShowtime(moved) && current == f.showtimes.findById("SHW0001") &&
          current->getMovieId() == "MOV0002" && current->getRoomId() == "ROM0002" &&
          current->getMovie() == f.movies.findById("MOV0002"),
          "Update doi phim/phong giu dia chi va lien ket");
    check(!f.service.updateShowtime(makeShow("SHW0001", "MOV0002", "ROM0002",
                                              "2020-01-10T10:00:00", "2020-01-10T11:30:00")),
          "Update suat moi da bat dau bi tu choi");
    check(!f.service.updateShowtime(makeShow("SHW0001", "MOV0002", "ROM0002",
                                              "2027-01-10T15:00:00", "2027-01-10T16:30:00",
                                              ShowtimeStatus::CANCELLED)),
          "Update khong duoc doi status truc tiep");
    Ticket sold = makeTicket("TKT0001", "SHW0001", TicketStatus::SOLD);
    check(sold.linkShowtime(current), "Lien ket ve SOLD voi suat");
    f.tickets.add(&sold);
    check(!f.service.updateShowtime(moved) && !f.service.cancelShowtime("SHW0001") &&
          !f.service.removeShowtime("SHW0001"),
          "Ve SOLD chan update/no-op, cancel va remove");
    sold.markCancelled("2026-11-28T10:00:00", "USR0001", "Khach yeu cau");
    check(!f.service.updateShowtime(moved) && !f.service.removeShowtime("SHW0001"),
          "Ve CANCELLED van chan update va remove");
    check(f.service.cancelShowtime("SHW0001") &&
          current->getStatus() == ShowtimeStatus::CANCELLED &&
          current->getMovieId() == "MOV0002" && current->getRoomId() == "ROM0002" &&
          current->getStartAt() == "2027-01-10T15:00:00" &&
          current->getMovie() == f.movies.findById("MOV0002") &&
          sold.getStatus() == TicketStatus::CANCELLED,
          "Toan ve da huy: cancel giu thong tin/lien ket, khong huy ve them");
    check(!f.service.cancelShowtime("SHW0001") &&
          !f.service.updateShowtime(moved),
          "Suat da huy: khong cancel lai hoac update");
    f.tickets.items.clear();
    Invoice invoice("INV0001", "SHW0001", "USR0001", "",
                    "2026-11-28T10:00:00", 100000);
    check(invoice.linkShowtime(current), "Lien ket Invoice voi suat");
    f.invoices.add(&invoice);
    check(!f.service.removeShowtime("SHW0001"),
          "Chi co Invoice: khong xoa suat");
    f.invoices.items.clear();
    invoice.unlinkReferences();
    sold.unlinkReferences();
    check(f.service.removeShowtime("SHW0001") &&
          f.service.findShowtimeById("SHW0001") == nullptr,
          "Suat da huy khong lich su: remove thanh cong");

    Fixture older;
    older.login();
    check(older.service.load(), "Load fixture suat da bat dau");
    Showtime* old = new Showtime("SHW0001", "MOV0001", "ROM0001",
                                 "2020-01-10T10:00:00", "2020-01-10T12:00:00",
                                 ShowtimeStatus::SCHEDULED);
    check(older.showtimes.add(old), "Repository nhan suat qua khu de kiem tra Service");
    check(!older.service.updateShowtime(*old) &&
          !older.service.cancelShowtime("SHW0001") &&
          older.service.removeShowtime("SHW0001"),
          "Suat da bat dau: chan update/cancel, cho remove neu khong lich su");
}

void testCorruptionAndException()
{
    Fixture f;
    f.login();
    check(f.service.load(), "Load truoc test du lieu loi");
    Showtime input = makeShow();
    check(f.service.addShowtime(&input), "Add suat truoc du lieu loi");
    Showtime* current = f.showtimes.findById("SHW0001");
    Ticket ticket = makeTicket("TKT0001", "SHW0001", TicketStatus::SOLD);
    f.tickets.add(&ticket);
    f.tickets.nullFirst = true;
    check(throwsError([&] { f.service.cancelShowtime("SHW0001"); }) &&
          current->getStatus() == ShowtimeStatus::SCHEDULED,
          "Ticket null: exception, khong doi trang thai");
    f.tickets.nullFirst = false;
    check(throwsError([&] { f.service.removeShowtime("SHW0001"); }),
          "Lien ket Ticket-Showtime thieu: exception");
    check(ticket.linkShowtime(current), "Lien ket Ticket hop le de test enum");
    Ticket badStatus("TKT0002", "INV0001", "SHW0001", "A2",
                     TicketType::REGULAR, 100000, 0, 100000, 0,
                     static_cast<TicketStatus>(99), "", "", "", 0);
    check(badStatus.linkShowtime(current), "Tao ve enum sai qua fake Repository");
    f.tickets.items.insert(f.tickets.items.begin(), &badStatus);
    check(throwsError([&] { f.service.cancelShowtime("SHW0001"); }) &&
          current->getStatus() == ShowtimeStatus::SCHEDULED,
          "Trang thai Ticket sai: cancel nem exception, suat khong doi");
    f.tickets.items.erase(f.tickets.items.begin());
    badStatus.unlinkReferences();
    ticket.markCancelled("2026-11-28T10:00:00", "USR0001", "Khach yeu cau");
    check(f.service.cancelShowtime("SHW0001"), "Ve CANCELLED hop le cho cancel");
    ticket.unlinkReferences();
    f.tickets.items.clear();
    Invoice invoice("INV0001", "SHW0001", "USR0001", "",
                    "2026-11-28T10:00:00", 100000);
    f.invoices.add(&invoice);
    f.invoices.nullFirst = true;
    check(throwsError([&] { f.service.removeShowtime("SHW0001"); }),
          "Invoice null: exception, khong xoa");
    f.invoices.nullFirst = false;
    check(throwsError([&] { f.service.removeShowtime("SHW0001"); }),
          "Invoice chua lien ket: exception");

    ThrowingShowtimes fake;
    ShowtimeService fakeService(fake, f.movieInterface, f.tickets, f.invoices, f.auth);
    Showtime caller = makeShow("INPUT", "MOV0001", "ROM0002",
                               "2027-01-11T10:00:00", "2027-01-11T12:00:00");
    check(throwsError([&] { fakeService.addShowtime(&caller); }) &&
          caller.getShowtimeId() == "INPUT" && caller.getMovie() == nullptr,
          "Fake add exception: input va quyen so huu giu nguyen");
}

int main()
{
    try
    {
        testLoadPermissionAndQuery();
        testAddAndSchedule();
        testUpdateCancelRemoveAndHistory();
        testCorruptionAndException();
    }
    catch (const exception& error)
    {
        check(false, string("Ngoai le ngoai du kien: ") + error.what());
    }
    cout << "\nPassed: " << passed << ", Failed: " << failed
         << ", Total: " << passed + failed << endl;
    return failed == 0 ? 0 : 1;
}
