#include "PricingManagementView.h"
#include "ApplicationContext.h"
#include "../business/PricingService.h"
#include "CatalogView.h"
#include <QDoubleSpinBox>
#include <QFrame>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>
#include <limits>

namespace {
const QStringList captions = {"Ghế thường", "Ghế VIP", "Ghế đôi", "Học sinh", "Thành viên"};
const SeatType seatTypes[] = {SeatType::STANDARD, SeatType::VIP, SeatType::COUPLE};

class PercentSpinBox : public QDoubleSpinBox
{
public:
    using QDoubleSpinBox::QDoubleSpinBox;
protected:
    QString textFromValue(double value) const override
    {
        QString text = locale().toString(value, 'f', decimals());
        while (text.endsWith('0')) { text.chop(1); }
        if (text.endsWith(locale().decimalPoint())) { text.chop(1); }
        return text;
    }
};
}

QString formatVnd(double value)
{
    const QLocale locale(QLocale::Vietnamese, QLocale::Vietnam);
    QString result = locale.toString(value, 'f', 6);
    while (result.endsWith('0')) {
        result.chop(1);
    }
    if (result.endsWith(locale.decimalPoint())) {
        result.chop(1);
    }
    return result + QString::fromUtf8(" đ");
}

PricingManagementView::PricingManagementView(PricingService& pricing, AuthService& auth,
                                             ApplicationContext* context)
    : pricing(pricing), auth(auth), context(context), reset(new QPushButton("Khôi phục biểu mẫu")),
      apply(new QPushButton("Lưu thay đổi")), message(new QLabel)
{
    auto* layout = new QVBoxLayout(this);
    setObjectName("pricingView");
    layout->setContentsMargins(0, 0, 0, 0);
    auto* row = new QHBoxLayout;
    for (int i = 0; i < 3; ++i) {
        auto* card = new QFrame;
        card->setObjectName("panel");
        auto* body = new QVBoxLayout(card);
        body->setContentsMargins(18, 15, 18, 15);
        body->addWidget(new QLabel(captions[i]));
        cards[i] = new QLabel;
        cards[i]->setObjectName("priceValue");
        cards[i]->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        cards[i]->setWordWrap(true);
        body->addWidget(cards[i]);
        row->addWidget(card);
    }
    layout->addLayout(row);
    auto* panels = new QHBoxLayout;
    auto* editor = new QFrame;
    editor->setObjectName("panel");
    auto* form = new QFormLayout(editor);
    form->setContentsMargins(18, 18, 18, 18);
    form->addRow(new QLabel("Giá vé theo loại ghế"));
    for (int i = 0; i < 5; ++i) {
        if (i == 3) {
            form->addRow(new QLabel("Tỷ lệ giảm giá"));
        }
        fields[i] = i < 3 ? new QDoubleSpinBox : new PercentSpinBox;
        fields[i]->setObjectName(QString("pricingField%1").arg(i));
        fields[i]->setDecimals(i < 3 ? 0 : 6);
        fields[i]->setRange(0, i < 3 ? std::numeric_limits<double>::max() : 100);
        fields[i]->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        fields[i]->setLocale(QLocale(QLocale::Vietnamese, QLocale::Vietnam));
        fields[i]->setGroupSeparatorShown(i < 3);
        fields[i]->setSingleStep(i < 3 ? 1000 : 1);
        fields[i]->setSuffix(i < 3 ? QString::fromUtf8(" đ") : " %");
        form->addRow(captions[i], fields[i]);
    }
    reset->setObjectName("pricingReset");
    apply->setObjectName("pricingApply");
    form->addRow(reset, apply);
    reset->setVisible(auth.hasPermission("PRICING_UPDATE"));
    apply->setVisible(auth.hasPermission("PRICING_UPDATE"));
    panels->addWidget(editor, 1);
    auto* rules = new QLabel("Quy tắc tính giá\n\nƯu đãi học sinh và thành viên không cộng dồn. Áp dụng mức cao nhất.\n\nMỗi 10.000 VND thực trả trên từng vé được 1 điểm cho thành viên.\n\nMột vé COUPLE dành cho hai người.");
    rules->setObjectName("priceRules");
    rules->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    rules->setWordWrap(true);
    panels->addWidget(rules, 1);
    layout->addLayout(panels);
    message->setWordWrap(true);
    message->setObjectName("catalogStatus");
    layout->addWidget(message);
    layout->addStretch();
    connect(reset, &QPushButton::clicked, this, &PricingManagementView::refresh);
    connect(apply, &QPushButton::clicked, this, &PricingManagementView::save);
}

