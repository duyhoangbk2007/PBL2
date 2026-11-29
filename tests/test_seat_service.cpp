#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
#include "../src/business/SeatService.h"
#include "../src/data_access/RoomRepository.h"
#include "../src/data_access/SeatRepository.h"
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
              ("pbl2_seat_service_" +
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
    bool load() override { loaded = true; return true; }
    bool save() override { return loaded; }
    bool add(T* item) override { items.push_back(item); return true; }
    bool update(const T&) override { return false; }
    bool removeById(const string&) override { return false; }
    T* findById(const string& id) override
    {
        for (T* item : items)
        {
            if constexpr (is_same<T, Showtime>::value)
            {
                if (item && item->getShowtimeId() == id) return item;
            }
            else
            {
                if (item && item->getTicketId() == id) return item;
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

struct ThrowingSeats : IRepository<Seat>
{
    bool load() override { return true; }
    bool save() override { return true; }
    bool add(Seat*) override { throw runtime_error("Mock add failure"); }
    bool update(const Seat&) override { return false; }
    bool removeById(const string&) override { return false; }
    Seat* findById(const string&) override { return nullptr; }
    Seat* getAt(int) override { return nullptr; }
    int count() override { return 0; }
    bool isLoaded() override { return true; }
};

const string USERS =
    "USR0001|admin|secret|Admin|ADMIN|1\n"
    "USR0002|staff|secret|Staff|STAFF|1\n";
const string RIGHTS =
    "ADMIN|SEAT_VIEW\nADMIN|SEAT_ADD\nADMIN|SEAT_UPDATE\nADMIN|SEAT_DELETE\n"
    "STAFF|SEAT_VIEW\nSTAFF|SEAT_ADD\nSTAFF|SEAT_UPDATE\nSTAFF|SEAT_DELETE\n";
const string ROOMS =
    "ROM0001|Room One|5|5|1\nROM0002|Room Two|5|5|1\n";

struct Fixture
{
    TestFiles files;
    RoomRepository rooms;
    IRepository<Room>& roomInterface;
    SeatRepository seats;
    IRepository<Seat>& seatInterface;
    FakeRepository<Showtime> showtimes;
    FakeRepository<Ticket> tickets;
    UserRepository users;
    RolePermissionRepository permissions;
    AuthService auth;
    SeatService service;

    Fixture(const string& seatData = "", const string& rights = RIGHTS)
        : rooms(files.path("rooms.txt").string()), roomInterface(rooms),
          seats(files.path("seats.txt").string(), roomInterface),
          seatInterface(seats), users(files.path("users.txt").string()),
          permissions(files.path("permissions.txt").string()),
          auth(users, permissions),
          service(seatInterface, showtimes, tickets, auth)
    {
        writeFile(files.path("rooms.txt"), ROOMS);
        writeFile(files.path("seats.txt"), seatData);
        writeFile(files.path("users.txt"), USERS);
        writeFile(files.path("permissions.txt"), rights);
        if (!users.load() || !permissions.load() || !rooms.load())
            throw runtime_error("Khong nap duoc dependency test");
    }
    void login(const string& name = "admin")
    {
        if (!auth.login(name, "secret"))
            throw runtime_error("Khong dang nhap duoc tai khoan test");
    }
};

Ticket makeTicket(const string& id, const string& showtimeId,
                  const string& seatId, TicketStatus status)
{
    const bool cancelled = status == TicketStatus::CANCELLED;
    return Ticket(id, "INV0001", showtimeId, seatId, TicketType::REGULAR,
                  100000, 0, 100000, 0, status,
                  cancelled ? "2026-11-28T10:00:00" : "",
                  cancelled ? "USR0001" : "",
                  cancelled ? "Khach yeu cau" : "", cancelled ? 100000 : 0);
}

void testLoadCrudAndQuery()
{
    check(is_base_of<IRepository<Seat>, SeatRepository>::value &&
          is_constructible<SeatService, IRepository<Seat>&,
                           IRepository<Showtime>&, IRepository<Ticket>&,
                           AuthService&>::value,
          "Constructor DIP/DI qua ba IRepository");
    Fixture f;
    f.login("staff");
    Seat before("ROM0001", "A1", 1, 1, SeatType::STANDARD);
    check(!f.service.save() && !f.service.addSeat(&before),
          "Seat chua load: save va add false");
    check(f.service.load(), "Seat load TXT rieng thanh cong");
    check(f.service.getSeatCount() == 0 && f.service.getSeatAt(0) == nullptr,
          "Truy van danh sach rong");
    Seat* first = new Seat("ROM0001", "A1", 1, 1, SeatType::STANDARD);
    check(f.service.addSeat(first) && first->getRoom() == f.rooms.findById("ROM0001"),
          "Add thanh cong: Repository so huu va lien ket Room");
    check(f.service.findSeatById("ROM0001", "A1") == first &&
          f.service.getSeatAt(0) == first && f.service.getSeatCount() == 1,
          "Tim khoa ghep, getAt va count");
    check(readFile(f.files.path("seats.txt")).empty(), "Add khong tu save");
    check(f.service.save() && readFile(f.files.path("seats.txt")).find("ROM0001|A1") != string::npos,
          "Save ghi TXT khi goi tuong minh");
    Seat* second = new Seat("ROM0002", "A1", 1, 1, SeatType::VIP);
    check(f.service.addSeat(second) && f.service.getSeatCount() == 2 &&
          f.service.findSeatById("ROM0002", "A1") == second,
          "Hai phong co cung seatId");
    Seat* duplicate = new Seat("ROM0001", "A1", 1, 1, SeatType::STANDARD);
    check(!f.service.addSeat(duplicate) && duplicate->getRoom() == nullptr &&
          f.service.getSeatCount() == 2, "Trung khoa ghep: caller giu con tro");
    delete duplicate;
    Seat* absentRoom = new Seat("ROM9999", "B1", 1, 2, SeatType::STANDARD);
    check(!f.service.addSeat(absentRoom) && absentRoom->getRoom() == nullptr,
          "Phong khong ton tai: add false, caller giu con tro");
    delete absentRoom;
    Seat* invalid = new Seat("ROM0001", "", 1, 2, SeatType::STANDARD);
    check(!f.service.addSeat(invalid) && invalid->getRoom() == nullptr,
          "Du lieu ghe khong hop le bi tu choi");
    delete invalid;
    check(!f.service.addSeat(nullptr), "Add nullptr tra false");
    Seat changed("ROM0001", "A1", 1, 1, SeatType::COUPLE);
    check(f.service.updateSeat(changed) && f.seats.findById("ROM0001|A1") == first &&
          first->getSeatType() == SeatType::COUPLE,
          "Update doi loai, giu dia chi va khoa");
    check(!f.service.updateSeat(Seat("ROM0001", "A1", 2, 1, SeatType::VIP)) &&
          !f.service.updateSeat(Seat("ROM0001", "B9", 1, 2, SeatType::VIP)),
          "Update sai hang/cot va ID thieu bi tu choi");
    check(!f.service.updateSeat(Seat("ROM0001", "A1", 1, 1,
                                     static_cast<SeatType>(99))),
          "Update enum ghe sai bi tu choi");
    check(f.service.getSeatAt(-1) == nullptr && f.service.getSeatAt(2) == nullptr &&
          f.service.findSeatById("ROM0001", "B9") == nullptr,
          "Truy van index va khoa khong ton tai");
    check(!f.service.removeSeat("ROM0001", "B9") &&
          f.service.removeSeat("ROM0001", "A1") &&
          f.rooms.findById("ROM0001")->getSeatCount() == 0,
          "Remove ID thieu/ton tai va unlink Room");
    Fixture bad("ROM0001|A1|1|1|UNKNOWN\n");
    check(throwsError([&] { bad.service.load(); }) && !bad.seats.isLoaded(),
          "TXT ghe sai enum: load nem exception, Repository chua load");
}

void testPermissionsAndLoadStates()
{
    Fixture f;
    Seat input("ROM0001", "A1", 1, 1, SeatType::STANDARD);
    check(throwsError([&] { f.service.addSeat(&input); }) &&
          throwsError([&] { f.service.getSeatCount(); }),
          "Chua dang nhap: ADD va VIEW nem exception");
    f.login();
    check(f.service.load(), "Load truoc kiem tra trang thai dependency");
    f.showtimes.loaded = false;
    check(!f.service.addSeat(&input) && !f.service.updateSeat(input) &&
          !f.service.removeSeat("ROM0001", "A1"),
          "Showtime chua load: ba thao tac ghi false");
    check(f.service.getSeatCount() == 0, "Truy van khong phu thuoc Showtime load");
    f.showtimes.loaded = true;
    f.tickets.loaded = false;
    check(!f.service.addSeat(&input) && !f.service.updateSeat(input) &&
          !f.service.removeSeat("ROM0001", "A1"),
          "Ticket chua load: ba thao tac ghi false");
    check(f.service.findSeatById("ROM0001", "A1") == nullptr,
          "Truy van khong phu thuoc Ticket load");

    Fixture denied("", "ADMIN|ROOM_VIEW\nSTAFF|SEAT_VIEW\n");
    denied.login();
    check(denied.service.load(), "ADMIN thieu SEAT permission van load duoc");
    check(throwsError([&] { denied.service.addSeat(&input); }) &&
          throwsError([&] { denied.service.updateSeat(input); }) &&
          throwsError([&] { denied.service.removeSeat("ROM0001", "A1"); }) &&
          throwsError([&] { denied.service.getSeatCount(); }),
          "ADMIN khong mac nhien co ADD/UPDATE/DELETE/VIEW");
    denied.auth.logout();
    denied.login("staff");
    check(denied.service.getSeatCount() == 0 &&
          throwsError([&] { denied.service.addSeat(&input); }),
          "STAFF chi co VIEW, khong duoc ADD");
}

void testHistoryAndCorruption()
{
    Fixture f;
    f.login();
    check(f.service.load(), "Load truoc kiem tra lich su");
    Seat* seat = new Seat("ROM0001", "A1", 1, 1, SeatType::STANDARD);
    check(f.service.addSeat(seat), "Add ghe truoc khi co ve");
    const string start = DateTime::addMinutes(DateTime::getCurrentDateTime(), 120);
    const string end = DateTime::addMinutes(start, 120);
    Showtime future("SHW0001", "MOV0001", "ROM0001", start, end,
                    ShowtimeStatus::SCHEDULED);
    f.showtimes.add(&future);
    Seat* freeSeat = new Seat("ROM0001", "A2", 1, 2, SeatType::STANDARD);
    check(f.service.addSeat(freeSeat), "Suat tuong lai chua ve: cho phep doi so do");
    Ticket sold = makeTicket("TKT0001", "SHW0001", "A1", TicketStatus::SOLD);
    check(sold.linkShowtime(&future) && sold.linkSeat(seat),
          "Tao lien ket Ticket-Showtime-Seat hop le");
    f.tickets.add(&sold);
    Seat* blocked = new Seat("ROM0001", "A3", 1, 3, SeatType::VIP);
    check(!f.service.addSeat(blocked) && blocked->getRoom() == nullptr &&
          !f.service.updateSeat(Seat("ROM0001", "A1", 1, 1, SeatType::VIP)) &&
          !f.service.removeSeat("ROM0001", "A2"),
          "SOLD: khoa add/update/remove so do phong tuong lai");
    check(!f.service.removeSeat("ROM0001", "A1"),
          "SOLD: khong xoa ghe da phat sinh ve");
    delete blocked;
    sold.markCancelled("2026-11-28T10:00:00", "USR0001", "Khach yeu cau");
    check(!f.service.updateSeat(Seat("ROM0001", "A1", 1, 1, SeatType::VIP)),
          "CANCELLED van khoa so do phong tuong lai");
    Seat* otherRoom = new Seat("ROM0002", "A1", 1, 1, SeatType::STANDARD);
    check(f.service.addSeat(otherRoom), "Ve phong khac khong khoa phong nay");
    future.setStatus(ShowtimeStatus::CANCELLED);
    check(f.service.updateSeat(Seat("ROM0001", "A1", 1, 1, SeatType::VIP)) &&
          seat->getSeatType() == SeatType::VIP,
          "Suat da huy: cho phep doi loai ghe co lich su");
    check(!f.service.removeSeat("ROM0001", "A1"),
          "Khong xoa ghe co ve CANCELLED du suat da huy");
    future.setStatus(ShowtimeStatus::SCHEDULED);
    future.setStartAt("2020-01-01T10:00:00");
    future.setEndAt("2020-01-01T12:00:00");
    check(f.service.updateSeat(Seat("ROM0001", "A1", 1, 1, SeatType::COUPLE)) &&
          !f.service.removeSeat("ROM0001", "A1"),
          "Suat da ket thuc: doi loai duoc, xoa ghe lich su bi chan");
    f.tickets.nullFirst = true;
    check(throwsError([&] { f.service.addSeat(freeSeat); }) &&
          f.service.getSeatCount() == 3,
          "Ticket null nem exception, khong thao tac CRUD");
    f.tickets.nullFirst = false;
    f.showtimes.items.clear();
    check(throwsError([&] { f.service.removeSeat("ROM0001", "A2"); }),
          "Thieu Showtime tham chieu nem exception");
    f.showtimes.add(&future);
    sold.unlinkReferences();
    check(throwsError([&] { f.service.removeSeat("ROM0001", "A2"); }),
          "Lien ket Ticket-Showtime sai nem exception");
}

void testFakeAddException()
{
    Fixture f;
    f.login();
    ThrowingSeats fake;
    SeatService service(fake, f.showtimes, f.tickets, f.auth);
    Seat* callerOwned = new Seat("ROM0001", "A1", 1, 1, SeatType::STANDARD);
    check(throwsError([&] { service.addSeat(callerOwned); }) &&
          callerOwned->getRoom() == nullptr && callerOwned->getSeatId() == "A1",
          "Fake add exception: caller van so huu con tro");
    delete callerOwned;
}

int main()
{
    try
    {
        testLoadCrudAndQuery();
        testPermissionsAndLoadStates();
        testHistoryAndCorruption();
        testFakeAddException();
    }
    catch (const exception& error)
    {
        check(false, string("Ngoai le ngoai du kien: ") + error.what());
    }
    cout << "\nPassed: " << passed << ", Failed: " << failed
         << ", Total: " << passed + failed << endl;
    return failed == 0 ? 0 : 1;
}
