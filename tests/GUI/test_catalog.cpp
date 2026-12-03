#include "test_catalog.h"
#include "MainWindow.h"
#include "MovieManagementView.h"
#include "MemberManagementView.h"
#include "SeatMapView.h"
#include "ShowtimeManagementView.h"
#include "ApplicationContext.h"

#include <QApplication>
#include <QAbstractButton>
#include <QButtonGroup>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QDateTimeEdit>
#include <QDateEdit>
#include <QHeaderView>
#include <memory>
#include <QLineEdit>
#include <QLabel>
#include <QMessageBox>
#include <QMap>
#include <QPushButton>
#include <QStackedWidget>
#include <QSpinBox>
#include <QTableWidget>
#include <QTest>
#include <QTimer>
#include <functional>

namespace {
QWidget* page(MainWindow& window, const QString& permission)
{
    for (auto* button : window.findChild<QButtonGroup*>()->buttons()) {
        if (button->property("permission") == permission) {
            button->click();
            QApplication::processEvents();
            return window.findChild<QStackedWidget*>("pages")->currentWidget();
        }
    }
    return nullptr;
}

QPushButton* button(QWidget* parent, const QString& text)
{
    for (auto* item : parent->findChildren<QPushButton*>()) {
        if (item->text() == text) {
            return item;
        }
    }
    return nullptr;
}

bool snapshot(MainWindow& window, const QString& name)
{
    QApplication::processEvents();
    const auto dir = qEnvironmentVariable("PBL2_CATALOG_SCREENSHOTS");
    return dir.isEmpty() || window.grab().save(QDir(dir).filePath(name + ".png"));
}

void editSeat(QTableView* grid, int row, int column, const std::function<void(QDialog*)>& interact)
{
    const auto index = grid->model()->index(row, column);
    grid->scrollTo(index);
    QTimer::singleShot(0, grid, [interact] {
        if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) {
            interact(dialog);
        }
    });
    QTest::mouseClick(grid->viewport(), Qt::LeftButton, Qt::NoModifier, grid->visualRect(index).center());
}

void confirmDeletion(QMessageBox::StandardButton answer)
{
    QTimer::singleShot(0, [answer] {
        if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
            box->button(answer)->click();
        }
    });
}
}

namespace {
bool modalAction(QWidget* view, const QString& action, const std::function<bool(QDialog*)>& check)
{
    auto* trigger = button(view, action);
    if (!trigger) {
        return false;
    }
    bool passed = false;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(&timer, &QTimer::timeout, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (dialog) {
            passed = check(dialog);
            if (dialog->isVisible()) {
                dialog->reject();
            }
        }
    });
    timer.start(0);
    trigger->click();
    return passed;
}

bool pendingForm(QWidget* view, const QString& name)
{
    return modalAction(view, name, [](QDialog* dialog) {
        auto* ok = dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        return !ok->isEnabled();
    });
}