void PricingManagementView::refresh()
{
    message->clear();
    apply->setEnabled(false);
    const bool canUpdate = auth.hasPermission("PRICING_UPDATE");
    reset->setVisible(canUpdate);
    apply->setVisible(canUpdate);
    for (auto* card : cards) {
        card->setText("—");
    }
    for (auto* field : fields) {
        field->setEnabled(false);
    }
    CatalogUi::run(message, [this] {
        const auto* p = pricing.getPricing();
        if (!p) {
            message->setText("Bảng giá chưa được nạp.");
            return;
        }
        const double values[] = {p->getStandardPrice(), p->getVipPrice(), p->getCouplePrice(),
                                 p->getStudentDiscount(), p->getMemberDiscount()};
        const bool permitted = auth.hasPermission("PRICING_UPDATE");
        bool representable = true;
        QStringList fractional;
        const QLocale vietnamese(QLocale::Vietnamese, QLocale::Vietnam);
        for (int i = 0; i < 5; ++i) {
            const bool legacyFraction = i < 3 && std::isfinite(values[i]) && std::trunc(values[i]) != values[i];
            if (i < 3) {
                fractionalPrice[i] = legacyFraction;
                fields[i]->setSpecialValueText(legacyFraction ? QString::fromUtf8("Nhập giá nguyên mới") : QString());
            }
            fields[i]->setValue(legacyFraction ? 0 : values[i]);
            displayed[i] = values[i];
            bool parsed = false;
            const double sixDecimalValue = vietnamese.toDouble(vietnamese.toString(values[i], 'f', 6), &parsed);
            const bool exact = legacyFraction ? parsed && sixDecimalValue == values[i] :
                fields[i]->value() == values[i];
            representable &= exact;
            const QString source = QLocale(QLocale::Vietnamese).toString(values[i], 'g', 17);
            fields[i]->setToolTip(legacyFraction ? QString::fromUtf8("Giá cũ: ") + formatVnd(values[i]) +
                QString::fromUtf8(". Nhập giá nguyên mới nếu muốn thay đổi.") :
                (exact ? QString() : "Giá trị trong dữ liệu: " + source));
            if (i < 3) {
                cards[i]->setText(exact ? formatVnd(values[i]) : source + QString::fromUtf8(" đ"));
                cards[i]->setToolTip(cards[i]->text());
                if (legacyFraction) { fractional << captions[i] + ": " + formatVnd(values[i]); }
            }
        }
        const bool writable = permitted && representable && !storageSuspect &&
            (!context || !context->isSavingBlocked());
        for (auto* field : fields) { field->setEnabled(writable); }
        apply->setEnabled(writable);
        if (!permitted) {
            message->setText("Chỉ xem bảng giá; tài khoản không có quyền PRICING_UPDATE.");
        }
        if (!representable) {
            message->setText("Bảng giá có giá trị vượt độ chính xác lưu 6 chữ số thập phân. "
                             "Đã khóa chỉnh sửa để giữ nguyên dữ liệu.");
        }
        if (representable && !fractional.isEmpty()) {
            message->setText(QString::fromUtf8("Giá cũ có phần lẻ: ") + fractional.join(", ") +
                             QString::fromUtf8(". Giá cũ được giữ nguyên; muốn thay đổi, nhập giá nguyên mới và xác nhận trước khi lưu."));
        }
        if (storageSuspect || (context && context->isSavingBlocked())) {
            message->setText("Đã khóa ghi vì dữ liệu lưu trữ có thể không nhất quán; cần đối soát TXT trước khi mở lại ứng dụng.");
        }
    });
}

void PricingManagementView::save()
{
    if (!apply->isEnabled() || !auth.hasPermission("PRICING_UPDATE")) { return; }
    for (int i = 0; i < 5; ++i) {
        const double value = fields[i]->value();
        if (i < 3 && fractionalPrice[i] && value == 0) { continue; }
        if (!fields[i]->hasAcceptableInput() || !std::isfinite(value) ||
            (i < 3 && value <= 0) || (i >= 3 && (value < 0 || value > 100))) {
            message->setText("Giá trị không hợp lệ tại " + captions[i] + ". Chưa ghi thay đổi nào.");
            fields[i]->setFocus();
            return;
        }
    }
    QStringList replacing;
    for (int i = 0; i < 3; ++i) {
        if (fractionalPrice[i] && fields[i]->value() != 0) {
            replacing << captions[i] + ": " + formatVnd(displayed[i]) +
                QString::fromUtf8(" → ") + formatVnd(fields[i]->value());
        }
    }
    if (!replacing.isEmpty() &&
        QMessageBox::question(this, QString::fromUtf8("Xác nhận thay giá có phần lẻ"),
                              QString::fromUtf8("Giá cũ có phần lẻ. Xác nhận thay bằng giá nguyên mới?\n") +
                                  replacing.join("\n"),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        message->setText(QString::fromUtf8("Chưa ghi thay đổi. Giá cũ có phần lẻ vẫn được giữ nguyên."));
        return;
    }
    QStringList saved;
    QString failed;
    for (int i = 0; i < 5; ++i) {
        const double value = fields[i]->value();
        if (i < 3 && fractionalPrice[i] && value == 0) { continue; }
        if (displayed[i] == value) {
            continue;
        }
        try {
            const bool ok = i < 3 ? pricing.updateSeatPrice(seatTypes[i], value)
                : pricing.updateDiscountRate(i == 3 ? DiscountType::STUDENT : DiscountType::MEMBER, value);
            if (ok) {
                saved << captions[i];
                continue;
            }
        } catch (const std::exception&) {
            // Earlier calls may already have persisted their own field.
        }
        failed = captions[i];
        storageSuspect = true;
        if (context) { context->blockSaving(); }
        break;
    }
    refresh();
    const QString readError = message->text();
    QString result = saved.isEmpty() ? "Chưa ghi thay đổi nào." : "Đã ghi ngay vào TXT: " + saved.join(", ") + ".";
    if (!failed.isEmpty()) {
        result += " Không ghi được " + failed + "; đã dừng, các trường sau chưa được thử.";
        result += " Nếu lỗi ghi xảy ra giữa chừng, tệp TXT có thể không còn nguyên vẹn.";
    }
    if (!readError.isEmpty()) {
        result += " " + readError;
    } else {
        result += " Đã đồng bộ lại biểu mẫu từ PricingService.";
    }
    message->setText(result);
}
