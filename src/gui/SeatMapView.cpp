#include "SeatMapView.h"
#include "CatalogView.h"
#include "SeatPalette.h"
#include "../business/RoomService.h"
#include "../business/SeatService.h"
#include <QAbstractTableModel>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QShortcut>
#include <QStyledItemDelegate>
#include <QTableView>
#include <QVBoxLayout>
#include <map>
#include <memory>
#include <exception>

namespace {
struct Cell {
    QString id;
    SeatType type = SeatType::STANDARD;
};
using Positions = std::map<std::pair<int, int>, Cell>;

const QStringList types = {"STANDARD", "VIP", "COUPLE"};

class SeatTile : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        const int type = index.data(Qt::UserRole).toInt();
        const int inset = type == static_cast<int>(SeatType::COUPLE) ?
            SeatPalette::CoupleInset : SeatPalette::RegularInset;
        const QRect box = option.rect.adjusted(inset, SeatPalette::VerticalInset,
                                               -inset, -SeatPalette::VerticalInset);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        QPen pen(Qt::NoPen);
        if (option.state & QStyle::State_Selected) {
            pen.setColor(QColor("#455fe1"));
            pen.setWidth(2);
        }
        painter->setPen(pen);
        painter->setBrush(index.data(Qt::BackgroundRole).value<QColor>());
        painter->drawRoundedRect(box, SeatPalette::Radius, SeatPalette::Radius);
        painter->setPen(QColor(SeatPalette::Text));
        painter->drawText(box, Qt::AlignCenter, painter->fontMetrics().elidedText(
            index.data().toString(), Qt::ElideRight, box.width() - 4));
        painter->restore();
    }
};
}

class SeatGrid : public QAbstractTableModel
{
public:
    using QAbstractTableModel::QAbstractTableModel;
    int rows = 0;
    int columns = 0;
    Positions cells;
    void replace(int newRows, int newColumns, Positions positions)
    {
        beginResetModel();
        rows = newRows;
        columns = newColumns;
        cells = std::move(positions);
        endResetModel();
    }
    int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : rows; }
    int columnCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : columns; }
    QVariant headerData(int section, Qt::Orientation direction, int role) const override
    {
        if (role == Qt::DisplayRole && direction == Qt::Vertical) {
            return SeatPalette::rowName(section + 1);
        }
        if (role == Qt::DisplayRole && direction == Qt::Horizontal) {
            return QString::number(section + 1);
        }
        return QAbstractTableModel::headerData(section, direction, role);
    }
    QVariant data(const QModelIndex& index, int role) const override
    {
        const auto pos = cells.find({index.row() + 1, index.column() + 1});
        const bool empty = pos == cells.end();
        if (role == Qt::UserRole) {
            return empty ? -1 : static_cast<int>(pos->second.type);
        }
        if (role == Qt::DisplayRole) {
            return empty ? QString("+") : pos->second.id;
        }
        if (role == Qt::BackgroundRole) {
            return empty ? QColor(SeatPalette::Empty) : SeatPalette::color(pos->second.type);
        }
        if (role == Qt::ToolTipRole || role == Qt::AccessibleTextRole) {
            return empty ? QString::fromUtf8("Vị trí không có ghế · Nhấn + để thêm") :
                pos->second.id + " · " + SeatPalette::name(pos->second.type);
        }
        return {};
    }
};

