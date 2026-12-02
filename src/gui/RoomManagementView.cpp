#include "RoomManagementView.h"
#include "../business/RoomService.h"
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>
#include <QTableWidget>
#include <exception>

RoomManagementView::RoomManagementView(RoomService& service, AuthService& auth)
    : CatalogView({"Mã phòng", "Phòng chiếu", "Kích thước", "Trạng thái", "Sơ đồ"}),
      service(service), auth(auth)
{
    search->setPlaceholderText("Tìm mã hoặc tên phòng…");
    resultCount = new QLabel(this);
    resultCount->setObjectName("roomResultCount");
    toolbar->insertWidget(1, resultCount);
    emptyState = new QLabel("Không có phòng phù hợp.", this);
    emptyState->setObjectName("empty");
    emptyState->setAlignment(Qt::AlignCenter);
    emptyState->setWordWrap(true);
    layout()->addWidget(emptyState);

    action("Thêm phòng", auth.hasPermission("ROOM_ADD"), [this] { add(); });
    action("Chi tiết", auth.hasPermission("ROOM_VIEW"), [this] { detail(); });
    action("Sửa", auth.hasPermission("ROOM_UPDATE"), [this] { edit(); });
    action("Bật / tắt", auth.hasPermission("ROOM_UPDATE"), [this] { toggleActive(); });
    action("Xóa", auth.hasPermission("ROOM_DELETE"), [this] { remove(); });
    refresh();
}

void RoomManagementView::filter()
{
    const QString query = search->text().trimmed();
    int visible = 0;
    for (int row = 0; row < table->rowCount(); ++row) {
        const bool matches = table->item(row, 0)->text().contains(query, Qt::CaseInsensitive) ||
                             table->item(row, 1)->text().contains(query, Qt::CaseInsensitive);
        table->setRowHidden(row, !matches);
        visible += matches ? 1 : 0;
    }
    resultCount->setText(QString::number(visible) + " / " +
                         QString::number(table->rowCount()) + " phòng");
    emptyState->setVisible(visible == 0);
}

void RoomManagementView::refresh(const QString& preferredRoomId)
{
    const QString keepId = preferredRoomId.isEmpty() ? selectedId() : preferredRoomId;
    try {
        QStringList rows;
        const int count = service.getRoomCount();
        for (int i = 0; i < count; ++i) {
            const Room* room = service.getRoomAt(i);
            if (room == nullptr) {
                continue;
            }
            rows << QString::fromStdString(room->getRoomId())
                 << QString::fromStdString(room->getName())
                 << (QString::number(room->getRowCount()) + " × " +
                     QString::number(room->getColumnCount()))
                 << (room->isActive() ? "Hoạt động" : "Ngừng hoạt động");
        }
        table->setRowCount(0);
        for (int i = 0; i + 3 < rows.size(); i += 4) {
            const QString id = rows.at(i);
            append(rows.mid(i, 4), auth.hasPermission("SEAT_VIEW") ? "Xem ghế →" : "", id);
        }
        emptyState->setText("Không có phòng phù hợp.");
        filter();
        for (int row = 0; row < table->rowCount(); ++row) {
            if (!table->isRowHidden(row) && table->item(row, 0)->text() == keepId) {
                table->selectRow(row);
                break;
            }
        }
    } catch (const std::exception& error) {
        status->setText("Không tải được danh sách phòng: " + QString::fromUtf8(error.what()));
        table->setRowCount(0);
        resultCount->setText("Không thể tải dữ liệu");
        emptyState->setText("Không thể tải danh sách phòng.");
        emptyState->show();
    }
}

