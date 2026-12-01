#ifndef EPFD_UI_LOGINDIALOG_H
#define EPFD_UI_LOGINDIALOG_H

#include "ui/BackendBridge.h"
#include "ui/I18n.h"

#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(GuiAuthAdapter* authService, QWidget* parent = nullptr);
    ~LoginDialog() override = default;

private slots:
    void handleLoginClicked();
    void handleLanguageToggle();
    void retranslateUi();

private:
    void setupUi();

    GuiAuthAdapter* authService_ = nullptr;

    QPushButton* btnLangLogin_ = nullptr;
    QLabel* lblTitle_          = nullptr;
    QLabel* lblSubtitle_       = nullptr;
    QLabel* lblRoleTitle_      = nullptr;
    QLabel* lblRoleDesc_       = nullptr;
    QLabel* lblUsername_       = nullptr;
    QLabel* lblPassword_       = nullptr;
    QLineEdit* txtUsername_    = nullptr;
    QLineEdit* txtPassword_    = nullptr;
    QLabel* lblError_          = nullptr;
    QPushButton* btnExit_      = nullptr;
    QPushButton* btnLogin_     = nullptr;
};

#endif // EPFD_UI_LOGINDIALOG_H
