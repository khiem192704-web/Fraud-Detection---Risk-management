#include "ui/LoginDialog.h"
#include "ui/MainWindow.h"
#include "ui/NeonTheme.h"

#include <QApplication>
#include <QFont>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("EPFD-RAS — PBL2");
    app.setOrganizationName("DUT PBL2");

    QFont defaultFont("Segoe UI", 10);
    app.setFont(defaultFont);

    NeonTheme::loadNeonStyleSheet(app);

    GuiAuthAdapter authService;

    // Vòng lặp LoginDialog <-> MainWindow (hỗ trợ đăng xuất quay lại màn hình đăng nhập)
    while (true) {
        LoginDialog loginDlg(&authService);
        if (loginDlg.exec() != QDialog::Accepted) {
            break;
        }

        bool wantRelogin = false;
        MainWindow mainWin(&authService);
        QObject::connect(&mainWin, &MainWindow::logoutRequested, [&]() {
            authService.logout();
            wantRelogin = true;
            mainWin.close();
        });

        mainWin.show();
        app.exec();

        if (!wantRelogin) {
            break;
        }
    }

    return 0;
}
