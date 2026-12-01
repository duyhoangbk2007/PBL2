#include "CatalogView.h"
#include <QFormLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <exception>
#include <limits>

void CatalogUi::run(QLabel* status, const std::function<void()>& action)
{
    try {
        action();
    } catch (const std::exception&) {
        status->setText("Không thể thực hiện thao tác. Kiểm tra quyền truy cập và dữ liệu liên quan.");
    } catch (...) {
        status->setText("Không thể thực hiện thao tác. Vui lòng thử lại sau khi kiểm tra dữ liệu.");
    }
}

bool CatalogUi::confirmForm(QDialog& dialog, QFormLayout& form, bool creating)
{
    Q_UNUSED(creating);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form.addRow(&buttons);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    return dialog.exec() == QDialog::Accepted;
}

void CatalogUi::result(QLabel* status, bool changed)
{
    status->setText(changed ? "Đã cập nhật trong bộ nhớ. Ứng dụng sẽ thử lưu khi thoát."
                            : "Không thể thực hiện. Kiểm tra dữ liệu nhập và các liên kết liên quan.");
}

QSpinBox* CatalogUi::number(QFormLayout& form, const QString& caption, int value, int minimum)
{
    auto* field = new QSpinBox;
    field->setRange(minimum, std::numeric_limits<int>::max());
    field->setValue(value);
    field->setAccessibleName(caption);
    form.addRow(caption, field);
    return field;
}

CatalogView::CatalogView(const QStringList& columns)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    toolbar = new QHBoxLayout;
    search = new QLineEdit;
    search->setObjectName("catalogSearch");
    search->setPlaceholderText("Tìm theo mã hoặc tên…");
    search->setClearButtonEnabled(true);
    toolbar->addWidget(search, 1);
    layout->addLayout(toolbar);
    table = new QTableWidget(0, columns.size());
    table->setHorizontalHeaderLabels(columns);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    if (columns.size() > 1) {
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    }
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(43);
    table->setShowGrid(false);
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    auto* panel = new QFrame;
    panel->setObjectName("panel");
    auto* body = new QVBoxLayout(panel);
    body->setContentsMargins(10, 10, 10, 10);
    table->setFrameShape(QFrame::NoFrame);
    body->addWidget(table);
    layout->addWidget(panel, 1);
    status = new QLabel;
    status->setObjectName("catalogStatus");
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    layout->addWidget(status);
    connect(search, &QLineEdit::textChanged, this, &CatalogView::filter);
}

void CatalogView::append(const QStringList& values, const QString& link, const QString& id)
{
    const int row = table->rowCount();
    table->insertRow(row);
    for (int i = 0; i < values.size() && i < table->columnCount(); ++i) {
        auto* cell = new QTableWidgetItem(values.at(i));
        cell->setToolTip(values.at(i));
        table->setItem(row, i, cell);
    }
    if (!link.isEmpty() && values.size() < table->columnCount()) {
        auto* button = new QPushButton(link);
        button->setObjectName("catalogLink");
        const int linkColumn = values.size();
        table->horizontalHeader()->setSectionResizeMode(linkColumn, QHeaderView::Interactive);
        table->setColumnWidth(linkColumn, qMax(170, table->columnWidth(linkColumn)));
        table->setCellWidget(row, linkColumn, button);
        connect(button, &QPushButton::clicked, this, [this, id] { emit openRelated(id); });
    }
}

void CatalogView::filter()
{
    const QString query = search->text().trimmed();
    for (int i = 0; i < table->rowCount(); ++i) {
        bool match = query.isEmpty();
        for (int column = 0; !match && column < table->columnCount(); ++column) {
            const auto* cell = table->item(i, column);
            match = cell != nullptr && cell->text().contains(query, Qt::CaseInsensitive);
        }
        table->setRowHidden(i, !match);
    }
}

QString CatalogView::selectedId() const
{
    const int row = table->currentRow();
    if (row < 0 || table->isRowHidden(row) || table->item(row, 0) == nullptr) {
        return {};
    }
    return table->item(row, 0)->text();
}

void CatalogView::action(const QString& caption, bool allowed, const std::function<void()>& handler)
{
    if (allowed) {
        auto* button = new QPushButton(caption);
        button->setObjectName("catalogAction");
        button->setProperty("kind", caption.startsWith("Thêm") ? "primary" : "secondary");
        toolbar->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, handler] {
            CatalogUi::run(status, handler);
        });
    }
}

void CatalogView::pending(const QString& caption, bool allowed, const QString& reason)
{
    if (allowed) {
        auto* button = new QPushButton(caption);
        button->setObjectName("catalogAction");
        button->setToolTip(reason);
        button->setEnabled(false);
        toolbar->addWidget(button);
    }
}
