#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "../src/business/BookingService.h"
#include "../src/data_access/MovieRepository.h"
#include "../src/data_access/RoomRepository.h"
#include "../src/data_access/SeatRepository.h"
#include "../src/data_access/ShowtimeRepository.h"
#include "../src/data_access/UserRepository.h"
#include "../src/data_access/MemberRepository.h"
#include "../src/data_access/InvoiceRepository.h"
#include "../src/data_access/TicketRepository.h"
#include "../src/data_access/RolePermissionRepository.h"
#include "../src/data_access/PricingRepository.h"

using namespace std;
namespace fs = std::filesystem;

int passed = 0;
int failed = 0;

void check(bool condition, const string& name)
{
    cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
    (condition ? passed : failed)++;
}

template <typename Action>
bool throwsError(Action action)
{
    try { action(); }
    catch (const exception&) { return true; }
    return false;
}

void writeFile(const string& name, const string& contents)
{
    ofstream output(name, ios::binary);
    if (!output || !(output << contents))
    {
        throw runtime_error("Khong ghi duoc file test: " + name);
    }
}

string readFile(const string& name)
{
    ifstream input(name, ios::binary);
    return string(istreambuf_iterator<char>(input), istreambuf_iterator<char>());
}

void prepare()
{
    writeFile("movies.txt", "MOV0001|Phim|Action|120|13|2090-01-01|2099-12-31|1\n");
    writeFile("rooms.txt", "ROM0001|Phong|4|4|1\n");
    writeFile("seats.txt", "ROM0001|A01|1|1|STANDARD\nROM0001|A02|1|2|STANDARD\nROM0001|A03|1|3|VIP\n");
    writeFile("shows.txt", "SHW0001|MOV0001|ROM0001|2099-01-01T10:00:00|2099-01-01T12:00:00|SCHEDULED\n");
    writeFile("users.txt", "USR0001|staff|123456|Staff Test|STAFF|1\nUSR0002|admin|123456|Admin Test|ADMIN|1\n");
    writeFile("members.txt", "MEM0001|Member Test|0912345678|0\n");
    writeFile("invoices.txt", "");
    writeFile("tickets.txt", "");
    writeFile("permissions.txt", "STAFF|TICKET_SELL\nSTAFF|TICKET_CANCEL\nSTAFF|PRICING_VIEW\nADMIN|TICKET_SELL\n");
    writeFile("pricing.txt", "STANDARD|75000\nVIP|100000\nCOUPLE|160000\nSTUDENT_DISCOUNT|10\nMEMBER_DISCOUNT|0\n");
}

struct Fixture
{
    MovieRepository movies{"movies.txt"};
    RoomRepository rooms{"rooms.txt"};
    SeatRepository seats{"seats.txt", rooms};
    ShowtimeRepository shows{"shows.txt", movies, rooms};
    UserRepository users{"users.txt"};
    MemberRepository members{"members.txt"};
    InvoiceRepository invoices{"invoices.txt", shows, users, members};
    TicketRepository tickets{"tickets.txt", shows, seats, invoices};
    RolePermissionRepository permissions{"permissions.txt"};
    PricingRepository prices{"pricing.txt"};
    AuthService auth{users, permissions};
    PricingService pricing{prices, auth};
    BookingService booking{shows, seats, tickets, invoices, members, pricing, auth};

    void load()
    {
        if (!(movies.load() && rooms.load() && seats.load() && shows.load() &&
              users.load() && members.load() && invoices.load() && tickets.load() &&
              permissions.load() && prices.load()))
        {
            throw runtime_error("Khong nap duoc fixture");
        }
    }
};

struct FailingTicketRepository : IRepository<Ticket>
{
    TicketRepository& base;
    int adds = 0;
    int saves = 0;
    explicit FailingTicketRepository(TicketRepository& repository) : base(repository) {}
    bool load() override { return base.load(); }
    bool save() override { saves++; return base.save(); }
    bool add(Ticket* ticket) override
    {
        adds++;
        return adds == 2 ? false : base.add(ticket);
    }
    bool update(const Ticket& ticket) override { return base.update(ticket); }
    bool removeById(const string& id) override { return base.removeById(id); }
    Ticket* findById(const string& id) override { return base.findById(id); }
    Ticket* getAt(int index) override { return base.getAt(index); }
    int count() override { return base.count(); }
    bool isLoaded() override { return base.isLoaded(); }
};

