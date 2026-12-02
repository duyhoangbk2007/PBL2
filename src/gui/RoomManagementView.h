#pragma once
#include "CatalogView.h"

class RoomService;
class AuthService;
class QLabel;

class RoomManagementView : public CatalogView
{
public:
    RoomManagementView(RoomService& service, AuthService& auth);
    void refresh(const QString& preferredRoomId = {});
private:
    RoomService& service;
    AuthService& auth;
    QLabel* resultCount;
    QLabel* emptyState;
    void filter() override;
    void showForm(const QString& roomId);
    void add();
    void detail();
    void edit();
    void toggleActive();
    void remove();
};
