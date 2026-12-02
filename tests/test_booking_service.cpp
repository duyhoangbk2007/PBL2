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

template <typename T>
struct BookingRepoProxy : IRepository<T>
{
    IRepository<T>& base;
    bool reportLoaded = true;
    int writes = 0;
    explicit BookingRepoProxy(IRepository<T>& repository) : base(repository) {}
    bool load() override { return base.load(); }
    bool save() override { writes++; return base.save(); }
    bool add(T* item) override { writes++; return base.add(item); }
    bool update(const T& item) override { writes++; return base.update(item); }
    bool removeById(const string& id) override { writes++; return base.removeById(id); }
    T* findById(const string& id) override { return base.findById(id); }
    T* getAt(int index) override { return base.getAt(index); }
    int count() override { return base.count(); }
    bool isLoaded() override { return reportLoaded && base.isLoaded(); }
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

void testCancellationPreview()
{
    prepare();
    Fixture f;
    f.load();
    CancellationSummary result;
    check(throwsError([&] { f.booking.previewCancellation("TKT0001", result); }) &&
          result.ticket == nullptr && !result.canCancel &&
          result.refundAmount == 0 && result.revokedPoints == 0,
          "G02: chua dang nhap, summary mac dinh");
    check(f.auth.login("admin", "123456") &&
          throwsError([&] { f.booking.previewCancellation("TKT0001", result); }) &&
          result.ticket == nullptr, "G02: thieu TICKET_CANCEL");
    f.auth.logout();
    check(f.auth.login("staff", "123456"), "G02: dang nhap co TICKET_CANCEL");

    BookingRepoProxy<Showtime> shows(f.shows);
    BookingRepoProxy<Seat> seats(f.seats);
    BookingRepoProxy<Ticket> tickets(f.tickets);
    BookingRepoProxy<Invoice> invoices(f.invoices);
    BookingRepoProxy<Member> members(f.members);
    BookingService preview(shows, seats, tickets, invoices, members, f.pricing, f.auth);

    auto isReset = [&]
    {
        return result.ticket == nullptr && !result.canCancel &&
               result.refundAmount == 0 && result.revokedPoints == 0;
    };
    result.canCancel = true;
    result.refundAmount = 123;
    result.revokedPoints = 9;
    check(!preview.previewCancellation("TKT9999", result) && isReset(),
          "G02: ve khong ton tai va reset summary");
    auto unloaded = [&](auto& repo)
    {
        result.refundAmount = 123;
        repo.reportLoaded = false;
        bool rejected = !preview.previewCancellation("TKT0001", result) && isReset();
        repo.reportLoaded = true;
        return rejected;
    };
    check(unloaded(shows) && unloaded(seats) && unloaded(tickets) &&
          unloaded(invoices) && unloaded(members),
          "G02: moi Repository chua load tra false va reset summary");

    string invoiceId;
    check(f.booking.createBooking("SHW0001", {{"A01", TicketType::REGULAR}},
                                  "MEM0001", true, true, invoiceId),
          "G02: tao ve co Member");
    Ticket* memberTicket = f.tickets.findById("TKT0001");
    Invoice* memberInvoice = f.invoices.findById(invoiceId);
    Member* member = f.members.findById("MEM0001");
    check(memberTicket != nullptr && memberInvoice != nullptr && member != nullptr,
          "G02: fixture co Ticket, Invoice, Member");
    const string invoicesBefore = readFile("invoices.txt");
    const string ticketsBefore = readFile("tickets.txt");
    const string membersBefore = readFile("members.txt");
    const TicketStatus statusBefore = memberTicket->getStatus();
    const double refundBefore = memberTicket->getRefundAmount();
    const double totalBefore = memberInvoice->getTotalAmount();
    const int pointsBefore = member->getPoints();
    check(preview.previewCancellation("TKT0001", result) &&
          result.ticket == memberTicket && result.canCancel &&
          result.refundAmount == memberTicket->getPaidAmount() &&
          result.revokedPoints == memberTicket->getPointsEarned() &&
          result.revokedPoints > 0,
          "G02: ve co Member tra tien hoan va diem thu hoi dung");
    check(memberTicket->getStatus() == statusBefore &&
          memberTicket->getRefundAmount() == refundBefore &&
          memberInvoice->getTotalAmount() == totalBefore &&
          member->getPoints() == pointsBefore &&
          shows.writes == 0 && seats.writes == 0 && tickets.writes == 0 &&
          invoices.writes == 0 && members.writes == 0 &&
          readFile("invoices.txt") == invoicesBefore &&
          readFile("tickets.txt") == ticketsBefore &&
          readFile("members.txt") == membersBefore,
          "G02: preview khong doi RAM, khong goi ghi, khong ghi TXT");
    check(!preview.previewCancellation("TKT9999", result) && isReset(),
          "G02: dung lai summary khong giu ve cu");

    string guestInvoiceId;
    check(f.booking.createBooking("SHW0001", {{"A02", TicketType::REGULAR}},
                                  "", true, true, guestInvoiceId),
          "G02: tao ve khong Member");
    Ticket* guestTicket = f.tickets.findById("TKT0002");
    check(guestTicket != nullptr &&
          preview.previewCancellation("TKT0002", result) &&
          result.ticket == guestTicket && result.canCancel &&
          result.refundAmount == guestTicket->getPaidAmount() &&
          result.revokedPoints == 0,
          "G02: ve khong Member hoan tien, khong thu diem");

    member->setPoints(0);
    check(preview.previewCancellation("TKT0001", result) &&
          result.ticket == memberTicket && !result.canCancel &&
          result.refundAmount == 0 && result.revokedPoints == 0 &&
          !f.booking.cancelTicket("TKT0001", "Hoan ve", true) &&
          memberTicket->getStatus() == TicketStatus::SOLD,
          "G02: thieu diem sau preview, cancelTicket kiem tra lai");
    member->setPoints(pointsBefore);
    check(f.booking.cancelTicket("TKT0002", "Hoan ve", true) &&
          preview.previewCancellation("TKT0002", result) &&
          result.ticket == guestTicket && !result.canCancel &&
          result.refundAmount == 0 && result.revokedPoints == 0 &&
          !f.booking.cancelTicket("TKT0002", "Hoan ve", true),
          "G02: ve CANCELLED hop le nhung khong huy lai");
    Showtime* show = f.shows.findById("SHW0001");
    show->setStartAt("2020-01-01T10:00:00");
    check(preview.previewCancellation("TKT0001", result) &&
          result.ticket == memberTicket && !result.canCancel &&
          result.refundAmount == 0 && result.revokedPoints == 0 &&
          !f.booking.cancelTicket("TKT0001", "Hoan ve", true),
          "G02: suat da bat dau, khong huy dua tren preview cu");
    show->setStartAt("2099-01-01T10:00:00");
    check(!f.booking.cancelTicket("TKT0001", "Hoan ve", false) &&
          !f.booking.cancelTicket("TKT0001", "", true) &&
          !f.booking.cancelTicket("TKT9999", "Hoan ve", true) &&
          memberTicket->getStatus() == TicketStatus::SOLD,
          "G02: cancelTicket giu cac nhanh false cu");
    check(f.booking.cancelTicket("TKT0001", "Hoan ve", true) &&
          memberTicket->getStatus() == TicketStatus::CANCELLED &&
          memberTicket->getRefundAmount() == memberTicket->getPaidAmount() &&
          member->getPoints() == 0 &&
          memberInvoice->getTotalAmount() == totalBefore,
          "G02: huy that van hoan tien, thu diem, giu Invoice");
    check(readFile("tickets.txt") == ticketsBefore,
          "G02: huy that khong tu ghi TXT");
}

void testCancellationBrokenLink()
{
    prepare();
    Fixture f;
    f.load();
    check(f.auth.login("staff", "123456"), "G02: dang nhap test lien ket hong");
    string invoiceId;
    check(f.booking.createBooking("SHW0001", {{"A01", TicketType::REGULAR}},
                                  "", true, true, invoiceId),
          "G02: tao ve de kiem tra lien ket");
    Ticket* ticket = f.tickets.findById("TKT0001");
    CancellationSummary summary;
    check(ticket != nullptr && f.booking.previewCancellation("TKT0001", summary) &&
          summary.ticket == ticket && summary.canCancel,
          "G02: preview truoc khi lien ket hong");
    const string ticketFile = readFile("tickets.txt");
    const string invoiceFile = readFile("invoices.txt");
    ticket->unlinkReferences();
    check(!f.booking.previewCancellation("TKT0001", summary) &&
          summary.ticket == nullptr && !summary.canCancel &&
          summary.refundAmount == 0 && summary.revokedPoints == 0,
          "G02: lien ket hong tra false, reset summary, khong lo con tro");
    check(!f.booking.cancelTicket("TKT0001", "Hoan ve", true) &&
          ticket->getStatus() == TicketStatus::SOLD &&
          readFile("tickets.txt") == ticketFile &&
          readFile("invoices.txt") == invoiceFile,
          "G02: cancelTicket giu false voi lien ket hong, khong ghi TXT");
}

int main()
{
    fs::path old = fs::current_path();
    fs::path dir = fs::temp_directory_path() /
        ("pbl2_booking_simple_" + to_string(chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    fs::current_path(dir);
    try { testBooking(); testRollback(); testCancellationPreview(); testCancellationBrokenLink(); }
    catch (const exception& error) { cerr << "[ERROR] " << error.what() << '\n'; failed++; }
    fs::current_path(old);
    fs::remove_all(dir);
    cout << "Passed: " << passed << "\nFailed: " << failed << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
