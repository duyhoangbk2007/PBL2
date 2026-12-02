#include "StaffManagementView.h"
#include "../business/StaffService.h"
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTableWidget>
#include <exception>

StaffManagementView::StaffManagementView(StaffService& service, AuthService& auth)
    : CatalogView({"Mã NV", "Username", "Họ tên", "Trạng thái"}),
      service(service), auth(auth), resultCount(new QLabel(this)),
      emptyState(new QLabel("Không có nhân viên phù hợp.", this))
{
    search->setPlaceholderText("Tìm mã, username hoặc họ tên…");
    resultCount->setObjectName("staffResultCount");
    toolbar->insertWidget(1, resultCount);
    emptyState->setObjectName("empty");
    emptyState->setAlignment(Qt::AlignCenter);
    emptyState->setWordWrap(true);
    layout()->addWidget(emptyState);

    action("Thêm nhân viên", auth.hasPermission("STAFF_ADD"), [this] { form(true); });
    action("Chi tiết", auth.hasPermission("STAFF_VIEW"), [this] { detail(); });
    action("Sửa", auth.hasPermission("STAFF_UPDATE"), [this] { form(false); });
    action("Bật / tắt", auth.hasPermission("STAFF_DEACTIVATE"), [this] { toggleActive(); });
    refresh();
}

void StaffManagementView::refresh(const QString& preferredId)
{
    const QString keepId = preferredId.isEmpty() ? selectedId() : preferredId;
    try {
        QStringList rows;
        const int count = service.getStaffCount();
        for (int i = 0; i < count; ++i) {
            const User* staff = service.getStaffAt(i);
            if (staff) {
                rows << QString::fromStdString(staff->getUserId())
                     << QString::fromStdString(staff->getUsername())
                     << QString::fromStdString(staff->getFullName())
                     << (staff->isActive() ? "Hoạt động" : "Đã vô hiệu hóa");
            }
        }
        table->setRowCount(0);
        for (int i = 0; i + 3 < rows.size(); i += 4) {
            append(rows.mid(i, 4), {}, {});
        }
        filter();
        for (int row = 0; row < table->rowCount(); ++row) {
            if (!table->isRowHidden(row) && table->item(row, 0)->text() == keepId) {
                table->selectRow(row);
                break;
            }
        }
    } catch (const std::exception& error) {
        status->setText("Không tải được danh sách nhân viên: " + QString::fromUtf8(error.what()));
        table->setRowCount(0);
        resultCount->setText("Không thể tải dữ liệu");
        emptyState->setText("Không thể tải danh sách nhân viên.");
        emptyState->show();
    }
}

void StaffManagementView::filter()
{
    const QString query = search->text().trimmed();
    int visible = 0;
    for (int row = 0; row < table->rowCount(); ++row) {
        const bool match = table->item(row, 0)->text().contains(query, Qt::CaseInsensitive) ||
            table->item(row, 1)->text().contains(query, Qt::CaseInsensitive) ||
            table->item(row, 2)->text().contains(query, Qt::CaseInsensitive);
        table->setRowHidden(row, !match);
        visible += match ? 1 : 0;
    }
    resultCount->setText(QString("%1 / %2 nhân viên").arg(visible).arg(table->rowCount()));
    emptyState->setText("Không có nhân viên phù hợp.");
    emptyState->setVisible(visible == 0);
}

void StaffManagementView::detail()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một nhân viên trong danh sách.");
        return;
    }
    const User* staff = service.findStaffById(id.toStdString());
    if (!staff) {
        status->setText("Nhân viên không còn trong danh sách.");
        refresh();
        return;
    }
    const QString username = QString::fromStdString(staff->getUsername());
    const QString name = QString::fromStdString(staff->getFullName());
    const bool active = staff->isActive();
    QDialog dialog(this);
    dialog.setWindowTitle("Chi tiết nhân viên");
    QFormLayout fields(&dialog);
    fields.addRow("Mã nhân viên", new QLabel(id, &dialog));
    fields.addRow("Username", new QLabel(username, &dialog));
    fields.addRow("Họ tên", new QLabel(name, &dialog));
    fields.addRow("Vai trò", new QLabel("STAFF", &dialog));
    fields.addRow("Trạng thái", new QLabel(active ? "Hoạt động" : "Đã vô hiệu hóa", &dialog));
    QDialogButtonBox buttons(QDialogButtonBox::Close, &dialog);
    fields.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

