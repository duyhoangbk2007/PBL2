#include "ShowtimeManagementView.h"
#include "../business/ShowtimeService.h"
#include "../business/MovieService.h"
#include "../business/RoomService.h"
#include "../utils/DateTime.h"
#include <QComboBox>
#include <QDateEdit>
#include <QDateTimeEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QItemSelectionModel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>
#include <exception>

namespace {
const QString isoFormat = "yyyy-MM-dd'T'HH:mm:ss";
const QDate allDates(1900, 1, 1);

void addOption(QComboBox* box, const QString& caption, const QString& key)
{
    if (box->findData(key) < 0) {
        box->addItem(caption, key);
    }
}

void fillMovies(QComboBox* box, MovieService& movies, bool activeOnly)
{
    for (int i = 0; i < movies.getMovieCount(); ++i) {
        const Movie* movie = movies.getMovieAt(i);
        if (movie && (!activeOnly || movie->isActive())) {
            const QString id = QString::fromStdString(movie->getMovieId());
            addOption(box, QString::fromStdString(movie->getTitle()) + " · " + id, id);
        }
    }
}

void fillRooms(QComboBox* box, RoomService& rooms, bool activeOnly)
{
    for (int i = 0; i < rooms.getRoomCount(); ++i) {
        const Room* room = rooms.getRoomAt(i);
        if (room && (!activeOnly || room->isActive())) {
            const QString id = QString::fromStdString(room->getRoomId());
            addOption(box, QString::fromStdString(room->getName()) + " · " + id, id);
        }
    }
}

QString caption(QComboBox* box, const QString& id)
{
    const int index = box->findData(id);
    return index >= 0 ? box->itemText(index) : id;
}

QString statusText(const Showtime& show, const QString& now)
{
    if (show.getStatus() == ShowtimeStatus::CANCELLED) { return QString::fromUtf8("Đã hủy"); }
    if (now < QString::fromStdString(show.getStartAt())) { return QString::fromUtf8("Sắp chiếu"); }
    if (now < QString::fromStdString(show.getEndAt())) { return QString::fromUtf8("Đang chiếu"); }
    return QString::fromUtf8("Đã kết thúc");
}

QString statusKey(const Showtime& show, const QString& now)
{
    if (show.getStatus() == ShowtimeStatus::CANCELLED) { return "CANCELLED"; }
    if (now < QString::fromStdString(show.getStartAt())) { return "UPCOMING"; }
    if (now < QString::fromStdString(show.getEndAt())) { return "RUNNING"; }
    return "FINISHED";
}

QString displayTime(const QString& iso)
{
    QString result = iso;
    return result.replace('T', ' ');
}
}

