#pragma once
#include "CatalogView.h"

class MemberService;
class AuthService;
class QLabel;

class MemberManagementView : public CatalogView
{
    Q_OBJECT
public:
    MemberManagementView(MemberService& service, AuthService& auth);
    void refresh(const QString& preferredId = {});
private:
    void form(bool creating);
    void filter() override;
    void detail();
    MemberService& service;
    AuthService& auth;
    QLabel* resultCount;
    QLabel* emptyState;
};
