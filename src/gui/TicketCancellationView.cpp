#include "TicketCancellationView.h"
#include "HistoryWidgets.h"
#include "PricingManagementView.h"
#include "../business/AuthService.h"
#include "../business/BookingService.h"
#include "../business/InvoiceService.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

TicketCancellationView::TicketCancellationView(BookingService& booking, InvoiceService& invoices, AuthService& auth)
    : auth(auth), invoices(invoices), query(new QLineEdit), reason(new QPlainTextEdit),
      submit(new QPushButton("Xác nhận hủy vé")), status(HistoryUi::label({}, "catalogStatus")),
      invoiceInfo(HistoryUi::label({}))
{
    Q_UNUSED(booking);
    setObjectName("ticketCancellation");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* panel = HistoryUi::panel(layout, "Tra cứu giao dịch");
    auto* row = new QHBoxLayout;
    query->setObjectName("cancellationCode");
    query->setAccessibleName("Mã hóa đơn hoặc mã vé");
    query->setPlaceholderText("Nhập mã hóa đơn để xem tóm tắt, hoặc mã vé cần hủy");
    row->addWidget(query, 1);
    auto* clear = new QPushButton("Xóa tìm kiếm");
    row->addWidget(clear);
    panel->addLayout(row);
    layout->addWidget(status);
    auto* details = HistoryUi::panel(layout, "Thông tin hiện có");
    invoiceInfo->setObjectName("cancellationInvoiceInfo");
    details->addWidget(invoiceInfo);
    details->addWidget(HistoryUi::label(
        "InvoiceService chỉ cung cấp tóm tắt hóa đơn. Chưa có API đọc vé const, "
        "tra mã vé, kiểm tra khả năng hủy hoặc xem trước số tiền hoàn.", "description"));
    auto* form = HistoryUi::panel(layout, "Hủy vé tại quầy");
    form->addWidget(new QLabel("Lý do hủy"));
    reason->setObjectName("cancellationReason");
    reason->setPlaceholderText("Nhập lý do sau khi có thể xác minh vé và tiền hoàn");
    reason->setEnabled(false);
    form->addWidget(reason);
    auto* refunded = new QCheckBox("Đã xác nhận hoàn tiền tại quầy");
    refunded->setEnabled(false);
    form->addWidget(refunded);
    submit->setObjectName("cancellationSubmit");
    submit->setEnabled(false);
    submit->setToolTip("Đang chờ API Service để tra vé và xem trước tiền hoàn an toàn.");
    form->addWidget(submit, 0, Qt::AlignRight);
    layout->addStretch();

    connect(clear, &QPushButton::clicked, query, &QLineEdit::clear);
    connect(query, &QLineEdit::textChanged, this, &TicketCancellationView::lookup);
    lookup();
}

void TicketCancellationView::refresh()
{
    lookup();
}

void TicketCancellationView::lookup()
{
    invoiceInfo->clear();
    if (!auth.hasPermission("TICKET_CANCEL")) {
        status->setText("Tài khoản không có quyền TICKET_CANCEL.");
        return;
    }
    const auto result = SalesHistory::cancellationLookup(invoices, auth, query->text(), false);
    if (!result.invoices.isEmpty()) {
        const auto& invoice = result.invoices.first();
        invoiceInfo->setText(HistoryUi::summary(invoice) +
            "\nTổng ban đầu: " + formatVnd(invoice.original) +
            "   Đã hoàn: " + formatVnd(invoice.refunded) +
            "   Còn lại: " + formatVnd(invoice.remaining));
    }
    status->setText(result.status.message);
}
