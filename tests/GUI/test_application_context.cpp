#include "../../src/gui/ApplicationContext.h"

#include <QCoreApplication>
#include <QDir>
#include <QTemporaryDir>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;
namespace fs = std::filesystem;

int passed = 0;
int failed = 0;

void check(bool condition, const string& name)
{
    cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
    (condition ? passed : failed)++;
}

void writeFile(const string& name, const string& content)
{
    ofstream output(name, ios::binary);
    if (!output || !(output << content)) {
        throw runtime_error("Cannot write fixture: " + name);
    }
}

string readFile(const string& name)
{
    ifstream input(name, ios::binary);
    return string(istreambuf_iterator<char>(input), istreambuf_iterator<char>());
}

void prepare(bool includeTickets)
{
    writeFile("users.txt", "USR0001|staff|123456|Staff Test|STAFF|1\n");
    writeFile("role_permissions.txt", "STAFF|MOVIE_VIEW\n");
    writeFile("pricing.txt", "STANDARD|75000\nVIP|100000\nCOUPLE|160000\nSTUDENT_DISCOUNT|10\nMEMBER_DISCOUNT|5\n");
    writeFile("members.txt", "");
    writeFile("movies.txt", "");
    writeFile("rooms.txt", "");
    writeFile("seats.txt", "");
    writeFile("showtimes.txt", "");
    writeFile("invoices.txt", "");
    if (includeTickets) {
        writeFile("tickets.txt", "");
    }
}

void prepareBookingFixture()
{
    writeFile("users.txt", "USR0001|staff|123456|Staff Test|STAFF|1\n");
    writeFile("role_permissions.txt", "STAFF|TICKET_SELL\nSTAFF|PRICING_VIEW\nSTAFF|INVOICE_VIEW_ALL\nSTAFF|MEMBER_VIEW\n");
    writeFile("pricing.txt", "STANDARD|75000\nVIP|100000\nCOUPLE|160000\nSTUDENT_DISCOUNT|10\nMEMBER_DISCOUNT|0\n");
    writeFile("members.txt", "MEM0001|Member Test|0912345678|0\n");
    writeFile("movies.txt", "MOV0001|Phim|Action|120|13|2090-01-01|2099-12-31|1\n");
    writeFile("rooms.txt", "ROM0001|Phong|4|4|1\n");
    writeFile("seats.txt", "ROM0001|A01|1|1|STANDARD\n");
    writeFile("showtimes.txt", "SHW0001|MOV0001|ROM0001|2099-01-01T10:00:00|2099-01-01T12:00:00|SCHEDULED\n");
    writeFile("invoices.txt", "");
    writeFile("tickets.txt", "");
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    const QString original = QDir::currentPath();
    QTemporaryDir temporary;
    if (!temporary.isValid() || !QDir::setCurrent(temporary.path())) {
        cerr << "Cannot create temporary data directory\n";
        return 2;
    }

    try {
        prepare(false);
        {
            ApplicationContext context(".");
            check(context.load().isEmpty() && context.transactionError.contains("tickets.txt"),
                  "Missing Ticket data is reported without treating it as empty");
            check(!context.saveAll().isEmpty() &&
                  readFile("users.txt") == "USR0001|staff|123456|Staff Test|STAFF|1\n",
                  "Failed load prevents all writes");
        }

        writeFile("tickets.txt", "");
        {
            ApplicationContext context(".");
            check(context.load().isEmpty() && context.catalogError.isEmpty() &&
                  context.transactionError.isEmpty() && context.memberError.isEmpty() &&
                  context.pricingError.isEmpty(), "All repositories load in dependency order");
            check(context.auth.login("staff", "123456"), "Loaded authentication works");
            check(!context.load().isEmpty(), "Second load is refused");
            check(context.saveAll().isEmpty(), "Loaded repositories save successfully");
            check(readFile("role_permissions.txt") == "STAFF|MOVIE_VIEW\n" &&
                  readFile("pricing.txt").find("STANDARD|75000") == 0,
                  "Save does not rewrite Permission or Pricing");
            bool disabledImmediately = false;
            context.setWriteBlockedHandler([&] { disabledImmediately = true; });
            context.blockSaving();
            check(disabledImmediately && context.isSavingBlocked(),
                  "Transaction error notifies GUI lock synchronously");
            check(!context.saveAll().isEmpty(), "Suspect RAM blocks saving");
            context.auth.logout();
            check(context.auth.login("staff", "123456") && context.isSavingBlocked() &&
                  !context.saveAll().isEmpty(),
                  "Logout and login cannot clear transaction storage lock");
        }

        {
            ApplicationContext context(".");
            check(context.load().isEmpty() && context.transactionError.isEmpty(),
                  "Saved data loads again");
            fs::remove("tickets.txt");
            fs::create_directory("tickets.txt");
            const QString error = context.saveAll();
            check(error.contains("tickets.txt") && error.contains("Da ghi"),
                  "Write failure reports file and prior writes");
            fs::remove("tickets.txt");
            check(context.isSavingBlocked() && !context.saveAll().isEmpty(),
                  "Partial save failure permanently blocks another write in this session");
        }

        prepareBookingFixture();
        {
            ApplicationContext context(".");
            check(context.load().isEmpty() && context.transactionError.isEmpty(),
                  "Booking fixture loads");
            check(context.auth.login("staff", "123456"), "Booking seller logs in");
            string invoiceId;
            check(context.booking.createBooking("SHW0001", {{"A01", TicketType::REGULAR}},
                                                "MEM0001", true, true, invoiceId) &&
                  invoiceId == "INV0001", "BookingService creates RAM transaction");
            check(readFile("invoices.txt").empty() && readFile("tickets.txt").empty() &&
                  readFile("members.txt").find("|0\n") != string::npos,
                  "BookingService does not save TXT immediately");
            check(context.saveAll().isEmpty(), "ApplicationContext saves booking on exit path");
        }
        {
            ApplicationContext context(".");
            check(context.load().isEmpty() && context.transactionError.isEmpty(),
                  "Saved BookingService transaction reloads");
            check(context.auth.login("staff", "123456") &&
                  context.invoices.findInvoiceById("INV0001") != nullptr &&
                  context.members.findMemberById("MEM0001")->getPoints() == 7,
                  "Invoice and member points survive reload");
        }
    } catch (const exception& error) {
        cerr << "[ERROR] " << error.what() << '\n';
        failed++;
    }

    QDir::setCurrent(original);
    cout << "Passed: " << passed << "\nFailed: " << failed
         << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
