#include "MovieManagementView.h"
#include "../business/MovieService.h"
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QSet>
#include <QSpinBox>
#include <QTableWidget>

MovieManagementView::MovieManagementView(MovieService& service, AuthService& auth)
    : CatalogView({"Mã phim", "Phim / Thể loại", "Thời lượng", "Độ tuổi",
                   "Khoảng chiếu", "Trạng thái", "Suất chiếu"}),
      service(service), auth(auth)
{
    search->setPlaceholderText("Tìm mã hoặc tên phim…");
    showingFilter = new QComboBox(this);
    showingFilter->setObjectName("movieShowingFilter");
    showingFilter->addItems({"Tất cả phim", "Đang chiếu", "Sắp chiếu"});
    toolbar->insertWidget(1, showingFilter);
    resultCount = new QLabel(this);
    resultCount->setObjectName("movieResultCount");
    toolbar->insertWidget(2, resultCount);
    emptyState = new QLabel("Không có phim phù hợp.", this);
    emptyState->setObjectName("empty");
    emptyState->setAlignment(Qt::AlignCenter);
    emptyState->setWordWrap(true);
    layout()->addWidget(emptyState);
    connect(showingFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this] { filter(); });

    action("Thêm phim", auth.hasPermission("MOVIE_ADD"), [this] { add(); });
    action("Chi tiết", auth.hasPermission("MOVIE_VIEW"), [this] { detail(); });
    action("Sửa", auth.hasPermission("MOVIE_UPDATE"), [this] { edit(); });
    action("Bật / tắt", auth.hasPermission("MOVIE_UPDATE"), [this] { toggleActive(); });
    action("Xóa", auth.hasPermission("MOVIE_DELETE"), [this] { remove(); });
    refresh();
}

void MovieManagementView::filter()
{
    try {
        QSet<QString> allowedIds;
        if (showingFilter->currentIndex() != 0) {
            const auto movies = showingFilter->currentIndex() == 1
                ? service.getNowShowingMovies() : service.getComingSoonMovies();
            for (const Movie* movie : movies) {
                if (movie != nullptr) {
                    allowedIds.insert(QString::fromStdString(movie->getMovieId()));
                }
            }
        }
        const QString query = search->text().trimmed();
        int visible = 0;
        for (int row = 0; row < table->rowCount(); ++row) {
            const QString id = table->item(row, 0)->text();
            const bool matchesText = id.contains(query, Qt::CaseInsensitive) ||
                table->item(row, 1)->text().contains(query, Qt::CaseInsensitive);
            const bool matchesShowing = showingFilter->currentIndex() == 0 || allowedIds.contains(id);
            const bool show = matchesText && matchesShowing;
            table->setRowHidden(row, !show);
            visible += show ? 1 : 0;
        }
        resultCount->setText(QString::number(visible) + " / " +
                             QString::number(table->rowCount()) + " phim");
        emptyState->setVisible(visible == 0);
    } catch (const std::exception& error) {
        status->setText("Không thể lọc phim: " + QString::fromUtf8(error.what()));
        table->clearSelection();
        resultCount->setText("Không thể lọc danh sách");
        emptyState->hide();
    }
}