void testBooking()
{
    prepare();
    Fixture f;
    f.load();
    vector<BookingItem> items{{"A01", TicketType::REGULAR}, {"A02", TicketType::REGULAR}};
    BookingSummary summary;
    string invoiceId = "old";

    check(throwsError([&] { f.booking.calculateBooking("SHW0001", items, "", summary); }),
          "Chua dang nhap bi tu choi");
    check(f.auth.login("admin", "123456"), "Dang nhap Admin");
    check(throwsError([&] { f.booking.calculateBooking("SHW0001", items, "", summary); }),
          "Thieu PRICING_VIEW bi tu choi");
    f.auth.logout();
    check(f.auth.login("staff", "123456"), "Dang nhap Staff");
    check(f.booking.getAvailableSeats("SHW0001").size() == 3, "Ba ghe trong");
    check(!f.booking.calculateBooking("SHW9999", items, "", summary), "Suat chieu khong ton tai");
    check(!f.booking.calculateBooking("SHW0001", {{"A99", TicketType::REGULAR}}, "", summary),
          "Ghe khong ton tai");
    check(!f.booking.calculateBooking("SHW0001", {{"A01", TicketType::REGULAR}, {"A01", TicketType::STUDENT}}, "", summary),
          "Khong chon trung ghe");
    check(!f.booking.calculateBooking("SHW0001", items, "MEM9999", summary), "Member khong ton tai");
    check(f.booking.calculateBooking("SHW0001", items, "MEM0001", summary) &&
          summary.totalAmount == 150000 && summary.earnedPoints == 14, "Tinh tong tien va diem");
    check(f.booking.calculateBooking("SHW0001", {{"A03", TicketType::STUDENT}}, "", summary) &&
          summary.totalAmount == 90000 && summary.earnedPoints == 0, "Giam gia Student khong co Member");
    check(!f.booking.createBooking("SHW0001", items, "MEM0001", false, true, invoiceId) && invoiceId.empty(),
          "Chua xac nhan tuoi");
    check(!f.booking.createBooking("SHW0001", items, "MEM0001", true, false, invoiceId),
          "Chua xac nhan thanh toan");
    check(f.booking.createBooking("SHW0001", items, "MEM0001", true, true, invoiceId) &&
          invoiceId == "INV0001", "Ban hai ve");
    check(f.invoices.count() == 1 && f.tickets.count() == 2 &&
          f.invoices.findById(invoiceId)->getTicketCount() == 2, "Lien ket Invoice va Ticket");
    check(f.members.findById("MEM0001")->getPoints() == 14, "Cong diem Member");
    check(f.booking.getAvailableSeats("SHW0001").size() == 1, "Ghe da ban khong con trong");
    check(!f.booking.createBooking("SHW0001", {{"A01", TicketType::REGULAR}}, "", true, true, invoiceId),
          "Khong ban trung ghe");
    check(readFile("invoices.txt").empty() && readFile("tickets.txt").empty() &&
          readFile("members.txt").find("|0\n") != string::npos, "Ban ve khong tu ghi TXT");
    check(!f.booking.cancelTicket("TKT0001", "Hoan ve", false), "Chua xac nhan hoan tien");
    check(!f.booking.cancelTicket("TKT0001", "", true), "Ly do huy khong hop le");
    check(f.booking.cancelTicket("TKT0001", "Hoan ve", true), "Huy ve SOLD");
    check(f.tickets.findById("TKT0001")->getStatus() == TicketStatus::CANCELLED &&
          f.tickets.findById("TKT0001")->getRefundAmount() == 75000, "Hoan dung tien ve");
    check(f.members.findById("MEM0001")->getPoints() == 7 &&
          f.invoices.findById("INV0001")->getTotalAmount() == 150000, "Thu hoi diem va giu tong Invoice");
    check(!f.booking.cancelTicket("TKT0001", "Hoan ve", true), "Khong huy lai ve CANCELLED");
    check(f.booking.getAvailableSeats("SHW0001").size() == 2, "Ghe mo lai sau huy");
    check(readFile("tickets.txt").empty() && readFile("members.txt").find("|0\n") != string::npos,
          "Huy ve khong tu ghi TXT");
    f.auth.logout();
    check(throwsError([&] { f.booking.cancelTicket("TKT0002", "Hoan ve", true); }),
          "Chua dang nhap khong duoc huy");
}

void testRollback()
{
    prepare();
    Fixture f;
    f.load();
    check(f.auth.login("staff", "123456"), "Dang nhap cho rollback");
    FailingTicketRepository failing(f.tickets);
    BookingService booking(f.shows, f.seats, failing, f.invoices, f.members, f.pricing, f.auth);
    string invoiceId;
    check(!booking.createBooking("SHW0001",
                                 {{"A01", TicketType::REGULAR}, {"A02", TicketType::REGULAR}},
                                 "MEM0001", true, true, invoiceId),
          "Ticket thu hai that bai");
    check(f.invoices.count() == 0 && f.tickets.count() == 0 && invoiceId.empty(),
          "Rollback Invoice va Ticket trong RAM");
    check(f.members.findById("MEM0001")->getPoints() == 0,
          "Khong cong diem khi rollback");
    check(failing.saves == 0 && readFile("invoices.txt").empty() &&
          readFile("tickets.txt").empty(), "Rollback khong goi save");
}

int main()
{
    fs::path old = fs::current_path();
    fs::path dir = fs::temp_directory_path() /
        ("pbl2_booking_simple_" + to_string(chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    fs::current_path(dir);
    try { testBooking(); testRollback(); }
    catch (const exception& error) { cerr << "[ERROR] " << error.what() << '\n'; failed++; }
    fs::current_path(old);
    fs::remove_all(dir);
    cout << "Passed: " << passed << "\nFailed: " << failed << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
