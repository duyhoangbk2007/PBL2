#include "MemberManagementView.h"
#include "../business/MemberService.h"
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <exception>

MemberManagementView::MemberManagementView(MemberService& service, AuthService& auth)
    : CatalogView({"Mã TV", "Họ tên", "Số điện thoại", "Điểm hiện có"}),
      service(service), auth(auth), resultCount(new QLabel(this)),
      emptyState(new QLabel("Không có thành viên phù hợp.", this))
{
    search->setPlaceholderText("Tìm mã, họ tên hoặc số điện thoại…");
    resultCount->setObjectName("memberResultCount");
    toolbar->insertWidget(1, resultCount);
    emptyState->setObjectName("empty");
    emptyState->setAlignment(Qt::AlignCenter);
    emptyState->setWordWrap(true);
    layout()->addWidget(emptyState);
    auto* note = new QLabel("Điểm chỉ thay đổi qua nghiệp vụ bán hoặc hủy vé.", this);
    note->setWordWrap(true);
    layout()->addWidget(note);

    action("Thêm thành viên", auth.hasPermission("MEMBER_ADD"), [this] { form(true); });
    action("Chi tiết", auth.hasPermission("MEMBER_VIEW"), [this] { detail(); });
    action("Sửa", auth.hasPermission("MEMBER_UPDATE"), [this] { form(false); });
    refresh();
}

void MemberManagementView::refresh(const QString& preferredId)
{
    const QString keepId = preferredId.isEmpty() ? selectedId() : preferredId;
    try {
        QStringList rows;
        const int count = service.getMemberCount();
        for (int i = 0; i < count; ++i) {
            const Member* member = service.getMemberAt(i);
            if (member) {
                rows << QString::fromStdString(member->getMemberId())
                     << QString::fromStdString(member->getFullName())
                     << QString::fromStdString(member->getPhone())
                     << QString::number(member->getPoints());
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
        status->setText("Không tải được danh sách thành viên: " + QString::fromUtf8(error.what()));
        table->setRowCount(0);
        resultCount->setText("Không thể tải dữ liệu");
        emptyState->setText("Không thể tải danh sách thành viên.");
        emptyState->show();
    }
}

void MemberManagementView::filter()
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
    resultCount->setText(QString("%1 / %2 thành viên").arg(visible).arg(table->rowCount()));
    emptyState->setText("Không có thành viên phù hợp.");
    emptyState->setVisible(visible == 0);
}

void MemberManagementView::detail()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một thành viên trong danh sách.");
        return;
    }
    const Member* member = service.findMemberById(id.toStdString());
    if (!member) {
        status->setText("Thành viên không còn trong danh sách.");
        refresh();
        return;
    }
    const QString name = QString::fromStdString(member->getFullName());
    const QString phone = QString::fromStdString(member->getPhone());
    const int points = member->getPoints();
    QDialog dialog(this);
    dialog.setWindowTitle("Chi tiết thành viên");
    QFormLayout fields(&dialog);
    fields.addRow("Mã thành viên", new QLabel(id, &dialog));
    fields.addRow("Họ tên", new QLabel(name, &dialog));
    fields.addRow("Số điện thoại", new QLabel(phone, &dialog));
    fields.addRow("Điểm hiện có", new QLabel(QString::number(points), &dialog));
    QDialogButtonBox buttons(QDialogButtonBox::Close, &dialog);
    fields.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

void MemberManagementView::form(bool creating)
{
    if (!auth.hasPermission(creating ? "MEMBER_ADD" : "MEMBER_UPDATE")) {
        status->setText("Bạn không có quyền thao tác.");
        return;
    }
    const QString id = creating ? QString() : selectedId();
    if (!creating && id.isEmpty()) {
        status->setText("Hãy chọn một thành viên trong danh sách.");
        return;
    }
    QString nameValue, phoneValue;
    int points = 0;
    if (!creating) {
        const Member* current = service.findMemberById(id.toStdString());
        if (!current) {
            status->setText("Thành viên không còn trong danh sách.");
            refresh();
            return;
        }
        nameValue = QString::fromStdString(current->getFullName());
        phoneValue = QString::fromStdString(current->getPhone());
        points = current->getPoints();
    }
    QDialog dialog(this);
    dialog.setWindowTitle(creating ? "Thêm thành viên" : "Sửa thành viên");
    QFormLayout fields(&dialog);
    fields.addRow("Mã thành viên", new QLabel(creating ? "Hệ thống cấp" : id, &dialog));
    QLineEdit name(nameValue, &dialog);
    name.setObjectName("memberNameInput");
    fields.addRow("Họ tên", &name);
    QLineEdit phone(phoneValue, &dialog);
    phone.setObjectName("memberPhoneInput");
    phone.setInputMethodHints(Qt::ImhDigitsOnly);
    fields.addRow("Số điện thoại", &phone);
    fields.addRow("Điểm hiện có", new QLabel(QString::number(points), &dialog));
    QLabel error(&dialog);
    error.setObjectName("memberFormError");
    error.setTextFormat(Qt::PlainText);
    error.setWordWrap(true);
    fields.addRow(&error);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    fields.addRow(&buttons);
    bool changed = false;
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        error.clear();
        if (name.text().trimmed().isEmpty() || phone.text().isEmpty()) {
            error.setText("Nhập họ tên và số điện thoại.");
            return;
        }
        try {
            if (!auth.hasPermission(creating ? "MEMBER_ADD" : "MEMBER_UPDATE")) {
                error.setText("Quyền thao tác đã thay đổi.");
                return;
            }
            int latestPoints = 0;
            if (!creating) {
                const Member* latest = service.findMemberById(id.toStdString());
                if (!latest) {
                    error.setText("Thành viên không còn tồn tại. Đóng form để tải lại.");
                    return;
                }
                latestPoints = latest->getPoints();
            }
            Member candidate(id.toStdString(), name.text().trimmed().toStdString(),
                             phone.text().toStdString(), latestPoints);
            if (!(creating ? service.addMember(&candidate) : service.updateMember(candidate))) {
                error.setText("Service từ chối thao tác. Kiểm tra tên và số điện thoại.");
                return;
            }
            changed = true;
            dialog.accept();
        } catch (const std::exception& exception) {
            error.setText("Không lưu được thành viên: " + QString::fromUtf8(exception.what()));
        }
    });
    dialog.exec();
    if (changed) {
        refresh(id);
        status->setText("Đã cập nhật thành viên trong bộ nhớ. Chưa ghi xuống tệp.");
    }
}