ShowtimeManagementView::ShowtimeManagementView(ShowtimeService& service, MovieService& movies, RoomService& rooms,
                                               AuthService& auth, bool transactionReady)
    : CatalogView({"Mã suất", "Phim", "Phòng", "Thời gian", "Trạng thái"}),
      service(service), movies(movies), rooms(rooms), auth(auth), transactionReady(transactionReady),
      byMovie(new QComboBox), byRoom(new QComboBox), byDate(new QDateEdit), byStatus(new QComboBox),
      resultCount(new QLabel(this)), emptyState(new QLabel("Không có suất chiếu phù hợp.", this))
{
    search->setPlaceholderText("Tìm mã suất, phim hoặc phòng…");
    resultCount->setObjectName("showtimeResultCount");
    toolbar->insertWidget(1, resultCount);
    emptyState->setObjectName("empty");
    emptyState->setAlignment(Qt::AlignCenter);
    emptyState->setWordWrap(true);
    layout()->addWidget(emptyState);

    action("Thêm suất chiếu", auth.hasPermission("SHOWTIME_ADD") && transactionReady, [this] { form(true); });
    action("Chi tiết", auth.hasPermission("SHOWTIME_VIEW"), [this] { detail(); });
    action("Sửa", auth.hasPermission("SHOWTIME_UPDATE") && transactionReady, [this] { form(false); });
    action("Hủy suất", auth.hasPermission("SHOWTIME_CANCEL") && transactionReady, [this] { cancel(); });
    action("Xóa suất", auth.hasPermission("SHOWTIME_DELETE") && transactionReady, [this] { remove(); });
    for (auto* button : findChildren<QPushButton*>()) {
        if (button->text() == QString::fromUtf8("Sửa")) { editButton = button; }
        if (button->text() == QString::fromUtf8("Hủy suất")) { cancelButton = button; }
        if (button->text() == QString::fromUtf8("Xóa suất")) { removeButton = button; }
    }
    connect(table->selectionModel(), &QItemSelectionModel::currentRowChanged,
            this, [this] { updateActions(); });

    auto* filters = new QHBoxLayout;
    auto addFilter = [&](const QString& title, QComboBox* box) {
        auto* stack = new QVBoxLayout;
        stack->addWidget(new QLabel(title));
        box->setAccessibleName(title);
        box->setMinimumContentsLength(8);
        box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        stack->addWidget(box);
        filters->addLayout(stack, 1);
        connect(box, &QComboBox::currentIndexChanged, this, [this] { filter(); });
    };
    addFilter("Phim", byMovie);
    addFilter("Phòng", byRoom);
    auto* dateStack = new QVBoxLayout;
    dateStack->addWidget(new QLabel("Ngày chiếu"));
    byDate->setObjectName("showtimeDateFilter");
    byDate->setAccessibleName("Ngày chiếu");
    byDate->setCalendarPopup(true);
    byDate->setDisplayFormat("yyyy-MM-dd");
    byDate->setMinimumDate(allDates);
    byDate->setSpecialValueText("Tất cả ngày");
    byDate->setDate(allDates);
    dateStack->addWidget(byDate);
    filters->addLayout(dateStack, 1);
    connect(byDate, &QDateEdit::dateChanged, this, [this] { filter(); });
    addFilter("Trạng thái", byStatus);
    byStatus->addItem("Tất cả trạng thái");
    byStatus->addItem(QString::fromUtf8("Sắp chiếu"), "UPCOMING");
    byStatus->addItem(QString::fromUtf8("Đang chiếu"), "RUNNING");
    byStatus->addItem(QString::fromUtf8("Đã kết thúc"), "FINISHED");
    byStatus->addItem(QString::fromUtf8("Đã hủy"), "CANCELLED");
    byMovie->setObjectName("movieFilter");
    auto* reset = new QPushButton("Xóa bộ lọc");
    filters->addWidget(reset, 0, Qt::AlignBottom);
    connect(reset, &QPushButton::clicked, this, [this] {
        search->clear();
        byMovie->setCurrentIndex(0);
        byRoom->setCurrentIndex(0);
        byDate->setDate(allDates);
        byStatus->setCurrentIndex(0);
        filter();
    });
    static_cast<QVBoxLayout*>(layout())->insertLayout(1, filters);
    refresh();
}