SeatMapView::SeatMapView(RoomService& rooms, SeatService& seats, AuthService& auth, bool transactionReady)
    : rooms(rooms), seats(seats), auth(auth), transactionReady(transactionReady),
      picker(new QComboBox), grid(new SeatGrid(this)), status(new QLabel),
      roomInfo(new QLabel), panelTitle(new QLabel)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    picker->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    auto* toolbar = new QHBoxLayout;
    toolbar->addWidget(new QLabel("Phòng chiếu"));
    toolbar->addWidget(picker);
    toolbar->addStretch();
    roomInfo->setObjectName("seatRoomInfo");
    toolbar->addWidget(roomInfo);
    layout->addLayout(toolbar);
    auto* panel = new QFrame;
    panel->setObjectName("panel");
    auto* body = new QVBoxLayout(panel);
    body->setContentsMargins(22, 20, 22, 18);
    panelTitle->setObjectName("seatPanelTitle");
    body->addWidget(panelTitle);
    auto* screen = new QLabel("M À N   H Ì N H");
    screen->setObjectName("cinemaScreen");
    screen->setAlignment(Qt::AlignCenter);
    body->addWidget(screen);
    auto* matrix = new QTableView;
    matrix->setObjectName("seatMatrix");
    matrix->setModel(grid);
    matrix->setItemDelegate(new SeatTile(matrix));
    matrix->setShowGrid(false);
    matrix->setFrameShape(QFrame::NoFrame);
    matrix->setSelectionMode(QAbstractItemView::SingleSelection);
    matrix->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    matrix->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    matrix->horizontalHeader()->setDefaultSectionSize(SeatPalette::CellWidth);
    matrix->verticalHeader()->setDefaultSectionSize(SeatPalette::CellHeight);
    auto* centered = new QHBoxLayout;
    centered->addStretch();
    centered->addWidget(matrix, 100);
    centered->addStretch();
    body->addLayout(centered, 1);
    connect(grid, &QAbstractItemModel::modelReset, matrix, [matrix, this] {
        const qint64 desired = static_cast<qint64>(SeatPalette::CellWidth) * grid->columns +
            matrix->verticalHeader()->sizeHint().width() + 24;
        matrix->setMaximumWidth(static_cast<int>(qMin<qint64>(desired, QWIDGETSIZE_MAX)));
    });
    auto* legend = new QHBoxLayout;
    for (const auto& item : {std::pair<const char*, const char*>{"Ghế thường", SeatPalette::Standard},
                             {"Ghế VIP", SeatPalette::Vip}, {"Ghế đôi", SeatPalette::Couple},
                             {"Không có ghế (+)", SeatPalette::Empty}}) {
        auto* tag = new QLabel(QString::fromUtf8(item.first));
        tag->setObjectName("seatLegend");
        tag->setStyleSheet(SeatPalette::legendStyle(item.second));
        legend->addWidget(tag);
    }
    legend->addStretch();
    body->addLayout(legend);
    auto* help = new QLabel("Chọn ghế để xem hoặc đổi loại; chọn dấu + để thêm ghế. Kích thước sơ đồ được chỉnh trong Quản lý phòng chiếu.");
    help->setWordWrap(true);
    help->setObjectName("seatHelp");
    body->addWidget(help);
    layout->addWidget(panel, 1);
    status->setWordWrap(true);
    status->setTextFormat(Qt::PlainText);
    layout->addWidget(status);
    connect(picker, &QComboBox::currentIndexChanged, this, [this] {
        status->clear();
        CatalogUi::run(status, [this] { loadRoom(); });
    });
    auto inspect = [this](const QModelIndex& index) {
        CatalogUi::run(status, [&] { openCell(index.row() + 1, index.column() + 1); });
    };
    connect(matrix, &QTableView::clicked, this, inspect);
    auto* enter = new QShortcut(QKeySequence(Qt::Key_Return), matrix);
    enter->setContext(Qt::WidgetShortcut);
    connect(enter, &QShortcut::activated, this, [matrix, inspect] {
        if (matrix->currentIndex().isValid()) {
            inspect(matrix->currentIndex());
        }
    });
}

void SeatMapView::refresh(const QString& preferredRoom)
{
    CatalogUi::run(status, [&] {
        const auto id = preferredRoom.isEmpty() ? picker->currentData().toString() : preferredRoom;
        QSignalBlocker blocker(picker);
        picker->clear();
        grid->replace(0, 0, {});
        const int count = rooms.getRoomCount();
        for (int i = 0; i < count; ++i) {
            const auto* room = rooms.getRoomAt(i);
            if (room) {
                const auto key = QString::fromStdString(room->getRoomId());
                picker->addItem(key + " · " + QString::fromStdString(room->getName()), key);
            }
        }
        const int selected = picker->findData(id);
        if (selected >= 0) {
            picker->setCurrentIndex(selected);
        }
        loadRoom();
    });
}

void SeatMapView::loadRoom()
{
    grid->replace(0, 0, {});
    roomInfo->clear();
    panelTitle->setText("Sơ đồ ghế");
    const auto key = picker->currentData().toString().toStdString();
    const auto* room = rooms.findRoomById(key);
    if (!room) {
        status->setText("Chưa có phòng để hiển thị.");
        return;
    }
    panelTitle->setText("Sơ đồ ghế · " + QString::fromStdString(room->getName()));
    Positions positions;
    const int count = seats.getSeatCount();
    for (int i = 0; i < count; ++i) {
        const auto* seat = seats.getSeatAt(i);
        if (seat && seat->getRoomId() == key) {
            positions[{seat->getRow(), seat->getColumn()}] = {QString::fromStdString(seat->getSeatId()), seat->getSeatType()};
        }
    }
    grid->replace(room->getRowCount(), room->getColumnCount(), std::move(positions));
    roomInfo->setText(QString("%1 hàng × %2 cột · %3 ghế · %4")
                          .arg(room->getRowCount()).arg(room->getColumnCount())
                          .arg(grid->cells.size())
                          .arg(room->isActive() ? "Đang hoạt động" : "Ngừng hoạt động"));
}