void MovieManagementView::refresh(const QString& preferredId)
{
    const QString keepId = preferredId.isEmpty() ? selectedId() : preferredId;
    try {
        QStringList rows;
        const int count = service.getMovieCount();
        for (int i = 0; i < count; ++i) {
            const Movie* movie = service.getMovieAt(i);
            if (movie == nullptr) {
                continue;
            }
            rows << QString::fromStdString(movie->getMovieId())
                 << (QString::fromStdString(movie->getTitle()) + "\n" +
                     QString::fromStdString(movie->getGenre()))
                 << QString::number(movie->getDurationMinutes()) + " phút"
                 << QString::number(movie->getMinAge()) + "+"
                 << (QString::fromStdString(movie->getReleaseDate()) + "\nđến " +
                     QString::fromStdString(movie->getEndDate()))
                 << (movie->isActive() ? "Hoạt động" : "Ngừng hoạt động");
        }
        table->setRowCount(0);
        for (int i = 0; i + 5 < rows.size(); i += 6) {
            const QString id = rows.at(i);
            append(rows.mid(i, 6), auth.hasPermission("SHOWTIME_VIEW") ? "Xem suất chiếu →" : "", id);
        }
        emptyState->setText("Không có phim phù hợp.");
        filter();
        for (int row = 0; row < table->rowCount(); ++row) {
            if (!table->isRowHidden(row) && table->item(row, 0)->text() == keepId) {
                table->selectRow(row);
                break;
            }
        }
    } catch (const std::exception& error) {
        status->setText("Không tải được danh sách phim: " + QString::fromUtf8(error.what()));
        table->setRowCount(0);
        resultCount->setText("Không thể tải dữ liệu");
        emptyState->setText("Không thể tải danh sách phim.");
        emptyState->show();
    }
}

void MovieManagementView::showForm(const QString& movieId)
{
    const bool creating = movieId.isEmpty();
    QString titleValue, genreValue;
    QDate releaseValue = QDate::currentDate();
    QDate endValue = releaseValue.addMonths(1);
    int durationValue = 90;
    int ageValue = 0;
    bool active = true;
    bool hasShows = false;
    if (!creating) {
        const Movie* movie = service.findMovieById(movieId.toStdString());
        if (movie == nullptr) {
            status->setText("Phim không còn trong danh sách.");
            refresh();
            return;
        }
        titleValue = QString::fromStdString(movie->getTitle());
        genreValue = QString::fromStdString(movie->getGenre());
        releaseValue = QDate::fromString(QString::fromStdString(movie->getReleaseDate()), "yyyy-MM-dd");
        endValue = QDate::fromString(QString::fromStdString(movie->getEndDate()), "yyyy-MM-dd");
        durationValue = movie->getDurationMinutes();
        ageValue = movie->getMinAge();
        active = movie->isActive();
        hasShows = movie->getShowtimeCount() > 0;
    }
    QDialog dialog(this);
    dialog.setWindowTitle(creating ? "Thêm phim" : "Sửa phim");
    QFormLayout form(&dialog);
    if (!creating) {
        form.addRow("Mã phim", new QLabel(movieId, &dialog));
    }
    QLineEdit title(titleValue, &dialog);
    QLineEdit genre(genreValue, &dialog);
    form.addRow("Tên phim", &title);
    form.addRow("Thể loại", &genre);
    QSpinBox* duration = CatalogUi::number(form, "Thời lượng (phút)", durationValue, 1);
    QSpinBox* age = CatalogUi::number(form, "Tuổi tối thiểu", ageValue, 0);
    QDateEdit release(releaseValue, &dialog);
    QDateEdit end(endValue, &dialog);
    for (QDateEdit* field : {&release, &end}) {
        field->setDisplayFormat("yyyy-MM-dd");
        field->setCalendarPopup(true);
        field->setMinimumDate(QDate(1, 1, 1));
        field->setMaximumDate(QDate(9999, 12, 31));
    }
    form.addRow("Khởi chiếu", &release);
    form.addRow("Kết thúc", &end);
    if (hasShows) {
        duration->setEnabled(false);
        release.setEnabled(false);
        end.setEnabled(false);
        form.addRow(new QLabel("Phim đã có suất chiếu: không đổi thời lượng hoặc khoảng chiếu.", &dialog));
    }
    QLabel error(&dialog);
    error.setObjectName("movieFormError");
    error.setWordWrap(true);
    error.setTextFormat(Qt::PlainText);
    form.addRow(&error);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form.addRow(&buttons);
    bool changed = false;
    QString changedId = movieId;
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (title.text().trimmed().isEmpty() || genre.text().trimmed().isEmpty() ||
            title.text().contains('|') || genre.text().contains('|') || release.date() > end.date()) {
            error.setText("Nhập tên, thể loại và khoảng chiếu hợp lệ.");
            return;
        }
        Movie values(movieId.toStdString(), title.text().trimmed().toStdString(),
                     genre.text().trimmed().toStdString(), duration->value(), age->value(),
                     release.date().toString("yyyy-MM-dd").toStdString(),
                     end.date().toString("yyyy-MM-dd").toStdString(), active);
        try {
            if (!(creating ? service.addMovie(&values) : service.updateMovie(values))) {
                error.setText("Service từ chối thao tác. Kiểm tra dữ liệu và suất chiếu liên kết.");
                return;
            }
            changed = true;
            dialog.accept();
        } catch (const std::exception& exception) {
            error.setText("Không lưu được phim: " + QString::fromUtf8(exception.what()));
        }
    });
    dialog.exec();
    if (changed) {
        status->setText("Đã cập nhật phim trong bộ nhớ. Chưa ghi xuống tệp.");
        refresh(changedId);
        if (creating && table->rowCount() > 0 &&
            !table->isRowHidden(table->rowCount() - 1)) {
            table->selectRow(table->rowCount() - 1);
        }
    }
}