void ShowtimeManagementView::refresh(const QString& movieId)
{
    const QString keepId = selectedId();
    const QString keepMovie = movieId.isEmpty() ? byMovie->currentData().toString() : movieId;
    const QString keepRoom = movieId.isEmpty() ? byRoom->currentData().toString() : QString();
    const QDate keepDate = movieId.isEmpty() ? byDate->date() : allDates;
    const QString keepStatus = movieId.isEmpty() ? byStatus->currentData().toString() : QString();
    try {
        QSignalBlocker movieSignals(byMovie), roomSignals(byRoom), dateSignals(byDate), statusSignals(byStatus);
        byMovie->clear();
        byRoom->clear();
        byMovie->addItem("Tất cả phim");
        byRoom->addItem("Tất cả phòng");
        if (auth.hasPermission("MOVIE_VIEW")) {
            fillMovies(byMovie, movies, false);
        }
        if (auth.hasPermission("ROOM_VIEW")) {
            fillRooms(byRoom, rooms, false);
        }
        QStringList rows;
        const QString now = QString::fromStdString(DateTime::getCurrentDateTime());
        const int count = service.getShowtimeCount();
        for (int i = 0; i < count; ++i) {
            const Showtime* show = service.getShowtimeAt(i);
            if (!show) {
                continue;
            }
            const QString movie = QString::fromStdString(show->getMovieId());
            const QString room = QString::fromStdString(show->getRoomId());
            const QString start = QString::fromStdString(show->getStartAt());
            const QString end = QString::fromStdString(show->getEndAt());
            addOption(byMovie, movie, movie);
            addOption(byRoom, room, room);
            rows << QString::fromStdString(show->getShowtimeId())
                 << caption(byMovie, movie) << caption(byRoom, room)
                 << (displayTime(start) + "\nđến " + displayTime(end))
                 << statusText(*show, now)
                 << movie << room << start.left(10)
                 << statusKey(*show, now);
        }
        table->setRowCount(0);
        for (int i = 0; i + 8 < rows.size(); i += 9) {
            append(rows.mid(i, 5), {}, {});
            const int row = table->rowCount() - 1;
            for (int col = 0; col < 4; ++col) {
                table->item(row, col + 1)->setData(Qt::UserRole, rows.at(i + 5 + col));
            }
        }
        byMovie->setCurrentIndex(qMax(0, byMovie->findData(keepMovie)));
        byRoom->setCurrentIndex(qMax(0, byRoom->findData(keepRoom)));
        byDate->setDate(keepDate);
        byStatus->setCurrentIndex(qMax(0, byStatus->findData(keepStatus)));
        if (!movieId.isEmpty()) {
            search->clear();
        }
        filter();
        for (int row = 0; row < table->rowCount(); ++row) {
            if (!table->isRowHidden(row) && table->item(row, 0)->text() == keepId) {
                table->selectRow(row);
                break;
            }
        }
        updateActions();
    } catch (const std::exception& error) {
        status->setText("Không tải được danh sách suất chiếu: " + QString::fromUtf8(error.what()));
        table->setRowCount(0);
        resultCount->setText("Không thể tải dữ liệu");
        emptyState->setText("Không thể tải danh sách suất chiếu.");
        emptyState->show();
        updateActions();
    }
}

void ShowtimeManagementView::filter()
{
    const QString query = search->text().trimmed();
    int visible = 0;
    for (int row = 0; row < table->rowCount(); ++row) {
        const auto* id = table->item(row, 0);
        const auto* movie = table->item(row, 1);
        const auto* room = table->item(row, 2);
        const bool textMatch = id->text().contains(query, Qt::CaseInsensitive) ||
            movie->text().contains(query, Qt::CaseInsensitive) ||
            room->text().contains(query, Qt::CaseInsensitive) ||
            table->item(row, 3)->text().contains(query, Qt::CaseInsensitive);
        const bool match = (byMovie->currentIndex() <= 0 || movie->data(Qt::UserRole) == byMovie->currentData()) &&
            (byRoom->currentIndex() <= 0 || room->data(Qt::UserRole) == byRoom->currentData()) &&
            (byDate->date() == allDates || table->item(row, 3)->data(Qt::UserRole) == byDate->date().toString("yyyy-MM-dd")) &&
            (byStatus->currentIndex() <= 0 || table->item(row, 4)->data(Qt::UserRole) == byStatus->currentData());
        const bool show = textMatch && match;
        table->setRowHidden(row, !show);
        visible += show ? 1 : 0;
    }
    resultCount->setText(QString("%1 / %2 suất").arg(visible).arg(table->rowCount()));
    emptyState->setText("Không có suất chiếu phù hợp.");
    emptyState->setVisible(visible == 0);
    updateActions();
}