bool testPeople(MainWindow& window, ApplicationContext& context)
{
    auto* staff = page(window, "STAFF_VIEW");
    auto* table = staff->findChild<QTableWidget*>();
    if (table->rowCount() != 3 || table->columnCount() != 4 || !snapshot(window, "nhan-vien") ||
        staff->findChild<QLabel*>("staffResultCount")->text() != "3 / 3 nhân viên") {
        return false;
    }
    const auto* admin = context.auth.getCurrentUser();
    if (!admin) { return false; }
    const std::string adminLogin = admin->getUsername();
    const std::string adminPassword = admin->getPassword();
    if (!modalAction(staff, "Thêm nhân viên", [](QDialog* dialog) {
        auto* name = dialog->findChild<QLineEdit*>("staffNameInput");
        auto* username = dialog->findChild<QLineEdit*>("staffUsernameInput");
        auto* password = dialog->findChild<QLineEdit*>("staffPasswordInput");
        auto* confirm = dialog->findChild<QLineEdit*>("staffPasswordConfirm");
        if (!name || !username || !password || !confirm ||
            password->echoMode() != QLineEdit::Password || confirm->echoMode() != QLineEdit::Password) {
            return false;
        }
        name->setText("Nhan vien moi");
        username->setText("newcashier");
        password->setText("private-test-password");
        confirm->setText(password->text());
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return !dialog->isVisible();
    }) || table->rowCount() != 4 ||
        !context.staff.findStaffByUsername("newcashier") ||
        table->item(3, 1)->text() != "newcashier" ||
        !context.auth.login("newcashier", "private-test-password") ||
        !context.auth.login(adminLogin, adminPassword)) {
        return false;
    }
    for (int row = 0; row < table->rowCount(); ++row) {
        for (int column = 0; column < table->columnCount(); ++column) {
            if (table->item(row, column)->text().contains("private-test-password")) {
                return false;
            }
        }
    }
    table->selectRow(3);
    if (!modalAction(staff, "Chi tiết", [](QDialog* dialog) {
        if (dialog->windowTitle() != "Chi tiết nhân viên" || dialog->findChild<QLineEdit*>()) {
            return false;
        }
        for (const auto* label : dialog->findChildren<QLabel*>()) {
            if (label->text().contains("private-test-password")) { return false; }
        }
        return true;
    })) { return false; }
    if (!modalAction(staff, "Sửa", [](QDialog* dialog) {
        auto* password = dialog->findChild<QLineEdit*>("staffPasswordInput");
        auto* confirm = dialog->findChild<QLineEdit*>("staffPasswordConfirm");
        if (!password || !confirm || !password->text().isEmpty()) { return false; }
        password->setText("updated-private-password");
        confirm->setText(password->text());
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return !dialog->isVisible();
    }) || context.auth.login("newcashier", "private-test-password") ||
        !context.auth.login("newcashier", "updated-private-password") ||
        !context.auth.login(adminLogin, adminPassword)) { return false; }
    if (!modalAction(staff, "Thêm nhân viên", [](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("staffNameInput")->setText("Duplicate");
        dialog->findChild<QLineEdit*>("staffUsernameInput")->setText("newcashier");
        dialog->findChild<QLineEdit*>("staffPasswordInput")->setText("another-password");
        dialog->findChild<QLineEdit*>("staffPasswordConfirm")->setText("another-password");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return dialog->isVisible() && !dialog->findChild<QLabel*>("staffFormError")->text().isEmpty();
    }) || table->rowCount() != 4) {
        return false;
    }
    if (!modalAction(staff, "Thêm nhân viên", [](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("staffNameInput")->setText("Invalid password");
        dialog->findChild<QLineEdit*>("staffUsernameInput")->setText("invalidcashier");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return dialog->isVisible() && !dialog->findChild<QLabel*>("staffFormError")->text().isEmpty();
    }) || table->rowCount() != 4 || context.staff.findStaffByUsername("invalidcashier")) {
        return false;
    }
    if (!modalAction(staff, "Thêm nhân viên", [](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("staffNameInput")->setText("Wrong confirmation");
        dialog->findChild<QLineEdit*>("staffUsernameInput")->setText("wrongconfirm");
        dialog->findChild<QLineEdit*>("staffPasswordInput")->setText("private-password");
        dialog->findChild<QLineEdit*>("staffPasswordConfirm")->setText("different-password");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return dialog->isVisible() && !dialog->findChild<QLabel*>("staffFormError")->text().isEmpty();
    }) || table->rowCount() != 4 || context.staff.findStaffByUsername("wrongconfirm")) {
        return false;
    }
    const bool revoked = modalAction(staff, "Thêm nhân viên", [&](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("staffNameInput")->setText("Revoked session");
        dialog->findChild<QLineEdit*>("staffUsernameInput")->setText("revokedcashier");
        dialog->findChild<QLineEdit*>("staffPasswordInput")->setText("private-password");
        dialog->findChild<QLineEdit*>("staffPasswordConfirm")->setText("private-password");
        context.auth.logout();
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return dialog->isVisible() && !dialog->findChild<QLabel*>("staffFormError")->text().isEmpty();
    });
    const bool denied = table->rowCount() == 4;
    if (!context.auth.login(adminLogin, adminPassword) || !revoked || !denied ||
        context.staff.findStaffByUsername("revokedcashier")) {
        return false;
    }
    auto* query = staff->findChild<QLineEdit*>("catalogSearch");
    query->setText("cashier");
    if (table->isRowHidden(0) || !table->isRowHidden(1) ||
        staff->findChild<QLabel*>("staffResultCount")->text() != "2 / 4 nhân viên") {
        return false;
    }
    query->setText("khong-co-nhan-vien");
    if (staff->findChild<QLabel*>("staffResultCount")->text() != "0 / 4 nhân viên" ||
        !staff->findChild<QLabel*>("empty")->isVisible()) {
        return false;
    }
    query->clear();
    table->selectRow(0);
    if (!modalAction(staff, "Sửa", [](QDialog* dialog) {
        if (!dialog->findChild<QLineEdit*>("staffPasswordInput")->text().isEmpty()) { return false; }
        dialog->findChild<QLineEdit*>("staffNameInput")->setText("Nhan vien moi");
        dialog->findChild<QLineEdit*>("staffUsernameInput")->setText("cashier2");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return !dialog->isVisible();
    }) || !context.staff.findStaffByUsername("cashier2") ||
        !context.auth.login("cashier2", adminPassword) ||
        !context.auth.login(adminLogin, adminPassword)) {
        return false;
    }
    table->selectRow(2);
    confirmDeletion(QMessageBox::No);
    button(staff, "Bật / tắt")->click();
    if (!context.staff.findStaffById("USR0004")->isActive()) {
        return false;
    }
    confirmDeletion(QMessageBox::Yes);
    button(staff, "Bật / tắt")->click();
    if (context.staff.findStaffById("USR0004")->isActive()) {
        return false;
    }
    if (context.auth.login("second", adminPassword) ||
        !context.auth.login(adminLogin, adminPassword)) { return false; }
    table->selectRow(2);
    confirmDeletion(QMessageBox::Yes);
    button(staff, "Bật / tắt")->click();
    if (!context.staff.findStaffById("USR0004")->isActive() ||
        !context.auth.login("second", adminPassword) ||
        !context.auth.login(adminLogin, adminPassword)) { return false; }
    auto* members = page(window, "MEMBER_VIEW");
    table = members->findChild<QTableWidget*>();
    auto* memberCount = members->findChild<QLabel*>("memberResultCount");
    if (!table || table->rowCount() != 2 || table->columnCount() != 4 ||
        !memberCount || memberCount->text() != "2 / 2 thành viên" ||
        !snapshot(window, "thanh-vien")) {
        return false;
    }
    if (!modalAction(members, "Thêm thành viên", [](QDialog* dialog) {
        auto* name = dialog->findChild<QLineEdit*>("memberNameInput");
        auto* phone = dialog->findChild<QLineEdit*>("memberPhoneInput");
        if (!name || !phone || dialog->findChildren<QLineEdit*>().size() != 2) { return false; }
        name->setText("Thanh vien them");
        phone->setText("0900000009");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return !dialog->isVisible();
    }) || table->rowCount() != 3 || !context.members.findMemberByPhone("0900000009") ||
        context.members.findMemberByPhone("0900000009")->getPoints() != 0 ||
        table->item(2, 2)->text() != "0900000009") {
        return false;
    }
    if (!modalAction(members, "Thêm thành viên", [](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("memberNameInput")->setText("Trung dien thoai");
        dialog->findChild<QLineEdit*>("memberPhoneInput")->setText("0900000009");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return dialog->isVisible() && !dialog->findChild<QLabel*>("memberFormError")->text().isEmpty();
    }) || table->rowCount() != 3) {
        return false;
    }
    if (!modalAction(members, "Thêm thành viên", [](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("memberNameInput")->setText("Sai dien thoai");
        dialog->findChild<QLineEdit*>("memberPhoneInput")->setText("123");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return dialog->isVisible() && !dialog->findChild<QLabel*>("memberFormError")->text().isEmpty();
    }) || table->rowCount() != 3) {
        return false;
    }
    query = members->findChild<QLineEdit*>();
    for (const QString term : {"MEM0001", "0900000001", "Minh Anh"}) {
        query->setText(term);
        if (table->isRowHidden(0) || !table->isRowHidden(1)) {
            return false;
        }
    }
    query->setText("khong-co-thanh-vien");
    if (memberCount->text() != "0 / 3 thành viên" ||
        !members->findChild<QLabel*>("empty")->isVisible()) { return false; }
    query->clear();
    table->selectRow(0);
    if (!modalAction(members, "Chi tiết", [](QDialog* dialog) {
        if (dialog->windowTitle() != "Chi tiết thành viên" || dialog->findChild<QLineEdit*>()) {
            return false;
        }
        for (const auto* label : dialog->findChildren<QLabel*>()) {
            if (label->text() == "18") { return true; }
        }
        return false;
    })) { return false; }
    if (!modalAction(members, "Sửa", [](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("memberNameInput")->setText("Thanh vien moi");
        dialog->findChild<QLineEdit*>("memberPhoneInput")->setText("0900000008");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return !dialog->isVisible();
    })) {
        return false;
    }
    table->selectRow(0);
    if (!modalAction(members, "Sửa", [](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("memberPhoneInput")->setText("0900000002");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return dialog->isVisible() && !dialog->findChild<QLabel*>("memberFormError")->text().isEmpty();
    })) {
        return false;
    }
    const auto* updated = context.members.findMemberByPhone("0900000008");
    if (!updated || updated->getFullName() != "Thanh vien moi" || updated->getPoints() != 18) {
        return false;
    }
    table->selectRow(0);
    if (!modalAction(members, "Sửa", [](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("memberNameInput")->setText("Thanh vien sau cap nhat");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return !dialog->isVisible();
    }) || context.members.findMemberById("MEM0001")->getPoints() != 18 ||
        table->item(0, 3)->text() != "18") { return false; }
    const bool memberDenied = modalAction(members, "Thêm thành viên", [&](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("memberNameInput")->setText("Khong co quyen");
        dialog->findChild<QLineEdit*>("memberPhoneInput")->setText("0900000007");
        context.auth.logout();
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return dialog->isVisible() && !dialog->findChild<QLabel*>("memberFormError")->text().isEmpty();
    });
    if (!context.auth.login(adminLogin, adminPassword) || !memberDenied || table->rowCount() != 3) {
        return false;
    }
    return context.members.findMemberByPhone("0900000007") == nullptr;
}

