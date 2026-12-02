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
#include "../src/business/InvoiceService.h"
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

struct TestFiles
{
    fs::path dir;
    TestFiles()
    {
        static int sequence = 0;
        dir = fs::temp_directory_path() /
              ("pbl2_invoice_service_" +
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
            else
            {
                if (item->getTicketId() == id) return item;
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

const string USERS =
    "USR0001|admin|secret|Admin|ADMIN|1\n"
    "USR0002|staff|secret|Staff|STAFF|1\n";

struct Fixture
{
    TestFiles files;
    UserRepository users;
    RolePermissionRepository permissions;
    AuthService auth;
    FakeHistory<Invoice> invoices;
    FakeHistory<Ticket> tickets;
    IRepository<Invoice>& invoiceInterface;
    IRepository<Ticket>& ticketInterface;
    InvoiceService service;

    Fixture(const string& rights)
        : users(files.path("users.txt").string()),
          permissions(files.path("permissions.txt").string()),
          auth(users, permissions),
          invoiceInterface(invoices), ticketInterface(tickets),
          service(invoiceInterface, ticketInterface, auth)
    {
        writeFile(files.path("users.txt"), USERS);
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

const string OWN = "ADMIN|INVOICE_VIEW_OWN\nSTAFF|INVOICE_VIEW_OWN\n";
const string ALL = "ADMIN|INVOICE_VIEW_ALL\nSTAFF|INVOICE_VIEW_ALL\n";
const string BOTH =
    "ADMIN|INVOICE_VIEW_OWN\nADMIN|INVOICE_VIEW_ALL\n"
    "STAFF|INVOICE_VIEW_OWN\nSTAFF|INVOICE_VIEW_ALL\n";

Ticket makeTicket(const string& id, const string& invoiceId, double paid,
                  TicketStatus status = TicketStatus::SOLD, double refund = 0,
                  const string& showtimeId = "SHW0001")
{
    return Ticket(id, invoiceId, showtimeId, "A1", TicketType::REGULAR,
                  paid, 0, paid, 0, status, "", "", "", refund);
}

void testApiAndPermission()
{
    check((is_constructible<InvoiceService, IRepository<Invoice>&,
                            IRepository<Ticket>&, AuthService&>::value),
          "Constructor DIP va DI qua hai IRepository");
    check((is_same<decltype(declval<InvoiceService&>().findInvoiceById("")),
                   const Invoice*>::value &&
           is_same<decltype(declval<InvoiceService&>().getInvoiceHistory("", "")),
                   vector<const Invoice*>>::value),
          "API tra con tro Invoice const");
    Fixture f(BOTH);
    Invoice own("INV0001", "SHW0001", "USR0001", "", "2026-11-29T10:00:00", 10);
    f.invoices.items.push_back(&own);
    check(throwsError([&] { f.service.findInvoiceById("INV0001"); }) &&
          throwsError([&] { f.service.getInvoiceHistory("2026-11-29T00:00:00", "2026-11-30T00:00:00"); }) &&
          throwsError([&] { f.service.getInvoiceStatus("INV0001"); }) &&
          throwsError([&] { f.service.getRefundAmount("INV0001"); }) &&
          throwsError([&] { f.service.getRemainingAmount("INV0001"); }),
          "Chua dang nhap: ca 5 API bi chan");
    Fixture denied("ADMIN|ROOM_VIEW\nSTAFF|ROOM_VIEW\n");
    denied.login();
    check(throwsError([&] { denied.service.findInvoiceById("INV0001"); }) &&
          throwsError([&] { denied.service.getInvoiceHistory("2026-11-29T00:00:00", "2026-11-30T00:00:00"); }) &&
          throwsError([&] { denied.service.getInvoiceStatus("INV0001"); }) &&
          throwsError([&] { denied.service.getRefundAmount("INV0001"); }) &&
          throwsError([&] { denied.service.getRemainingAmount("INV0001"); }),
          "ADMIN thieu quyen: ca 5 API bi chan");
    f.login();
    f.invoices.loaded = false;
    check(throwsError([&] { f.service.findInvoiceById("INV0001"); }) &&
          throwsError([&] { f.service.getInvoiceHistory("2026-11-29T00:00:00", "2026-11-30T00:00:00"); }),
          "Invoice Repository chua load");
    f.invoices.loaded = true;
    f.tickets.loaded = false;
    check(f.service.findInvoiceById("INV0001") == &own &&
          f.service.getInvoiceHistory("2026-11-29T00:00:00", "2026-11-30T00:00:00").size() == 1 &&
          throwsError([&] { f.service.getInvoiceStatus("INV0001"); }) &&
          throwsError([&] { f.service.getRefundAmount("INV0001"); }),
          "Ticket Repository chua load chi chan phep tinh");
    check(f.service.findInvoiceById("INV9999") == nullptr &&
          throwsError([&] { f.service.getRemainingAmount("INV9999"); }),
          "Ma khong ton tai: query null, tinh toan exception");
}

void testScopeAndHistory()
{
    const string today = DateTime::getCurrentDateTime().substr(0, 10);
    const string start = today + "T00:00:00";
    const string end = DateTime::addMinutes(start, 24 * 60);
    const string yesterday = "2020-01-01T00:00:00";
    Fixture ownRights(OWN);
    Invoice current("INV0003", "SHW0001", "USR0001", "MEM0001", start, 10);
    Invoice old("INV0002", "SHW0001", "USR0001", "", yesterday, 10);
    Invoice other("INV0004", "SHW0001", "USR0002", "", start, 10);
    ownRights.invoices.items = {&current, &old, &other};
    ownRights.login();
    check(ownRights.service.findInvoiceById("INV0002") == &old &&
          throwsError([&] { ownRights.service.findInvoiceById("INV0004"); }),
          "ADMIN chi OWN: xem ma cu cua minh, chan nguoi khac");
    auto history = ownRights.service.getInvoiceHistory(start, end);
    check(history.size() == 1 && history[0] == &current,
          "OWN: lich su chi hom nay va dung nguoi lap");
    check(throwsError([&] { ownRights.service.getInvoiceHistory(yesterday, end); }) &&
          throwsError([&] { ownRights.service.getInvoiceHistory(start, end, "USR0002"); }),
          "OWN: chan ngay cu va loc staff khac");
    Fixture allRights(ALL);
    allRights.invoices.items = {&current, &old, &other};
    allRights.login("staff");
    check(allRights.service.findInvoiceById("INV0002") == &old &&
          allRights.service.findInvoiceById("INV0003") == &current,
          "STAFF chi ALL: xem moi nguoi va ngay cu");
    history = allRights.service.getInvoiceHistory(yesterday, end);
    check(history.size() == 3 && history[0] == &current &&
          history[1] == &other && history[2] == &old,
          "Lich su giam theo thoi gian, cung giay theo ID tang");
    check(allRights.service.getInvoiceHistory(start, end, "USR0001", "MEM0001").size() == 1 &&
          allRights.service.getInvoiceHistory(start, end, "USR0002").size() == 1 &&
          allRights.service.getInvoiceHistory(end, DateTime::addMinutes(end, 1)).empty(),
          "[from,to), loc staff va member");
    check(throwsError([&] { allRights.service.getInvoiceHistory("bad", end); }) &&
          throwsError([&] { allRights.service.getInvoiceHistory(start, start); }) &&
          throwsError([&] { allRights.service.getInvoiceHistory(end, start); }),
          "Khoang thoi gian sai bi tu choi");
    allRights.invoices.nullFirst = true;
    check(throwsError([&] { allRights.service.getInvoiceHistory(yesterday, end); }),
          "Invoice null trong danh sach bi tu choi");
    Fixture both(BOTH);
    both.invoices.items = {&current, &old, &other};
    both.login();
    check(both.service.findInvoiceById("INV0004") == &other &&
          both.service.getInvoiceHistory(yesterday, end).size() == 3,
          "Co ca OWN va ALL: uu tien ALL");
    both.users.findById("USR0001")->setActive(false);
    check(throwsError([&] { both.service.findInvoiceById("INV0003"); }),
          "Tai khoan dang nhap bi vo hieu hoa");
}

void testMoneyAndIntegrity()
{
    Fixture f(ALL);
    f.login();
    Invoice invoice("INV0001", "SHW0001", "USR0001", "", "2026-11-29T10:00:00", 300);
    Ticket sold = makeTicket("TKT0001", "INV0001", 100);
    Ticket cancelled = makeTicket("TKT0002", "INV0001", 200, TicketStatus::CANCELLED, 200);
    f.invoices.items = {&invoice};
    check(throwsError([&] { f.service.getInvoiceStatus("INV0001"); }),
          "Hoa don khong co ve bi tu choi");
    check(sold.linkInvoice(&invoice) && cancelled.linkInvoice(&invoice),
          "Tao lien ket Ticket-Invoice hai chieu");
    f.tickets.items = {&sold, &cancelled};
    check(f.service.getInvoiceStatus("INV0001") == InvoiceStatus::PARTIALLY_CANCELLED &&
          f.service.getRefundAmount("INV0001") == 200 &&
          f.service.getRemainingAmount("INV0001") == 100,
          "Hon hop SOLD/CANCELLED: trang thai va tien");
    check(invoice.getTotalAmount() == 300 && sold.getStatus() == TicketStatus::SOLD &&
          cancelled.getRefundAmount() == 200 && f.invoices.writes == 0 && f.tickets.writes == 0,
          "Truy van khong sua Model, khong goi ghi Repository");
    f.tickets.items = {&sold};
    check(throwsError([&] { f.service.getInvoiceStatus("INV0001"); }),
          "So luong Ticket va Invoice khong khop");
    f.tickets.items = {nullptr, &cancelled};
    check(throwsError([&] { f.service.getRefundAmount("INV0001"); }),
          "Ticket null bi tu choi");
    Ticket unlinked = makeTicket("TKT0003", "INV0001", 100);
    f.tickets.items = {&unlinked, &cancelled};
    check(throwsError([&] { f.service.getRefundAmount("INV0001"); }),
          "Ticket sai con tro Invoice bi tu choi");
    Invoice unrelated("INV0009", "SHW0001", "USR0001", "", "2026-11-29T10:00:00", 10);
    Ticket wrongShow = makeTicket("TKT0004", "INV0001", 100, TicketStatus::SOLD, 0, "SHW0002");
    check(wrongShow.linkInvoice(&unrelated) == false,
          "Model tu choi link sai ma Invoice");
    f.tickets.items = {&sold, &cancelled};
    Ticket extra = makeTicket("TKT0005", "INV0001", 1);
    f.tickets.items[0] = &extra;
    check(throwsError([&] { f.service.getRefundAmount("INV0001"); }),
          "Ticket khong nam trong danh sach Invoice bi tu choi");
    f.tickets.items = {&sold, &cancelled};
    Invoice soldOnly("INV0002", "SHW0001", "USR0001", "", "2026-11-29T10:00:00", 100);
    Ticket s = makeTicket("TKT0006", "INV0002", 100);
    s.linkInvoice(&soldOnly);
    f.invoices.items.push_back(&soldOnly);
    f.tickets.items.push_back(&s);
    check(f.service.getInvoiceStatus("INV0002") == InvoiceStatus::ACTIVE &&
          f.service.getRefundAmount("INV0002") == 0 &&
          f.service.getRemainingAmount("INV0002") == 100,
          "Toan SOLD: ACTIVE, khong hoan");
    Invoice cancelledOnly("INV0003", "SHW0001", "USR0001", "", "2026-11-29T10:00:00", 50);
    Ticket c = makeTicket("TKT0007", "INV0003", 50, TicketStatus::CANCELLED, 50);
    c.linkInvoice(&cancelledOnly);
    f.invoices.items.push_back(&cancelledOnly);
    f.tickets.items.push_back(&c);
    check(f.service.getInvoiceStatus("INV0003") == InvoiceStatus::CANCELLED &&
          f.service.getRefundAmount("INV0003") == 50 &&
          f.service.getRemainingAmount("INV0003") == 0,
          "Toan CANCELLED: hoan het");
    invoice.unlinkReferences();
    soldOnly.unlinkReferences();
    cancelledOnly.unlinkReferences();
}

void testBadValues()
{
    Fixture f(ALL);
    f.login();
    auto verify = [&](double total, double paid, TicketStatus status, double refund)
    {
        Invoice invoice("INV0001", "SHW0001", "USR0001", "", "2026-11-29T10:00:00", total);
        Ticket ticket = makeTicket("TKT0001", "INV0001", paid, status, refund);
        ticket.linkInvoice(&invoice);
        f.invoices.items = {&invoice};
        f.tickets.items = {&ticket};
        bool result = throwsError([&] { f.service.getRemainingAmount("INV0001"); });
        invoice.unlinkReferences();
        f.invoices.items.clear();
        f.tickets.items.clear();
        return result;
    };
    const double nan = numeric_limits<double>::quiet_NaN();
    const double inf = numeric_limits<double>::infinity();
    check(verify(100, nan, TicketStatus::SOLD, 0) &&
          verify(100, -1, TicketStatus::SOLD, 0) &&
          verify(100, inf, TicketStatus::SOLD, 0),
          "PaidAmount NaN, am, infinity bi tu choi");
    check(verify(nan, 100, TicketStatus::SOLD, 0) &&
          verify(-1, 100, TicketStatus::SOLD, 0) &&
          verify(inf, 100, TicketStatus::SOLD, 0),
          "TotalAmount NaN, am, infinity bi tu choi");
    check(verify(100, 100, TicketStatus::SOLD, nan) &&
          verify(100, 100, TicketStatus::SOLD, -1) &&
          verify(100, 100, TicketStatus::SOLD, inf) &&
          verify(100, 100, TicketStatus::SOLD, 1),
          "RefundAmount sai tren ve SOLD bi tu choi");
    check(verify(100, 100, TicketStatus::CANCELLED, 99) &&
          verify(100, 100, static_cast<TicketStatus>(99), 0),
          "Hoan CANCELLED sai va enum Ticket sai bi tu choi");
    check(verify(101, 100, TicketStatus::SOLD, 0),
          "Tong tien Ticket khong khop Invoice");
    Invoice invoice("INV0001", "SHW0001", "USR0001", "", "2026-11-29T10:00:00", 100);
    Ticket near = makeTicket("TKT0001", "INV0001", 100.000001, TicketStatus::CANCELLED, 100.0000015);
    near.linkInvoice(&invoice);
    f.invoices.items = {&invoice};
    f.tickets.items = {&near};
    check(fabs(f.service.getRefundAmount("INV0001") - 100.0000015) < 0.0000001 &&
          f.service.getRemainingAmount("INV0001") == 0,
          "Sai so nho duoc chap nhan; remaining am nho clamp ve 0");
    invoice.unlinkReferences();
}

void testGetInvoiceTickets()
{
    check((is_same<decltype(declval<InvoiceService&>().getInvoiceTickets("")),
                   vector<const Ticket*>>::value),
          "G01: API tra vector<const Ticket*>");

    Invoice own("INV0101", "SHW0001", "USR0001", "", "2026-11-29T10:00:00", 300);
    Invoice old("INV0102", "SHW0001", "USR0001", "", "2020-01-01T10:00:00", 50);
    Invoice other("INV0103", "SHW0001", "USR0002", "", "2026-11-29T11:00:00", 25);
    Ticket sold = makeTicket("TKT0101", "INV0101", 100);
    Ticket cancelled = makeTicket("TKT0102", "INV0101", 200, TicketStatus::CANCELLED, 200);
    Ticket oldTicket = makeTicket("TKT0103", "INV0102", 50);
    Ticket otherTicket = makeTicket("TKT0104", "INV0103", 25);
    if (!sold.linkInvoice(&own) || !cancelled.linkInvoice(&own) ||
        !oldTicket.linkInvoice(&old) || !otherTicket.linkInvoice(&other))
    {
        throw runtime_error("Khong tao duoc lien ket G01 test");
    }

    auto populate = [&](Fixture& f)
    {
        f.invoices.items = {&own, &old, &other};
        f.tickets.items = {&sold, &cancelled, &oldTicket, &otherTicket};
    };
    Fixture ownRights(OWN);
    populate(ownRights);
    check(throwsError([&] { ownRights.service.getInvoiceTickets("INV0101"); }),
          "G01: chua dang nhap bi tu choi");
    ownRights.login();
    auto ownTickets = ownRights.service.getInvoiceTickets("INV0101");
    check(ownTickets.size() == 2 && ownTickets[0] == &sold &&
          ownTickets[1] == &cancelled &&
          ownTickets[0]->getStatus() == TicketStatus::SOLD &&
          ownTickets[1]->getStatus() == TicketStatus::CANCELLED,
          "G01: OWN tra du SOLD va CANCELLED dung hoa don");
    auto oldTickets = ownRights.service.getInvoiceTickets("INV0102");
    check(oldTickets.size() == 1 && oldTickets[0] == &oldTicket,
          "G01: OWN xem hoa don cu cua minh");
    check(throwsError([&] { ownRights.service.getInvoiceTickets("INV0103"); }),
          "G01: OWN khong xem hoa don nguoi khac");
    check(throwsError([&] { ownRights.service.getInvoiceTickets("INV9999"); }),
          "G01: hoa don khong ton tai bi tu choi");

    Fixture allRights(ALL);
    populate(allRights);
    allRights.login("staff");
    auto allTickets = allRights.service.getInvoiceTickets("INV0101");
    check(allTickets.size() == 2 && allTickets[0] == &sold &&
          allTickets[1] == &cancelled &&
          allRights.service.getInvoiceTickets("INV0102")[0] == &oldTicket,
          "G01: ALL xem hoa don moi va cu cua nguoi khac");
    Fixture both(BOTH);
    populate(both);
    both.login();
    auto otherTickets = both.service.getInvoiceTickets("INV0103");
    check(otherTickets.size() == 1 && otherTickets[0] == &otherTicket,
          "G01: co ca OWN va ALL uu tien ALL");
    Fixture denied("ADMIN|ROOM_VIEW\nSTAFF|ROOM_VIEW\n");
    populate(denied);
    denied.login();
    check(throwsError([&] { denied.service.getInvoiceTickets("INV0101"); }),
          "G01: khong co quyen bi tu choi");

    allRights.invoices.loaded = false;
    check(throwsError([&] { allRights.service.getInvoiceTickets("INV0101"); }),
          "G01: InvoiceRepo chua load bi tu choi");
    allRights.invoices.loaded = true;
    allRights.tickets.loaded = false;
    check(throwsError([&] { allRights.service.getInvoiceTickets("INV0101"); }),
          "G01: TicketRepo chua load bi tu choi");
    allRights.tickets.loaded = true;
    allRights.tickets.items.clear();
    check(throwsError([&] { allRights.service.getInvoiceTickets("INV0101"); }),
          "G01: hoa don khong co ve bi tu choi");
    allRights.tickets.items = {&sold, &oldTicket, &otherTicket};
    check(throwsError([&] { allRights.service.getInvoiceTickets("INV0101"); }),
          "G01: thieu ve lien ket bi tu choi");
    Ticket unlinked = makeTicket("TKT0105", "INV0101", 200, TicketStatus::CANCELLED, 200);
    allRights.tickets.items = {&sold, &unlinked, &oldTicket, &otherTicket};
    check(throwsError([&] { allRights.service.getInvoiceTickets("INV0101"); }),
          "G01: ve sai lien ket bi tu choi");
    allRights.tickets.items = {&sold, &cancelled, &oldTicket, &otherTicket};
    Invoice wrongTotal("INV0106", "SHW0001", "USR0002", "", "2026-11-29T12:00:00", 26);
    Ticket wrongTotalTicket = makeTicket("TKT0106", "INV0106", 25);
    if (!wrongTotalTicket.linkInvoice(&wrongTotal))
    {
        throw runtime_error("Khong tao duoc lien ket tong tien G01 test");
    }
    allRights.invoices.items.push_back(&wrongTotal);
    allRights.tickets.items.push_back(&wrongTotalTicket);
    check(throwsError([&] { allRights.service.getInvoiceTickets("INV0106"); }),
          "G01: tong tien khong khop bi tu choi");
    check(own.getTotalAmount() == 300 && own.getTicketCount() == 2 &&
          sold.getStatus() == TicketStatus::SOLD && sold.getRefundAmount() == 0 &&
          cancelled.getStatus() == TicketStatus::CANCELLED &&
          cancelled.getRefundAmount() == 200 &&
          ownRights.invoices.writes == 0 && ownRights.tickets.writes == 0 &&
          allRights.invoices.writes == 0 && allRights.tickets.writes == 0 &&
          both.invoices.writes == 0 && both.tickets.writes == 0 &&
          denied.invoices.writes == 0 && denied.tickets.writes == 0,
          "G01: khong doi du lieu hoac goi add/update/remove/save");
    wrongTotal.unlinkReferences();
    own.unlinkReferences();
    old.unlinkReferences();
    other.unlinkReferences();
}

int main()
{
    try
    {
        testApiAndPermission();
        testScopeAndHistory();
        testMoneyAndIntegrity();
        testBadValues();
        testGetInvoiceTickets();
    }
    catch (const exception& error)
    {
        check(false, string("Ngoai le ngoai du kien: ") + error.what());
    }
    cout << "\nPassed: " << passed << ", Failed: " << failed
         << ", Total: " << passed + failed << endl;
    return failed == 0 ? 0 : 1;
}