void ShowtimeManagementView::updateActions()
{
    const QString id = selectedId();
    bool futureScheduled = false;
    if (!id.isEmpty()) {
        try {
            const Showtime* show = service.findShowtimeById(id.toStdString());
            futureScheduled = show && show->getStatus() == ShowtimeStatus::SCHEDULED &&
                DateTime::isBefore(DateTime::getCurrentDateTime(), show->getStartAt());
        } catch (const std::exception&) {
            // The Service remains responsible for reporting data or permission errors on action.
        }
    }
    if (editButton) {
        editButton->setEnabled(futureScheduled);
        editButton->setToolTip(futureScheduled ? QString() :
            QString::fromUtf8("Chỉ sửa suất sắp chiếu, chưa bắt đầu; Service còn kiểm tra lịch sử vé."));
    }
    if (cancelButton) {
        cancelButton->setEnabled(futureScheduled);
        cancelButton->setToolTip(futureScheduled ? QString() :
            QString::fromUtf8("Chỉ hủy suất sắp chiếu, chưa bắt đầu; Service còn kiểm tra vé SOLD."));
    }
    if (removeButton) {
        removeButton->setEnabled(!id.isEmpty());
        removeButton->setToolTip(QString::fromUtf8("Xóa không phụ thuộc thời gian; Service chỉ cho xóa khi không có lịch sử Ticket hoặc Invoice."));
    }
}

void ShowtimeManagementView::detail()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một suất chiếu trong danh sách.");
        return;
    }
    const Showtime* show = service.findShowtimeById(id.toStdString());
    if (!show) {
        status->setText("Suất chiếu không còn trong danh sách.");
        refresh();
        return;
    }
    const QString movieId = QString::fromStdString(show->getMovieId());
    const QString roomId = QString::fromStdString(show->getRoomId());
    const QString startAt = QString::fromStdString(show->getStartAt());
    const QString endAt = QString::fromStdString(show->getEndAt());
    const QString state = statusText(*show, QString::fromStdString(DateTime::getCurrentDateTime()));
    QDialog dialog(this);
    dialog.setWindowTitle("Chi tiết suất chiếu");
    QFormLayout fields(&dialog);
    fields.addRow("Mã suất", new QLabel(id, &dialog));
    fields.addRow("Phim", new QLabel(caption(byMovie, movieId), &dialog));
    fields.addRow("Phòng", new QLabel(caption(byRoom, roomId), &dialog));
    fields.addRow("Bắt đầu", new QLabel(displayTime(startAt), &dialog));
    fields.addRow("Kết thúc", new QLabel(displayTime(endAt), &dialog));
    fields.addRow("Trạng thái", new QLabel(state, &dialog));
    QDialogButtonBox buttons(QDialogButtonBox::Close, &dialog);
    fields.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

