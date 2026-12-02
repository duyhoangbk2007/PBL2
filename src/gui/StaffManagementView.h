#pragma once
#include "CatalogView.h"

class StaffService;
class AuthService;
class QLabel;

class StaffManagementView : public CatalogView
{
    Q_OBJECT
public:
    StaffManagementView(StaffService& service, AuthService& auth);
    void refresh(const QString& preferredId = {});
private:
    void form(bool creating);
    void filter() override;
    void detail();
    void toggleActive();
    StaffService& service;
    AuthService& auth;
    QLabel* resultCount;
    QLabel* emptyState;
};