void MovieManagementView::add()
{
    showForm({});
}

void MovieManagementView::edit()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một phim trong danh sách.");
        return;
    }
    showForm(id);
}

void MovieManagementView::detail()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một phim trong danh sách.");
        return;
    }
    const Movie* movie = service.findMovieById(id.toStdString());
    if (movie == nullptr) {
        status->setText("Phim không còn trong danh sách.");
        refresh();
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle("Chi tiết phim");
    QFormLayout form(&dialog);
    form.addRow("Mã phim", new QLabel(id, &dialog));
    form.addRow("Tên phim", new QLabel(QString::fromStdString(movie->getTitle()), &dialog));
    form.addRow("Thể loại", new QLabel(QString::fromStdString(movie->getGenre()), &dialog));
    form.addRow("Thời lượng", new QLabel(QString::number(movie->getDurationMinutes()) + " phút", &dialog));
    form.addRow("Tuổi tối thiểu", new QLabel(QString::number(movie->getMinAge()) + "+", &dialog));
    form.addRow("Khởi chiếu", new QLabel(QString::fromStdString(movie->getReleaseDate()), &dialog));
    form.addRow("Kết thúc", new QLabel(QString::fromStdString(movie->getEndDate()), &dialog));
    form.addRow("Trạng thái", new QLabel(movie->isActive() ? "Hoạt động" : "Ngừng hoạt động", &dialog));
    QDialogButtonBox buttons(QDialogButtonBox::Close, &dialog);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

void MovieManagementView::toggleActive()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một phim trong danh sách.");
        return;
    }
    const Movie* movie = service.findMovieById(id.toStdString());
    if (movie == nullptr) {
        status->setText("Phim không còn trong danh sách.");
        refresh();
        return;
    }
    const bool activate = !movie->isActive();
    const QString caption = activate ? "Kích hoạt phim" : "Ngừng hoạt động";
    if (QMessageBox::question(this, caption, caption + " " + id + "?",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    if (!service.setMovieActive(id.toStdString(), activate)) {
        status->setText("Không thể đổi trạng thái phim. Kiểm tra suất chiếu tương lai.");
        return;
    }
    status->setText("Đã đổi trạng thái phim trong bộ nhớ. Chưa ghi xuống tệp.");
    refresh(id);
}

void MovieManagementView::remove()
{
    const QString id = selectedId();
    if (id.isEmpty()) {
        status->setText("Hãy chọn một phim trong danh sách.");
        return;
    }
    if (QMessageBox::question(this, "Xóa phim", "Xóa phim " + id + "?",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    if (!service.removeMovie(id.toStdString())) {
        status->setText("Không thể xóa phim. Kiểm tra suất chiếu liên kết.");
        return;
    }
    status->setText("Đã xóa phim trong bộ nhớ. Chưa ghi xuống tệp.");
    refresh();
}