void ShowtimeManagementView::form(bool creating)
{
    if (!transactionReady || !auth.hasPermission(creating ? "SHOWTIME_ADD" : "SHOWTIME_UPDATE")) {
        status->setText("Bạn không có quyền thao tác hoặc dữ liệu giao dịch chưa sẵn sàng.");
        return;
    }
    if (!auth.hasPermission("MOVIE_VIEW") || !auth.hasPermission("ROOM_VIEW")) {
        status->setText("Cần quyền xem phim và phòng để chọn lịch chiếu.");
        return;
    }
    const QString id = creating ? QString() : selectedId();
    if (!creating && id.isEmpty()) {
        status->setText("Hãy chọn một suất chiếu trong danh sách.");
        return;
    }
    QString movieId, roomId, startValue;
    if (!creating) {
        const Showtime* show = service.findShowtimeById(id.toStdString());
        if (!show) {
            status->setText("Suất chiếu không còn trong danh sách.");
            refresh();
            return;
        }
        if (show->getStatus() != ShowtimeStatus::SCHEDULED ||
            !DateTime::isBefore(DateTime::getCurrentDateTime(), show->getStartAt())) {
            status->setText(QString::fromUtf8("Suất đã hủy hoặc đã bắt đầu; không thể sửa thời gian, phim hoặc phòng."));
            updateActions();
            return;
        }
        movieId = QString::fromStdString(show->getMovieId());
        roomId = QString::fromStdString(show->getRoomId());
        startValue = QString::fromStdString(show->getStartAt());
    }
    QDialog dialog(this);
    dialog.setWindowTitle(creating ? "Thêm suất chiếu" : "Sửa suất chiếu");
    QFormLayout fields(&dialog);
    fields.addRow("Mã suất", new QLabel(creating ? "Hệ thống cấp" : id, &dialog));
    QComboBox movie(&dialog), room(&dialog);
    movie.setObjectName("showtimeMovieInput");
    room.setObjectName("showtimeRoomInput");
    movie.addItem("Chọn phim…");
    room.addItem("Chọn phòng…");
    fillMovies(&movie, movies, true);
    fillRooms(&room, rooms, true);
    if (!creating) {
        if (movie.findData(movieId) < 0) { movie.addItem(caption(byMovie, movieId), movieId); }
        if (room.findData(roomId) < 0) { room.addItem(caption(byRoom, roomId), roomId); }
        movie.setCurrentIndex(movie.findData(movieId));
        room.setCurrentIndex(room.findData(roomId));
    }
    fields.addRow("Phim", &movie);
    fields.addRow("Phòng", &room);
    const QDateTime initial = creating ? QDateTime::currentDateTime().addDays(1) :
        QDateTime::fromString(startValue, isoFormat);
    QDateTimeEdit start(initial, &dialog);
    start.setObjectName("showtimeStartInput");
    start.setDisplayFormat("yyyy-MM-dd HH:mm:ss");
    start.setCalendarPopup(true);
    fields.addRow("Bắt đầu", &start);
    QLabel end(&dialog);
    end.setObjectName("showtimeEndPreview");
    fields.addRow("Kết thúc", &end);
    fields.addRow("Trạng thái", new QLabel(QString::fromUtf8("Sắp chiếu"), &dialog));
    QLabel error(&dialog);
    error.setObjectName("showtimeFormError");
    error.setTextFormat(Qt::PlainText);
    error.setWordWrap(true);
    fields.addRow(&error);
    auto preview = [&] {
        end.clear();
        try {
            if (movie.currentIndex() <= 0) {
                end.setText("Chọn phim để tính giờ kết thúc.");
                return;
            }
            const Movie* selected = movies.findMovieById(movie.currentData().toString().toStdString());
            if (!selected) {
                end.setText("Không tìm thấy phim.");
                return;
            }
            const QString startAt = start.dateTime().toString(isoFormat);
            const std::string endAt = DateTime::addMinutes(startAt.toStdString(), selected->getDurationMinutes());
            end.setText(displayTime(QString::fromStdString(endAt)));
        } catch (const std::exception& exception) {
            end.setText("Không tính được giờ kết thúc: " + QString::fromUtf8(exception.what()));
        }
    };
    connect(&movie, &QComboBox::currentIndexChanged, &dialog, preview);
    connect(&start, &QDateTimeEdit::dateTimeChanged, &dialog, preview);
    preview();
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons.button(QDialogButtonBox::Ok)->setText(QString::fromUtf8("Lưu thay đổi"));
    buttons.button(QDialogButtonBox::Cancel)->setText(QString::fromUtf8("Hủy bỏ"));
    fields.addRow(&buttons);
    bool changed = false;
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        error.clear();
        if (movie.currentIndex() <= 0 || room.currentIndex() <= 0) {
            error.setText("Hãy chọn phim và phòng chiếu.");
            return;
        }
        try {
            if (!auth.hasPermission(creating ? "SHOWTIME_ADD" : "SHOWTIME_UPDATE") ||
                !auth.hasPermission("MOVIE_VIEW") || !auth.hasPermission("ROOM_VIEW")) {
                error.setText("Quyền thao tác hoặc quyền xem phim/phòng đã thay đổi.");
                return;
            }
            if (!creating) {
                const Showtime* current = service.findShowtimeById(id.toStdString());
                if (!current) {
                    error.setText("Suất chiếu không còn tồn tại. Đóng form để tải lại.");
                    return;
                }
                if (current->getStatus() != ShowtimeStatus::SCHEDULED ||
                    !DateTime::isBefore(DateTime::getCurrentDateTime(), current->getStartAt())) {
                    error.setText(QString::fromUtf8("Suất đã hủy hoặc đã bắt đầu; không thể sửa."));
                    updateActions();
                    return;
                }
            }
            const QString selectedMovie = movie.currentData().toString();
            const QString selectedRoom = room.currentData().toString();
            const Movie* film = movies.findMovieById(selectedMovie.toStdString());
            if (!film || !rooms.findRoomById(selectedRoom.toStdString())) {
                error.setText("Phim hoặc phòng không còn tồn tại. Đóng form để tải lại.");
                return;
            }
            const std::string startAt = start.dateTime().toString(isoFormat).toStdString();
            if (!DateTime::isBefore(DateTime::getCurrentDateTime(), startAt)) {
                error.setText(QString::fromUtf8("Giờ bắt đầu phải ở tương lai."));
                return;
            }
            const std::string endAt = DateTime::addMinutes(startAt, film->getDurationMinutes());
            Showtime values(id.toStdString(), selectedMovie.toStdString(), selectedRoom.toStdString(),
                            startAt, endAt, ShowtimeStatus::SCHEDULED);
            if (!(creating ? service.addShowtime(&values) : service.updateShowtime(values))) {
                error.setText(QString::fromUtf8("Service từ chối thao tác. Kiểm tra lịch chiếu và lịch sử vé; không thể xác định thêm nguyên nhân qua API hiện có."));
                return;
            }
            changed = true;
            dialog.accept();
        } catch (const std::exception& exception) {
            error.setText("Không lưu được suất chiếu: " + QString::fromUtf8(exception.what()));
        }
    });
    dialog.exec();
    if (changed) {
        refresh();
        if (!creating) {
            for (int row = 0; row < table->rowCount(); ++row) {
                if (!table->isRowHidden(row) && table->item(row, 0)->text() == id) {
                    table->selectRow(row);
                    break;
                }
            }
        }
        status->setText("Đã cập nhật suất chiếu trong bộ nhớ. Chưa ghi xuống tệp.");
    }
}

