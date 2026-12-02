
#include "ApplicationContext.h"

#include <QDir>
#include <QStringList>
#include <exception>
#include <functional>
#include <utility>
#include <vector>

ApplicationContext::ApplicationContext(
    const QString& dataDirectory)
    : users(
          QDir(dataDirectory)
              .filePath("users.txt").toStdString()),
      permissions(
          QDir(dataDirectory)
              .filePath("role_permissions.txt").toStdString()),

      movieRepo(
          QDir(dataDirectory)
              .filePath("movies.txt").toStdString()),
      roomRepo(
          QDir(dataDirectory)
              .filePath("rooms.txt").toStdString()),
      seatRepo(
          QDir(dataDirectory)
              .filePath("seats.txt").toStdString(),
          roomRepo),
      showtimeRepo(
          QDir(dataDirectory)
              .filePath("showtimes.txt").toStdString(),
          movieRepo, roomRepo),
      memberRepo(
          QDir(dataDirectory)
              .filePath("members.txt").toStdString()),
      pricingRepo(
          QDir(dataDirectory)
              .filePath("pricing.txt").toStdString()),

      invoiceRepo(
          QDir(dataDirectory)
              .filePath("invoices.txt").toStdString(),
          showtimeRepo, users, memberRepo),
      ticketRepo(
          QDir(dataDirectory)
              .filePath("tickets.txt").toStdString(),
          showtimeRepo, seatRepo, invoiceRepo),

      auth(users, permissions),
      movies(movieRepo, auth),
      rooms(roomRepo, auth),
      seats(seatRepo, showtimeRepo, ticketRepo, auth),
      showtimes(
          showtimeRepo, movieRepo, ticketRepo, invoiceRepo, auth),
      staff(users, auth),
      members(memberRepo, auth),
      pricing(pricingRepo, auth),

      booking(
          showtimeRepo, seatRepo,
          ticketRepo, invoiceRepo,
          memberRepo, pricing, auth),
      invoices(invoiceRepo, ticketRepo, auth),
      reports(
          invoiceRepo, ticketRepo,
          movieRepo, showtimeRepo, auth)
{
}

QString ApplicationContext::load()
{
    if (loadAttempted) {
        return "Dữ liệu đã được nạp hoặc đã thử nạp. Hãy mở lại ứng dụng để tránh mất thay đổi trong RAM.";
    }
    loadAttempted = true;

    pricingError.clear();
    memberError.clear();
    catalogError.clear();
    transactionError.clear();

    QString source = "users.txt";

    const auto error = [&source] {
        return QString(
            "Không thể nạp %1. "
            "Kiểm tra dữ liệu và mở lại ứng dụng."
        ).arg(source);
    };

    // 1. Dữ liệu đăng nhập và phân quyền
    try {
        if (!users.load()) {
            return error();
        }

        source = "role_permissions.txt";
        if (!permissions.load()) {
            return error();
        }
    } catch (const std::exception&) {
        return error();
    } catch (...) {
        return error();
    }

    // 2. Cấu hình giá
    source = "pricing.txt";
    try {
        if (!pricing.load()) {
            pricingError = error();
        }
    } catch (const std::exception&) {
        pricingError = error();
    } catch (...) {
        pricingError = error();
    }

    // 3. Thành viên
    source = "members.txt";
    try {
        if (!members.load()) {
            memberError = error();
        }
    } catch (const std::exception&) {
        memberError = error();
    } catch (...) {
        memberError = error();
    }

    // 4. Danh mục phim, phòng, ghế, suất chiếu
    // Giữ khả năng đăng nhập khi danh mục lỗi.
    try {
        source = "movies.txt";
        if (!movies.load()) {
            catalogError = error();
            return {};
        }

        source = "rooms.txt";
        if (!rooms.load()) {
            catalogError = error();
            return {};
        }

        source = "seats.txt";
        if (!seats.load()) {
            catalogError = error();
            return {};
        }

        source = "showtimes.txt";
        if (!showtimes.load()) {
            catalogError = error();
            return {};
        }
    } catch (const std::exception&) {
        catalogError = error();
        return {};
    } catch (...) {
        catalogError = error();
        return {};
    }

    // 5. Dữ liệu giao dịch
    // Invoice phải load trước Ticket.
    try {
        source = "invoices.txt";
        if (!invoiceRepo.load()) {
            transactionError = error();
            return {};
        }

        source = "tickets.txt";
        if (!ticketRepo.load()) {
            transactionError = error();
            return {};
        }
    } catch (const std::exception&) {
        transactionError = error();
    } catch (...) {
        transactionError = error();
    }

    return {};
}

QString ApplicationContext::saveAll()
{
    if (savingBlocked) {
        return "Không thể lưu: dữ liệu trong RAM có thể không nhất quán sau lỗi giao dịch. Chưa ghi file nào.";
    }

    struct SaveStep {
        QString fileName;
        bool loaded;
        std::function<bool()> save;
    };

    // Dependencies are written before the records that refer to them.
    const std::vector<SaveStep> steps = {
        {"users.txt", users.isLoaded(), [this] { return users.save(); }},
        {"movies.txt", movieRepo.isLoaded(), [this] { return movieRepo.save(); }},
        {"rooms.txt", roomRepo.isLoaded(), [this] { return roomRepo.save(); }},
        {"seats.txt", seatRepo.isLoaded(), [this] { return seatRepo.save(); }},
        {"showtimes.txt", showtimeRepo.isLoaded(), [this] { return showtimeRepo.save(); }},
        {"members.txt", memberRepo.isLoaded(), [this] { return memberRepo.save(); }},
        {"invoices.txt", invoiceRepo.isLoaded(), [this] { return invoiceRepo.save(); }},
        {"tickets.txt", ticketRepo.isLoaded(), [this] { return ticketRepo.save(); }}
    };

    QStringList missing;
    if (!loadAttempted || !permissions.isLoaded()) {
        missing << "role_permissions.txt";
    }
    if (!pricingRepo.isLoaded()) {
        missing << "pricing.txt";
    }
    for (const SaveStep& step : steps) {
        if (!step.loaded) {
            missing << step.fileName;
        }
    }
    if (!missing.isEmpty()) {
        return "Chua nap du lieu: " + missing.join(", ") + ". Chua ghi file nao.";
    }

    QStringList saved;
    for (const SaveStep& step : steps) {
        try {
            if (step.save()) {
                saved << step.fileName;
                continue;
            }
        } catch (const std::exception& error) {
            blockSaving();
            return "Luu " + step.fileName + " that bai: " +
                   QString::fromUtf8(error.what()) + ". Tep hien tai co the da thay doi mot phan. Da ghi: " + saved.join(", ") + ".";
        } catch (...) {
            blockSaving();
            return "Luu " + step.fileName + " that bai. Tep hien tai co the da thay doi mot phan. Da ghi: " + saved.join(", ") + ".";
        }
        blockSaving();
        return "Luu " + step.fileName + " that bai. Tep hien tai co the da thay doi mot phan. Da ghi: " + saved.join(", ") + ".";
    }
    return {};
}

void ApplicationContext::blockSaving()
{
    savingBlocked = true;
    if (writeBlockedHandler) {
        writeBlockedHandler();
    }
}

bool ApplicationContext::isSavingBlocked() const
{
    return savingBlocked;
}

void ApplicationContext::setWriteBlockedHandler(std::function<void()> handler)
{
    writeBlockedHandler = std::move(handler);
    if (savingBlocked && writeBlockedHandler) {
        writeBlockedHandler();
    }
}