bool testSchedule(MainWindow& window, ApplicationContext& context)
{
    // Seed a future show in memory so the edit test remains valid beyond the fixture dates.
    auto movie = std::make_unique<Movie>("MOV0099", "Phim thu lich", "Action", 90, 13, "2020-01-01", "2099-12-31", true);
    if (!context.movies.addMovie(movie.get())) {
        return false;
    }
    const auto* storedMovie = context.movies.getMovieAt(context.movies.getMovieCount() - 1);
    if (!storedMovie) { return false; }
    const auto movieId = storedMovie->getMovieId();
    const auto start = QDateTime(QDate::currentDate().addDays(12), QTime(9, 0));
    const auto format = QString("yyyy-MM-dd'T'HH:mm:ss");
    auto show = std::make_unique<Showtime>("", movieId, "ROM0001", start.toString(format).toStdString(),
        start.addSecs(5400).toString(format).toStdString(), ShowtimeStatus::SCHEDULED);
    if (!context.showtimes.addShowtime(show.get())) {
        return false;
    }
    const auto* storedShow = context.showtimes.getShowtimeAt(context.showtimes.getShowtimeCount() - 1);
    if (!storedShow) { return false; }
    const auto showId = storedShow->getShowtimeId();
    auto* filmPage = page(window, "MOVIE_VIEW");
    // The new film and its future show are seeded through Services after the session opened.
    auto* toggleList = filmPage->findChild<QTableWidget*>();
    auto* movieView = dynamic_cast<MovieManagementView*>(filmPage->findChild<CatalogView*>());
    if (!movieView) { return false; }
    movieView->refresh();
    toggleList->selectRow(toggleList->rowCount() - 1);
    confirmDeletion(QMessageBox::Yes);
    button(filmPage, "Bật / tắt")->click();
    if (!context.movies.findMovieById(movieId)->isActive()) { return false; }
    auto* view = page(window, "SHOWTIME_VIEW");
    button(view, "Xóa bộ lọc")->click();
    auto* table = view->findChild<QTableWidget*>();
    if (!table || table->rowCount() != 4 || !snapshot(window, "suat-chieu") ||
        table->columnCount() != 5 || !button(view, "Thêm suất chiếu") || !button(view, "Sửa") ||
        !button(view, "Hủy suất") || !button(view, "Xóa suất") ||
        !view->findChild<QLabel*>("showtimeResultCount") ||
        view->findChild<QLabel*>("showtimeResultCount")->text() != "4 / 4 suất") {
        return false;
    }
    table->selectRow(0);
    if (context.showtimes.findShowtimeById("SHW0001")->getStatus() != ShowtimeStatus::SCHEDULED ||
        table->item(0, 4)->text() != QString::fromUtf8("Đã kết thúc") ||
        !table->item(0, 3)->text().contains("2026-11-25 10:00:00") ||
        button(view, "Sửa")->isEnabled() || button(view, "Hủy suất")->isEnabled() ||
        !button(view, "Xóa suất")->isEnabled()) { return false; }
    const auto proposed = QDateTime::currentDateTime().addDays(20);
    const Showtime pastUpdate("SHW0001", "MOV0002", "ROM0002",
                              proposed.toString(format).toStdString(),
                              proposed.addSecs(118 * 60).toString(format).toStdString(),
                              ShowtimeStatus::SCHEDULED);
    if (context.showtimes.updateShowtime(pastUpdate) ||
        context.showtimes.findShowtimeById("SHW0001")->getStartAt() != "2026-11-25T10:00:00") {
        return false;
    }
    table->selectRow(1);
    if (table->item(1, 4)->text() != QString::fromUtf8("Đã hủy") ||
        button(view, "Sửa")->isEnabled() || button(view, "Hủy suất")->isEnabled()) { return false; }
    for (auto* box : view->findChildren<QComboBox*>()) {
        const QMap<QString, QString> criteria = {{"Phim", "MOV0002"}, {"Phòng", "ROM0002"},
                                                {"Trạng thái", "CANCELLED"}};
        box->setCurrentIndex(box->findData(criteria.value(box->accessibleName())));
    }
    view->findChild<QDateEdit*>("showtimeDateFilter")->setDate(QDate(2026, 11, 26));
    if (!table->isRowHidden(0) || table->isRowHidden(1) || !table->isRowHidden(2) || !table->isRowHidden(3)) {
        return false;
    }
    button(view, "Xóa bộ lọc")->click();
    for (int row = 0; row < table->rowCount(); ++row) {
        if (table->isRowHidden(row)) {
            return false;
        }
    }
    const bool invalidDialog = modalAction(view, "Thêm suất chiếu", [&](QDialog* dialog) {
        const auto boxes = dialog->findChildren<QComboBox*>();
        boxes[0]->setCurrentIndex(boxes[0]->findData(QString::fromStdString(movieId)));
        boxes[1]->setCurrentIndex(boxes[1]->findData("ROM0001"));
        dialog->findChild<QDateTimeEdit*>()->setDateTime(start.addYears(-25));
        if (dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->text() !=
                QString::fromUtf8("Lưu thay đổi") ||
            dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Cancel)->text() !=
                QString::fromUtf8("Hủy bỏ")) { return false; }
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return dialog->isVisible() && dialog->findChild<QLabel*>("showtimeFormError")->text().contains(
                   QString::fromUtf8("tương lai")) &&
               boxes[0]->currentData().toString() == QString::fromStdString(movieId);
    });
    if (!invalidDialog || table->rowCount() != 4 || context.showtimes.getShowtimeCount() != 4) {
        return false;
    }
    const auto next = start.addSecs(7200);
    const bool opened = modalAction(view, "Thêm suất chiếu", [&](QDialog* dialog) {
        const auto boxes = dialog->findChildren<QComboBox*>();
        boxes[0]->setCurrentIndex(boxes[0]->findData(QString::fromStdString(movieId)));
        boxes[1]->setCurrentIndex(boxes[1]->findData("ROM0001"));
        dialog->findChild<QDateTimeEdit*>()->setDateTime(next);
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return true;
    });
    if (!opened || table->rowCount() != 5 ||
        table->item(4, 3)->text() != next.toString("yyyy-MM-dd HH:mm:ss") + "\nđến " +
            next.addSecs(5400).toString("yyyy-MM-dd HH:mm:ss")) { return false; }
    bool detailShown = false;
    table->selectRow(4);
    QTimer::singleShot(0, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        detailShown = dialog && dialog->windowTitle() == "Chi tiết suất chiếu" &&
                      dialog->findChildren<QLabel*>().size() >= 6;
        if (detailShown) {
            bool correctTime = false;
            for (const auto* label : dialog->findChildren<QLabel*>()) {
                correctTime |= label->text() == next.toString("yyyy-MM-dd HH:mm:ss");
            }
            detailShown = correctTime;
        }
        if (dialog) { dialog->reject(); }
    });
    button(view, "Chi tiết")->click();
    if (!detailShown) { return false; }
    const auto conflicting = next.addSecs(7200);
    const bool conflictDialog = modalAction(view, "Thêm suất chiếu", [&](QDialog* dialog) {
        const auto boxes = dialog->findChildren<QComboBox*>();
        boxes[0]->setCurrentIndex(boxes[0]->findData(QString::fromStdString(movieId)));
        boxes[1]->setCurrentIndex(boxes[1]->findData("ROM0001"));
        dialog->findChild<QDateTimeEdit*>()->setDateTime(conflicting);
        auto concurrent = std::make_unique<Showtime>("", movieId, "ROM0001",
            conflicting.toString(format).toStdString(),
            conflicting.addSecs(5400).toString(format).toStdString(), ShowtimeStatus::SCHEDULED);
        if (!context.showtimes.addShowtime(concurrent.get())) { return false; }
        concurrent.release();
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return dialog->isVisible() && !dialog->findChild<QLabel*>("showtimeFormError")->text().isEmpty();
    });
    if (!conflictDialog || context.showtimes.findShowtimeById(showId)->getStartAt() != start.toString(format).toStdString() ||
        context.showtimes.getShowtimeCount() != 6 || table->rowCount() != 5) {
        return false;
    }
    const QString movedId = table->item(4, 0)->text();
    table->selectRow(4);
    if (table->item(4, 4)->text() != QString::fromUtf8("Sắp chiếu") ||
        !button(view, "Sửa")->isEnabled() || !button(view, "Hủy suất")->isEnabled()) { return false; }
    const auto movedStart = next.addDays(1);
    const bool edited = modalAction(view, "Sửa", [&](QDialog* dialog) {
        auto* movieInput = dialog->findChild<QComboBox*>("showtimeMovieInput");
        auto* roomInput = dialog->findChild<QComboBox*>("showtimeRoomInput");
        if (!movieInput || !roomInput || !movieInput->isEnabled() || !roomInput->isEnabled()) { return false; }
        dialog->findChild<QDateTimeEdit*>()->setDateTime(movedStart);
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        return !dialog->isVisible();
    });
    if (!edited || context.showtimes.findShowtimeById(movedId.toStdString())->getStartAt() !=
                       movedStart.toString(format).toStdString()) { return false; }
    auto* showSearch = view->findChild<QLineEdit*>("catalogSearch");
    if (!showSearch) { return false; }
    showSearch->setText(movedId);
    view->findChild<QDateEdit*>("showtimeDateFilter")->setDate(movedStart.date());
    auto* showtimeView = window.findChild<ShowtimeManagementView*>();
    if (!showtimeView) { return false; }
    showtimeView->refresh();
    if (table->currentRow() != 4 || table->isRowHidden(4) ||
        view->findChild<QLabel*>("showtimeResultCount")->text() != "1 / 6 suất") { return false; }
    button(view, "Xóa bộ lọc")->click();
    table->selectRow(4);
    confirmDeletion(QMessageBox::Yes);
    button(view, "Hủy suất")->click();
    if (context.showtimes.findShowtimeById(movedId.toStdString())->getStatus() != ShowtimeStatus::CANCELLED ||
        table->item(4, 4)->text() != "Đã hủy") { return false; }
    table->selectRow(4);
    confirmDeletion(QMessageBox::Yes);
    button(view, "Xóa suất")->click();
    return !context.showtimes.findShowtimeById(movedId.toStdString()) && table->rowCount() == 5;
}
}