void ShowtimeManagementView::cancel()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một suất chiếu trong danh sách.");
        return;
    }
    const Showtime* selected = service.findShowtimeById(id.toStdString());
    if (!selected || selected->getStatus() != ShowtimeStatus::SCHEDULED ||
        !DateTime::isBefore(DateTime::getCurrentDateTime(), selected->getStartAt())) {
        status->setText(QString::fromUtf8("Chỉ hủy suất sắp chiếu chưa bắt đầu."));
        updateActions();
        return;
    }
    if (QMessageBox::question(this, "Hủy suất chiếu", "Hủy suất " + id + "? Vé đã bán không được tự động hủy hoặc hoàn tiền.",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        if (!service.findShowtimeById(id.toStdString()) || !service.cancelShowtime(id.toStdString())) {
            status->setText(QString::fromUtf8("Service từ chối hủy suất; không thể xác định thêm nguyên nhân qua API hiện có."));
            return;
        }
        refresh();
        status->setText("Đã hủy suất trong bộ nhớ. Chưa ghi xuống tệp.");
    } catch (const std::exception& exception) {
        status->setText("Không thể hủy suất: " + QString::fromUtf8(exception.what()));
    }
}

void ShowtimeManagementView::remove()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một suất chiếu trong danh sách.");
        return;
    }
    if (QMessageBox::question(this, "Xóa suất chiếu", "Xóa hẳn suất " + id + "?",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    try {
        if (!service.findShowtimeById(id.toStdString()) || !service.removeShowtime(id.toStdString())) {
            status->setText(QString::fromUtf8("Service từ chối xóa suất. Việc xóa không phụ thuộc thời gian nhưng yêu cầu không có Ticket hoặc Invoice tham chiếu."));
            return;
        }
        refresh();
        status->setText("Đã xóa suất trong bộ nhớ. Chưa ghi xuống tệp.");
    } catch (const std::exception& exception) {
        status->setText("Không thể xóa suất: " + QString::fromUtf8(exception.what()));
    }
}