void StaffManagementView::form(bool creating)
{
    if (!auth.hasPermission(creating ? "STAFF_ADD" : "STAFF_UPDATE")) {
        status->setText("Bạn không có quyền thao tác.");
        return;
    }
    const QString id = creating ? QString() : selectedId();
    if (!creating && id.isEmpty()) {
        status->setText("Hãy chọn một nhân viên trong danh sách.");
        return;
    }
    QString usernameValue, nameValue;
    bool active = true;
    if (!creating) {
        const User* current = service.findStaffById(id.toStdString());
        if (!current) {
            status->setText("Nhân viên không còn trong danh sách.");
            refresh();
            return;
        }
        usernameValue = QString::fromStdString(current->getUsername());
        nameValue = QString::fromStdString(current->getFullName());
        active = current->isActive();
    }
    QDialog dialog(this);
    dialog.setWindowTitle(creating ? "Thêm nhân viên" : "Sửa nhân viên");
    QFormLayout fields(&dialog);
    fields.addRow("Mã nhân viên", new QLabel(creating ? "Hệ thống cấp" : id, &dialog));
    QLineEdit username(usernameValue, &dialog);
    username.setObjectName("staffUsernameInput");
    fields.addRow("Username", &username);
    QLineEdit name(nameValue, &dialog);
    name.setObjectName("staffNameInput");
    fields.addRow("Họ tên", &name);
    QLineEdit password(&dialog), confirm(&dialog);
    password.setObjectName("staffPasswordInput");
    confirm.setObjectName("staffPasswordConfirm");
    password.setEchoMode(QLineEdit::Password);
    confirm.setEchoMode(QLineEdit::Password);
    password.setPlaceholderText(creating ? "Nhập mật khẩu" : "Để trống nếu giữ mật khẩu cũ");
    fields.addRow(creating ? "Mật khẩu khởi tạo" : "Mật khẩu mới", &password);
    fields.addRow("Xác nhận mật khẩu", &confirm);
    fields.addRow("Vai trò", new QLabel("STAFF", &dialog));
    fields.addRow("Trạng thái", new QLabel(active ? "Hoạt động" : "Đã vô hiệu hóa", &dialog));
    QLabel error(&dialog);
    error.setObjectName("staffFormError");
    error.setTextFormat(Qt::PlainText);
    error.setWordWrap(true);
    fields.addRow(&error);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    fields.addRow(&buttons);
    bool changed = false;
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        error.clear();
        const QString login = username.text().trimmed();
        const QString fullName = name.text().trimmed();
        if (login.isEmpty() || fullName.isEmpty()) {
            error.setText("Nhập username và họ tên.");
            return;
        }
        if ((creating && password.text().isEmpty()) || password.text() != confirm.text()) {
            error.setText("Nhập và xác nhận mật khẩu trùng khớp.");
            return;
        }
        try {
            if (!auth.hasPermission(creating ? "STAFF_ADD" : "STAFF_UPDATE")) {
                error.setText("Quyền thao tác đã thay đổi.");
                return;
            }
            std::string credential = password.text().toStdString();
            bool currentActive = true;
            if (!creating) {
                const User* current = service.findStaffById(id.toStdString());
                if (!current) {
                    error.setText("Nhân viên không còn tồn tại. Đóng form để tải lại.");
                    return;
                }
                currentActive = current->isActive();
                if (credential.empty()) {
                    credential = current->getPassword();
                }
            }
            User candidate(id.toStdString(), login.toStdString(), credential,
                           fullName.toStdString(), UserRole::STAFF, currentActive);
            if (!(creating ? service.addStaff(&candidate) : service.updateStaff(candidate))) {
                error.setText("Service từ chối thao tác. Kiểm tra username và dữ liệu nhân viên.");
                return;
            }
            changed = true;
            dialog.accept();
        } catch (const std::exception& exception) {
            error.setText("Không lưu được nhân viên: " + QString::fromUtf8(exception.what()));
        }
    });
    dialog.exec();
    if (changed) {
        refresh(id);
        status->setText("Đã cập nhật nhân viên trong bộ nhớ. Chưa ghi xuống tệp.");
    }
}

void StaffManagementView::toggleActive()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một nhân viên trong danh sách.");
        return;
    }
    try {
        const User* current = service.findStaffById(id.toStdString());
        if (!current) {
            status->setText("Nhân viên không còn trong danh sách.");
            refresh();
            return;
        }
        const bool activate = !current->isActive();
        const QString title = activate ? "Kích hoạt nhân viên" : "Vô hiệu hóa nhân viên";
        if (QMessageBox::question(this, title, title + " " + id + "?",
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
            return;
        }
        current = service.findStaffById(id.toStdString());
        if (!current || current->isActive() == activate || !service.setStaffActive(id.toStdString(), activate)) {
            status->setText("Không thể đổi trạng thái nhân viên. Tải lại danh sách rồi thử lại.");
            return;
        }
        refresh(id);
        status->setText("Đã đổi trạng thái nhân viên trong bộ nhớ. Chưa ghi xuống tệp.");
    } catch (const std::exception& exception) {
        status->setText("Không thể đổi trạng thái nhân viên: " + QString::fromUtf8(exception.what()));
    }
}