void RoomManagementView::showForm(const QString& roomId)
{
    const bool creating = roomId.isEmpty();
    QString nameValue;
    int rowValue = 1;
    int columnValue = 1;
    bool active = true;
    bool hasShowtimes = false;
    if (!creating) {
        const Room* room = service.findRoomById(roomId.toStdString());
        if (room == nullptr) {
            status->setText("Phòng không còn trong danh sách.");
            refresh();
            return;
        }
        nameValue = QString::fromStdString(room->getName());
        rowValue = room->getRowCount();
        columnValue = room->getColumnCount();
        active = room->isActive();
        hasShowtimes = room->getShowtimeCount() > 0;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(creating ? "Thêm phòng" : "Sửa phòng");
    QFormLayout form(&dialog);
    if (!creating) {
        form.addRow("Mã phòng", new QLabel(roomId, &dialog));
    }
    QLineEdit name(nameValue, &dialog);
    form.addRow("Tên phòng", &name);
    QSpinBox* rows = CatalogUi::number(form, "Số hàng", rowValue, 1);
    QSpinBox* columns = CatalogUi::number(form, "Số cột", columnValue, 1);
    QComboBox initialState(&dialog);
    if (creating) {
        initialState.addItems({"Hoạt động", "Ngừng hoạt động"});
        form.addRow("Trạng thái", &initialState);
    } else {
        form.addRow("Trạng thái", new QLabel(active ? "Hoạt động" : "Ngừng hoạt động", &dialog));
        if (hasShowtimes) {
            rows->setEnabled(false);
            columns->setEnabled(false);
            form.addRow(new QLabel("Phòng đã có suất chiếu: không đổi kích thước.", &dialog));
        }
    }
    QLabel error(&dialog);
    error.setObjectName("roomFormError");
    error.setTextFormat(Qt::PlainText);
    error.setWordWrap(true);
    form.addRow(&error);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form.addRow(&buttons);
    bool changed = false;
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (name.text().trimmed().isEmpty() || name.text().contains('|')) {
            error.setText("Nhập tên phòng hợp lệ.");
            return;
        }
        const bool requestedActive = creating ? initialState.currentIndex() == 0 : active;
        Room values(roomId.toStdString(), name.text().trimmed().toStdString(),
                    rows->value(), columns->value(), requestedActive);
        try {
            if (!(creating ? service.addRoom(&values) : service.updateRoom(values))) {
                error.setText("Service từ chối thao tác. Kiểm tra kích thước, ghế và suất chiếu liên kết.");
                return;
            }
            changed = true;
            dialog.accept();
        } catch (const std::exception& exception) {
            error.setText("Không lưu được phòng: " + QString::fromUtf8(exception.what()));
        }
    });
    dialog.exec();
    if (changed) {
        status->setText("Đã cập nhật phòng trong bộ nhớ. Chưa ghi xuống tệp.");
        refresh(roomId);
        if (creating && table->rowCount() > 0 &&
            !table->isRowHidden(table->rowCount() - 1)) {
            table->selectRow(table->rowCount() - 1);
        }
    }
}

void RoomManagementView::add()
{
    showForm({});
}

void RoomManagementView::edit()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một phòng trong danh sách.");
        return;
    }
    showForm(id);
}

void RoomManagementView::detail()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một phòng trong danh sách.");
        return;
    }
    const Room* room = service.findRoomById(id.toStdString());
    if (room == nullptr) {
        status->setText("Phòng không còn trong danh sách.");
        refresh();
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle("Chi tiết phòng");
    QFormLayout form(&dialog);
    form.addRow("Mã phòng", new QLabel(id, &dialog));
    form.addRow("Tên phòng", new QLabel(QString::fromStdString(room->getName()), &dialog));
    form.addRow("Kích thước", new QLabel(QString::number(room->getRowCount()) + " × " +
                                         QString::number(room->getColumnCount()), &dialog));
    form.addRow("Trạng thái", new QLabel(room->isActive() ? "Hoạt động" : "Ngừng hoạt động", &dialog));
    QDialogButtonBox buttons(QDialogButtonBox::Close, &dialog);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

void RoomManagementView::toggleActive()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một phòng trong danh sách.");
        return;
    }
    const Room* room = service.findRoomById(id.toStdString());
    if (room == nullptr) {
        status->setText("Phòng không còn trong danh sách.");
        refresh();
        return;
    }
    const bool activate = !room->isActive();
    const QString caption = activate ? "Kích hoạt phòng" : "Ngừng hoạt động";
    if (QMessageBox::question(this, caption, caption + " " + id + "?",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    if (!service.setRoomActive(id.toStdString(), activate)) {
        status->setText("Không thể đổi trạng thái phòng. Kiểm tra suất chiếu tương lai.");
        return;
    }
    status->setText("Đã đổi trạng thái phòng trong bộ nhớ. Chưa ghi xuống tệp.");
    refresh(id);
}

void RoomManagementView::remove()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một phòng trong danh sách.");
        return;
    }
    if (QMessageBox::question(this, "Xóa phòng", "Xóa phòng " + id + "?",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    if (!service.removeRoom(id.toStdString())) {
        status->setText("Không thể xóa phòng. Kiểm tra ghế hoặc suất chiếu liên kết.");
        return;
    }
    status->setText("Đã xóa phòng trong bộ nhớ. Chưa ghi xuống tệp.");
    refresh();
}