bool testCatalog(MainWindow& window, ApplicationContext& context)
{
    window.resize(1280, 820);
    auto* movies = page(window, "MOVIE_VIEW");
    auto* table = movies->findChild<QTableWidget*>();
    auto* search = movies->findChild<QLineEdit*>();
    if (!table || !search || table->rowCount() != 3 || !snapshot(window, "phim")) {
        return false;
    }
    search->setText("phương Bắc");
    if (!table->isRowHidden(0) || table->isRowHidden(1)) {
        return false;
    }
    search->clear();
    auto* showing = movies->findChild<QComboBox*>("movieShowingFilter");
    auto* resultCount = movies->findChild<QLabel*>("movieResultCount");
    if (!showing || !resultCount || resultCount->text() != "3 / 3 phim") {
        return false;
    }
    showing->setCurrentIndex(1);
    if (resultCount->text().isEmpty()) { return false; }
    showing->setCurrentIndex(2);
    if (resultCount->text().isEmpty()) { return false; }
    showing->setCurrentIndex(0);
    for (const bool expected : {false, true}) {
        table->selectRow(0);
        confirmDeletion(QMessageBox::Yes);
        button(movies, "Bật / tắt")->click();
        if (context.movies.findMovieById("MOV0001")->isActive() != expected) { return false; }
    }
    table->selectRow(0);
    QTimer::singleShot(0, [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        dialog->findChild<QLineEdit*>()->setText("Phim sau cập nhật");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    });
    button(movies, "Sửa")->click();
    if (context.movies.findMovieById("MOV0001")->getTitle() != "Phim sau cập nhật" ||
        !table->item(0, 1)->text().contains("Phim sau cập nhật")) {
        return false;
    }
    table->selectRow(1);
    confirmDeletion(QMessageBox::Yes);
    button(movies, "Xóa")->click();
    if (table->rowCount() != 3) {
        return false;
    }
    qobject_cast<QPushButton*>(table->cellWidget(1, table->columnCount()-1))->click();
    auto* pages = window.findChild<QStackedWidget*>("pages");
    if (pages->currentWidget()->findChild<QComboBox*>("movieFilter")->currentData() != "MOV0002") {
        return false;
    }
    movies = page(window, "MOVIE_VIEW");
    table->selectRow(2);
    confirmDeletion(QMessageBox::Yes);
    button(movies, "Xóa")->click();
    if (context.movies.findMovieById("MOV0003") || table->rowCount() != 2) {
        return false;
    }
    bool invalidFormKeptOpen = false;
    QTimer::singleShot(0, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        invalidFormKeptOpen = dialog->isVisible() &&
            !dialog->findChild<QLabel*>("movieFormError")->text().isEmpty();
        dialog->reject();
    });
    button(movies, "Thêm phim")->click();
    if (!invalidFormKeptOpen || table->rowCount() != 2) { return false; }
    QTimer::singleShot(0, [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        const auto fields = dialog->findChildren<QLineEdit*>(QString(), Qt::FindDirectChildrenOnly);
        fields[0]->setText("Phim mới");
        fields[1]->setText("Tâm lý");
        const auto dates = dialog->findChildren<QDateEdit*>();
        if (dates.size() != 2) { dialog->reject(); return; }
        dates[0]->setDate(QDate(2026, 1, 1));
        dates[1]->setDate(QDate(2099, 12, 31));
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    });
    button(movies, "Thêm phim")->click();
    if (table->rowCount() != 3 || !table->item(2, 1)->text().contains("Phim mới") ||
        !context.movies.findMovieById(table->item(2, 0)->text().toStdString())) {
        return false;
    }
    search->setText("Phim mới");
    if (!table->isRowHidden(0) || table->isRowHidden(2)) { return false; }
    search->clear();
    bool detailShown = false;
    table->selectRow(2);
    QTimer::singleShot(0, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        detailShown = dialog && dialog->windowTitle() == "Chi tiết phim" &&
                      dialog->findChildren<QLabel*>().size() >= 8;
        if (dialog) { dialog->reject(); }
    });
    button(movies, "Chi tiết")->click();
    if (!detailShown) { return false; }
    auto* rooms = page(window, "ROOM_VIEW");
    table = rooms->findChild<QTableWidget*>();
    auto* roomCount = rooms->findChild<QLabel*>("roomResultCount");
    if (!table || table->rowCount() != 2 || !roomCount ||
        roomCount->text() != "2 / 2 phòng" || !snapshot(window, "phong")) {
        return false;
    }
    auto* roomSearch = rooms->findChild<QLineEdit*>();
    roomSearch->setText("Sao Mai");
    if (!table->isRowHidden(0) || table->isRowHidden(1)) {
        return false;
    }
    roomSearch->setText("không có phòng này");
    if (roomCount->text() != "0 / 2 phòng" ||
        !rooms->findChild<QLabel*>("empty")->isVisible()) {
        return false;
    }
    roomSearch->clear();
    table->selectRow(0);
    QTimer::singleShot(0, [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        dialog->findChild<QLineEdit*>()->setText("Phòng sau cập nhật");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    });
    button(rooms, "Sửa")->click();
    if (context.rooms.findRoomById("ROM0001")->getName() != "Phòng sau cập nhật" ||
        table->item(0, 1)->text() != "Phòng sau cập nhật") {
        return false;
    }
    table->selectRow(0);
    confirmDeletion(QMessageBox::Yes);
    button(rooms, "Xóa")->click();
    if (table->rowCount() != 2) {
        return false;
    }
    table->selectRow(0);
    bool shrinkKeptOpen = false;
    QTimer::singleShot(0, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        const auto dimensions = dialog->findChildren<QSpinBox*>();
        dimensions[0]->setValue(1);
        dimensions[1]->setValue(1);
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        shrinkKeptOpen = dialog->isVisible() &&
            !dialog->findChild<QLabel*>("roomFormError")->text().isEmpty();
        dialog->reject();
    });
    button(rooms, "Sửa")->click();
    if (!shrinkKeptOpen || context.rooms.findRoomById("ROM0001")->getRowCount() != 5 ||
        context.rooms.findRoomById("ROM0001")->getColumnCount() != 8 ||
        table->item(0, 2)->text() != "5 × 8") { return false; }
    bool invalidRoomKeptOpen = false;
    QTimer::singleShot(0, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        invalidRoomKeptOpen = dialog->isVisible() &&
            !dialog->findChild<QLabel*>("roomFormError")->text().isEmpty();
        dialog->reject();
    });
    button(rooms, "Thêm phòng")->click();
    if (!invalidRoomKeptOpen || table->rowCount() != 2) { return false; }
    QTimer::singleShot(0, [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        dialog->findChild<QLineEdit*>(QString(), Qt::FindDirectChildrenOnly)->setText("Phòng mới");
        const auto dimensions = dialog->findChildren<QSpinBox*>();
        dimensions[0]->setValue(4);
        dimensions[1]->setValue(6);
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    });
    button(rooms, "Thêm phòng")->click();
    if (table->rowCount() != 3 || table->item(2, 1)->text() != "Phòng mới" ||
        table->item(2, 2)->text() != "4 × 6" ||
        !context.rooms.findRoomById(table->item(2, 0)->text().toStdString())) {
        return false;
    }
    const QString newRoomId = table->item(2, 0)->text();
    table->selectRow(2);
    confirmDeletion(QMessageBox::Yes);
    button(rooms, "Bật / tắt")->click();
    if (context.rooms.findRoomById(newRoomId.toStdString())->isActive()) { return false; }
    table->selectRow(2);
    confirmDeletion(QMessageBox::Yes);
    button(rooms, "Bật / tắt")->click();
    if (!context.rooms.findRoomById(newRoomId.toStdString())->isActive()) { return false; }
    roomSearch->setText("Phòng mới");
    if (!table->isRowHidden(0) || table->isRowHidden(2)) { return false; }
    roomSearch->clear();
    bool roomDetail = false;
    table->selectRow(2);
    QTimer::singleShot(0, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        roomDetail = dialog && dialog->windowTitle() == "Chi tiết phòng" &&
                     dialog->findChildren<QLabel*>().size() >= 4;
        if (dialog) { dialog->reject(); }
    });
    button(rooms, "Chi tiết")->click();
    if (!roomDetail) { return false; }
    qobject_cast<QPushButton*>(table->cellWidget(1, table->columnCount()-1))->click();
    auto* view = pages->currentWidget();
    auto* picker = view->findChild<QComboBox*>();
    auto* grid = view->findChild<QTableView*>("seatMatrix");
    if (!grid || !picker || picker->currentData() != "ROM0002" ||
        grid->model()->rowCount() != 3 || grid->model()->columnCount() != 5) {
        return false;
    }
    const auto seatLegends = view->findChildren<QLabel*>("seatLegend");
    if (grid->model()->index(0, 0).data(Qt::BackgroundRole).value<QColor>() != QColor("#FEF3C7") ||
        grid->model()->index(2, 3).data(Qt::BackgroundRole).value<QColor>() != QColor("#F3E8FF") ||
        grid->model()->index(0, 3).data(Qt::BackgroundRole).value<QColor>() != QColor("#F1F5F9") ||
        grid->model()->index(0, 3).data() != "+" ||
        grid->model()->headerData(0, Qt::Vertical) != "A" ||
        grid->model()->headerData(0, Qt::Horizontal) != "1" ||
        grid->horizontalHeader()->defaultSectionSize() != 88 ||
        grid->verticalHeader()->defaultSectionSize() != 62 || seatLegends.size() != 4 ||
        seatLegends[0]->text() != QString::fromUtf8("Ghế thường") ||
        seatLegends[2]->text() != QString::fromUtf8("Ghế đôi") ||
        seatLegends[3]->text() != QString::fromUtf8("Không có ghế (+)")) {
        return false;
    }
    bool showtimeWithoutTicketEditable = false;
    editSeat(grid, 0, 0, [&](QDialog* dialog) {
        auto* type = dialog->findChild<QComboBox*>();
        showtimeWithoutTicketEditable = type && type->isEnabled() && button(dialog, "Xóa ghế");
        dialog->reject();
    });
    if (!showtimeWithoutTicketEditable) { return false; }
    picker->setCurrentIndex(picker->findData("ROM0001"));
    QApplication::processEvents();
    if (grid->model()->rowCount() != 5 || grid->model()->columnCount() != 8 ||
        !grid->viewport()->rect().intersects(grid->visualRect(grid->model()->index(0, 7))) || !snapshot(window, "ghe")) {
        return false;
    }
    if (grid->model()->index(0, 0).data(Qt::BackgroundRole).value<QColor>() != QColor("#DBEAFE") ||
        grid->model()->index(1, 0).data(Qt::BackgroundRole).value<QColor>() != QColor("#FEF3C7") ||
        grid->model()->index(4, 3).data(Qt::BackgroundRole).value<QColor>() != QColor("#F3E8FF") ||
        grid->model()->index(0, 3).data(Qt::BackgroundRole).value<QColor>() != QColor("#F1F5F9")) {
        return false;
    }
    auto* roomInfo = view->findChild<QLabel*>("seatRoomInfo");
    if (!roomInfo || !roomInfo->text().contains("5 hàng × 8 cột") ||
        !roomInfo->text().contains("6 ghế") || !roomInfo->text().contains("Đang hoạt động")) {
        return false;
    }
    bool rejectedSeatKeptOpen = false;
    editSeat(grid, 0, 3, [&](QDialog* dialog) {
        auto blocker = std::make_unique<Seat>("ROM0001", "OTHER", 1, 4, SeatType::STANDARD);
        const bool blocked = context.seats.addSeat(blocker.get());
        if (blocked) { blocker.release(); }
        auto* type = dialog->findChild<QComboBox*>();
        type->setCurrentText("VIP");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        auto* error = dialog->findChild<QLabel*>("seatFormError");
        rejectedSeatKeptOpen = blocked && dialog->isVisible() && error && !error->text().isEmpty() &&
                               type->currentText() == "VIP";
        dialog->reject();
    });
    const bool removedBlockedSeat = context.seats.removeSeat("ROM0001", "OTHER");
    picker->setCurrentIndex(picker->findData("ROM0002"));
    picker->setCurrentIndex(picker->findData("ROM0001"));
    if (!rejectedSeatKeptOpen || !removedBlockedSeat ||
        grid->model()->index(0, 3).data() != "+") {
        return false;
    }
    auto setType = [](QDialog* dialog) {
        dialog->findChild<QComboBox*>()->setCurrentText("COUPLE");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    };
    editSeat(grid, 0, 3, setType);
    const auto* added = context.seats.findSeatById("ROM0001", "A04");
    if (!added || added->getSeatType() != SeatType::COUPLE) {
        return false;
    }
    auto duplicate = std::make_unique<Seat>("ROM0001", "OTHER", 1, 4, SeatType::STANDARD);
    if (context.seats.addSeat(duplicate.get())) {
        duplicate.release();
        return false;
    }
    editSeat(grid, 0, 0, setType);
    if (context.seats.findSeatById("ROM0001", "A01")->getSeatType() != SeatType::COUPLE ||
        context.seats.findSeatById("ROM0002", "A01")->getSeatType() != SeatType::VIP) {
        return false;
    }
    editSeat(grid, 0, 3, [](QDialog* dialog) {
        confirmDeletion(QMessageBox::No);
        button(dialog, "Xóa ghế")->click();
        dialog->reject();
    });
    if (!context.seats.findSeatById("ROM0001", "A04")) {
        return false;
    }
    editSeat(grid, 0, 3, [](QDialog* dialog) {
        confirmDeletion(QMessageBox::Yes);
        button(dialog, "Xóa ghế")->click();
    });
    if (context.seats.findSeatById("ROM0001", "A04") || grid->model()->index(0, 3).data() != "+") {
        return false;
    }
    if (!testPeople(window, context) || !testSchedule(window, context)) { return false; }
    auto* seatPage = page(window, "SEAT_VIEW");
    auto* seatMap = seatPage->findChild<SeatMapView*>("seatMap");
    if (!seatMap || !context.rooms.findRoomById("ROM0003")) { return false; }
    seatMap->refresh("ROM0003");
    auto* newGrid = seatPage->findChild<QTableView*>("seatMatrix");
    if (newGrid->model()->index(0, 0).data() != "+") { return false; }
    const auto start = QDateTime(QDate::currentDate().addDays(10), QTime(12, 0));
    const auto format = QString("yyyy-MM-dd'T'HH:mm:ss");
    bool showAdded = false;
    editSeat(newGrid, 0, 0, [&](QDialog* dialog) {
        auto show = std::make_unique<Showtime>("", "MOV0001", "ROM0003", start.toString(format).toStdString(),
                                              start.addSecs(105 * 60).toString(format).toStdString(), ShowtimeStatus::SCHEDULED);
        showAdded = context.showtimes.addShowtime(show.get());
        if (showAdded) { show.release(); }
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    });
    return showAdded && context.seats.findSeatById("ROM0003", "A01") &&
        newGrid->model()->index(0, 0).data() == "A01";
}

bool testReadOnlyCatalog(MainWindow& window)
{
    for (const QString permission : {"MOVIE_VIEW", "ROOM_VIEW"}) {
        auto* view = page(window, permission);
        if (!view || button(view, "Sửa") || button(view, "Xóa") ||
            button(view, permission == "MOVIE_VIEW" ? "Thêm phim" : "Thêm phòng")) {
            return false;
        }
    }
    auto* view = page(window, "SEAT_VIEW");
    auto* grid = view->findChild<QTableView*>("seatMatrix");
    bool readOnly = false;
    editSeat(grid, 0, 0, [&](QDialog* dialog) {
        readOnly = !dialog->findChild<QComboBox*>()->isEnabled() && !button(dialog, "Xóa ghế");
        dialog->reject();
    });
    auto* members = page(window, "MEMBER_VIEW");
    auto* shows = page(window, "SHOWTIME_VIEW");
    return readOnly && !page(window, "STAFF_VIEW") && members && button(members, "Sửa")
        && shows && !button(shows, "Sửa");
}
