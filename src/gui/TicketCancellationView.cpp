#include "TicketCancellationView.h"
#include "ApplicationContext.h"
#include "HistoryWidgets.h"
#include "PricingManagementView.h"
#include "../business/AuthService.h"
#include "../business/BookingService.h"
#include "../utils/Validator.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <exception>

TicketCancellationView::TicketCancellationView(BookingService& booking, InvoiceService& invoices,
                                               AuthService& auth, ApplicationContext* context)
    : auth(auth), booking(booking), context(context),
      query(new QLineEdit), reason(new QPlainTextEdit),
      submit(new QPushButton("Xác nhận hủy vé")), status(HistoryUi::label({}, "catalogStatus")),
      invoiceInfo(HistoryUi::label({})), refunded(new QCheckBox("Đã xác nhận hoàn tiền tại quầy"))
{
    Q_UNUSED(invoices);
    setObjectName("ticketCancellation");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* panel = HistoryUi::panel(layout, "Tra cứu giao dịch");
    auto* row = new QHBoxLayout;
    query->setObjectName("cancellationCode");
    query->setAccessibleName("Mã vé");
    query->setPlaceholderText("Nhập mã vé cần hủy");
    row->addWidget(query, 1);
    auto* clear = new QPushButton("Xóa tìm kiếm");
    row->addWidget(clear);
    panel->addLayout(row);
    layout->addWidget(status);
    auto* details = HistoryUi::panel(layout, "Thông tin hiện có");
    invoiceInfo->setObjectName("cancellationInvoiceInfo");
    details->addWidget(invoiceInfo);
    details->addWidget(HistoryUi::label("Số tiền hoàn và điểm thu hồi do BookingService xác định.", "description"));
    auto* form = HistoryUi::panel(layout, "Hủy vé tại quầy");
    form->addWidget(new QLabel("Lý do hủy"));
    reason->setObjectName("cancellationReason");
    reason->setPlaceholderText("Nhập lý do hủy vé");
    form->addWidget(reason);
    refunded->setObjectName("cancellationRefundConfirmed");
    form->addWidget(refunded);
    submit->setObjectName("cancellationSubmit");
    submit->setEnabled(false);
    form->addWidget(submit, 0, Qt::AlignRight);
    layout->addStretch();

    connect(clear, &QPushButton::clicked, query, &QLineEdit::clear);
    connect(query, &QLineEdit::textChanged, this, [this] {
        reason->clear();
        refunded->setChecked(false);
        lookup();
    });
    connect(reason, &QPlainTextEdit::textChanged, this, &TicketCancellationView::updateSubmit);
    connect(refunded, &QCheckBox::toggled, this, &TicketCancellationView::updateSubmit);
    connect(submit, &QPushButton::clicked, this, &TicketCancellationView::cancel);
    lookup();
}

void TicketCancellationView::refresh()
{
    lookup();
}

void TicketCancellationView::lookup()
{
    invoiceInfo->clear();
    previewedTicketId.clear();
    canCancel = false;
    updateSubmit();
    if (!auth.hasPermission("TICKET_CANCEL")) {
        status->setText("Tài khoản không có quyền TICKET_CANCEL.");
        return;
    }
    const QString id = query->text().trimmed();
    if (id.isEmpty()) { status->setText("Nhập mã vé để tra cứu."); return; }
    try {
        CancellationSummary summary;
        if (!booking.previewCancellation(id.toStdString(), summary) || !summary.ticket) {
            status->setText("Không tìm thấy vé hoặc dữ liệu liên kết không hợp lệ.");
            return;
        }
        const Ticket* ticket = summary.ticket;
        previewedTicketId = id;
        canCancel = summary.canCancel;
        invoiceInfo->setText(QString("Vé: %1 · Hóa đơn: %2 · Suất chiếu: %3\nGhế: %4 · Loại vé: %5 · Trạng thái: %6\nĐã trả: %7 · Dự kiến hoàn: %8 · Điểm thu hồi: %9")
            .arg(id, QString::fromStdString(ticket->getInvoiceId()),
                 QString::fromStdString(ticket->getShowtimeId()),
                 QString::fromStdString(ticket->getSeatId()),
                 ticket->getTicketType() == TicketType::STUDENT ? "STUDENT" : "REGULAR",
                 ticket->getStatus() == TicketStatus::SOLD ? "SOLD" : "CANCELLED",
                 formatVnd(ticket->getPaidAmount()), formatVnd(summary.refundAmount),
                 QString::number(summary.revokedPoints)));
        status->setText(canCancel ? "Vé đủ điều kiện hủy. Xác nhận hoàn tiền trước khi gửi."
                                  : "Vé không đủ điều kiện hủy; không thực hiện hoàn tiền.");
        updateSubmit();
    } catch (const std::exception& error) {
        status->setText("Không thể tra cứu vé: " + QString::fromUtf8(error.what()));
    } catch (...) {
        status->setText("Không thể tra cứu vé do lỗi không xác định.");
    }
}

void TicketCancellationView::updateSubmit()
{
    submit->setEnabled(!inProgress && !locallyBlocked && (!context || !context->isSavingBlocked()) &&
        auth.hasPermission("TICKET_CANCEL") && canCancel && !previewedTicketId.isEmpty() &&
        query->text().trimmed() == previewedTicketId &&
        Validator::isValidText(reason->toPlainText().trimmed().toStdString()) &&
        refunded->isChecked());
}

void TicketCancellationView::cancel()
{
    updateSubmit();
    if (!submit->isEnabled()) { return; }
    inProgress = true;
    submit->setEnabled(false);
    const QString id = previewedTicketId;
    try {
        const bool done = booking.cancelTicket(id.toStdString(),
            reason->toPlainText().trimmed().toStdString(), refunded->isChecked());
        inProgress = false;
        refunded->setChecked(false);
        lookup();
        if (!done) {
            status->setText("Hủy vé không thành công; điều kiện đã thay đổi hoặc dữ liệu không hợp lệ. Cần đối soát khoản hoàn trước khi thao tác tiếp.");
            return;
        }
        reason->clear();
        status->setText("Đã hủy vé trong RAM. Hóa đơn, ghế, báo cáo và thành viên sẽ làm mới khi mở màn hình; dữ liệu lưu khi đóng ứng dụng.");
    } catch (const std::exception& error) {
        inProgress = false;
        locallyBlocked = true;
        if (context) { context->blockSaving(); }
        previewedTicketId.clear();
        canCancel = false;
        updateSubmit();
        invoiceInfo->clear();
        status->setText("Lỗi giao dịch: " + QString::fromUtf8(error.what()) +
            "\nĐã khóa thao tác ghi và lưu. Cần đối soát RAM, vé và hóa đơn; không thử lại trong phiên này.");
    } catch (...) {
        inProgress = false;
        locallyBlocked = true;
        if (context) { context->blockSaving(); }
        previewedTicketId.clear();
        canCancel = false;
        updateSubmit();
        invoiceInfo->clear();
        status->setText("Lỗi giao dịch không xác định. Đã khóa thao tác ghi và lưu; cần đối soát dữ liệu.");
    }
}
