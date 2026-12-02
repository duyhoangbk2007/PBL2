#include "../../src/gui/LoginView.h"
#include "../../src/business/AuthService.h"
#include "../../src/data_access/UserRepository.h"
#include "../../src/data_access/RolePermissionRepository.h"

#include <QApplication>
#include <QDir>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <fstream>
#include <iostream>

using namespace std;

int passed = 0;
int failed = 0;

void check(bool condition, const string& name)
{
    cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
    (condition ? passed : failed)++;
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    const QString original = QDir::currentPath();
    QTemporaryDir temporary;
    if (!temporary.isValid() || !QDir::setCurrent(temporary.path())) {
        cerr << "Cannot create test directory\n";
        return 2;
    }
    {
        ofstream usersFile("users.txt");
        usersFile << "USR0001|staff|pass123|Staff Test|STAFF|1\n"
                  << "USR0002|inactive|pass123|Inactive|STAFF|0\n";
        ofstream permissionsFile("role_permissions.txt");
        permissionsFile << "STAFF|MOVIE_VIEW\n";
    }

    {
        UserRepository users("users.txt");
        RolePermissionRepository permissions("role_permissions.txt");
        if (!users.load() || !permissions.load()) {
            cerr << "Cannot load authentication fixture\n";
            QDir::setCurrent(original);
            return 2;
        }
        AuthService auth(users, permissions);
        LoginView view(auth, "");
        view.show();
        auto* username = view.findChild<QLineEdit*>("username");
        auto* password = view.findChild<QLineEdit*>("password");
        auto* signIn = view.findChild<QPushButton*>("signIn");
        QSignalSpy authenticated(&view, &LoginView::authenticated);
        check(username && password && signIn, "Login controls exist");
        if (username && password && signIn) {
            username->setText("staff");
            password->setText("wrong");
            QTest::mouseClick(signIn, Qt::LeftButton);
            QTest::qWait(10);
            check(auth.getCurrentUser() == nullptr && authenticated.isEmpty() && password->text().isEmpty(),
                  "Wrong password is rejected and cleared");

            username->setText("inactive");
            password->setText("pass123");
            QTest::mouseClick(signIn, Qt::LeftButton);
            QTest::qWait(10);
            check(auth.getCurrentUser() == nullptr && authenticated.isEmpty(),
                  "Inactive account is rejected");

            username->setText("staff");
            password->setText("pass123");
            QTest::mouseClick(signIn, Qt::LeftButton);
            QTest::qWait(10);
            check(auth.getCurrentUser() != nullptr && authenticated.size() == 1 && password->text().isEmpty(),
                  "Active account authenticates once");
            check(auth.hasPermission("MOVIE_VIEW") && !auth.hasPermission("TICKET_SELL"),
                  "Custom Permission table controls access");

            auth.logout();
            view.reset();
            check(username->text().isEmpty() && password->text().isEmpty() && auth.getCurrentUser() == nullptr,
                  "Logout clears session and login inputs");
        }

        LoginView blocked(auth, "Không thể nạp users.txt");
        auto* blockedButton = blocked.findChild<QPushButton*>("signIn");
        check(blockedButton && !blockedButton->isEnabled(), "Startup load error blocks login");
    }

    QDir::setCurrent(original);
    cout << "Passed: " << passed << "\nFailed: " << failed
         << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