void SeatMapView::openCell(int row, int column)
{
    const auto roomId = picker->currentData().toString();
    const auto key = roomId.toStdString();
    const auto* room = rooms.findRoomById(key);
    if (!room) {
        status->setText("Không tìm thấy phòng.");
        return;
    }
    const auto pos = grid->cells.find({row, column});
    const bool empty = pos == grid->cells.end();
    const bool edit = transactionReady && auth.hasPermission(empty ? "SEAT_ADD" : "SEAT_UPDATE");
    const bool remove = transactionReady && !empty && auth.hasPermission("SEAT_DELETE");
    if (empty && !edit) {
        status->setText(!transactionReady ? "Dữ liệu giao dịch chưa sẵn sàng; chỉ được xem sơ đồ ghế." :
                        "Bạn chỉ được xem ô trống.");
        return;
    }
    const QString id = empty ? SeatPalette::rowName(row) + QString("%1").arg(column, 2, 10, QChar('0')) : pos->second.id;
    const auto seatId = id.toStdString();
    const auto* existing = seats.findSeatById(key, seatId);
    if ((!empty && !existing) || (empty && existing)) {
        status->setText("Mã ghế hoặc vị trí không còn phù hợp. Kiểm tra lại sơ đồ.");
        loadRoom();
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle(empty ? "Thêm ghế" : "Thông tin ghế");
    QFormLayout form(&dialog);
    form.addRow("Phòng", new QLabel(roomId));
    form.addRow("Mã ghế", new QLabel(id.toHtmlEscaped()));
    form.addRow("Hàng / Cột", new QLabel(QString("%1 / %2").arg(row).arg(column)));
    QComboBox type;
    type.addItems(types);
    if (existing) {
        type.setCurrentIndex(static_cast<int>(existing->getSeatType()));
    }
    type.setEnabled(edit);
    form.addRow("Loại ghế", &type);
    if (!transactionReady) {
        form.addRow(new QLabel("Dữ liệu giao dịch chưa sẵn sàng; không thể sửa ghế."));
    }
    QLabel error(&dialog);
    error.setObjectName("seatFormError");
    error.setTextFormat(Qt::PlainText);
    error.setWordWrap(true);
    form.addRow(&error);
    QDialogButtonBox buttons(QDialogButtonBox::Close);
    if (edit) {
        buttons.addButton(QDialogButtonBox::Ok);
    }
    QPushButton* deleteButton = nullptr;
    if (remove) {
        deleteButton = buttons.addButton("Xóa ghế", QDialogButtonBox::DestructiveRole);
    }
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    bool changed = false;
    auto submit = [&](bool deleting) {
        error.clear();
        if (!transactionReady || !auth.hasPermission(deleting ? "SEAT_DELETE" :
                                                      empty ? "SEAT_ADD" : "SEAT_UPDATE")) {
            error.setText("Bạn không có quyền thao tác hoặc dữ liệu giao dịch chưa sẵn sàng.");
            return;
        }
        try {
            const auto* currentRoom = rooms.findRoomById(key);
            if (!currentRoom || row > currentRoom->getRowCount() ||
                column > currentRoom->getColumnCount()) {
                error.setText("Phòng hoặc kích thước sơ đồ đã thay đổi. Đóng form để tải lại.");
                return;
            }
            const auto* currentSeat = seats.findSeatById(key, seatId);
            if (empty ? currentSeat != nullptr :
                        currentSeat == nullptr || currentSeat->getRow() != row || currentSeat->getColumn() != column) {
                error.setText("Mã ghế hoặc vị trí đã thay đổi. Đóng form để tải lại.");
                return;
            }
            const auto newType = static_cast<SeatType>(type.currentIndex());
            if (deleting) {
                changed = seats.removeSeat(key, seatId);
            } else if (empty) {
                auto seat = std::make_unique<Seat>(key, seatId, row, column, newType);
                changed = seats.addSeat(seat.get());
                if (changed) {
                    seat.release();
                }
            } else {
                changed = seats.updateSeat(Seat(key, seatId, row, column, newType));
            }
            if (!changed) {
                error.setText("Service từ chối thao tác. Kiểm tra quyền, sơ đồ phòng, vị trí ghế và lịch sử vé.");
                return;
            }
            dialog.accept();
        } catch (const std::exception& exception) {
            error.setText("Không thể cập nhật ghế: " + QString::fromUtf8(exception.what()));
        }
    };
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] { submit(false); });
    if (deleteButton) {
        connect(deleteButton, &QPushButton::clicked, &dialog, [&] {
            if (QMessageBox::question(&dialog, "Xóa ghế", "Xóa ghế " + id + "?",
                                      QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
                submit(true);
            }
        });
    }
    dialog.exec();
    loadRoom();
    if (changed) {
        status->setText("Đã cập nhật sơ đồ ghế trong bộ nhớ. Chưa ghi xuống tệp.");
    }
}
