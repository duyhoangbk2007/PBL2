#pragma once
#include "CatalogView.h"

class AuthService;
class ShowtimeService;
class MovieService;
class RoomService;
class QComboBox;
class QDateEdit;
class QLabel;
class QPushButton;

class ShowtimeManagementView : public CatalogView
{
    Q_OBJECT
public:
    ShowtimeManagementView(ShowtimeService& service, MovieService& movies, RoomService& rooms,
                           AuthService& auth, bool transactionReady);
    void refresh(const QString& movieId = {});
private:
    void filter() override;
    void form(bool creating);
    void detail();
    void cancel();
    void remove();
    void updateActions();
    ShowtimeService& service;
    MovieService& movies;
    RoomService& rooms;
    AuthService& auth;
    bool transactionReady;
    QComboBox* byMovie;
    QComboBox* byRoom;
    QDateEdit* byDate;
    QComboBox* byStatus;
    QLabel* resultCount;
    QLabel* emptyState;
    QPushButton* editButton = nullptr;
    QPushButton* cancelButton = nullptr;
    QPushButton* removeButton = nullptr;
};
