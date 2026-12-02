#pragma once
#include "CatalogView.h"

class MovieService;
class AuthService;
class QComboBox;
class QLabel;

class MovieManagementView : public CatalogView
{
public:
    MovieManagementView(MovieService& service, AuthService& auth);
    void refresh(const QString& preferredId = {});
private:
    MovieService& service;  
    AuthService& auth;
    QComboBox* showingFilter;
    QLabel* resultCount;
    QLabel* emptyState;
    void filter() override;
    void showForm(const QString& movieId);
    void add();
    void detail();
    void edit();
    void toggleActive();
    void remove();
};
