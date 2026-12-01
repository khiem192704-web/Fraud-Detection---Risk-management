#include "ui/LoginDialog.h"
#include "ui/NeonTheme.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QVBoxLayout>

LoginDialog::LoginDialog(GuiAuthAdapter* authService, QWidget* parent)
    : QDialog(parent), authService_(authService) {
    setObjectName("LoginDialog");
    setFixedSize(500, 530);
    setWindowTitle("PBL2 — EPFD-RAS Security Gateway");
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    setupUi();
    retranslateUi();

    connect(&I18n::instance(), &I18n::languageChanged, this, &LoginDialog::retranslateUi);
}

void LoginDialog::setupUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 20, 28, 24);
    root->setSpacing(14);

    // Thanh ngôn ngữ trên cùng
    auto* topBar = new QHBoxLayout();
    topBar->addStretch();
    btnLangLogin_ = new QPushButton("VI / EN", this);
    btnLangLogin_->setObjectName("btnLangLogin");
    btnLangLogin_->setCursor(Qt::PointingHandCursor);
    btnLangLogin_->setFixedHeight(30);
    connect(btnLangLogin_, &QPushButton::clicked, this, &LoginDialog::handleLanguageToggle);
    topBar->addWidget(btnLangLogin_);
    root->addLayout(topBar);

    // Khối Logo & Tiêu đề
    auto* brandRow = new QHBoxLayout();
    brandRow->setSpacing(14);

    auto* lblShield = new QLabel(this);
    lblShield->setObjectName("lblLoginShield");
    lblShield->setAlignment(Qt::AlignCenter);
    lblShield->setFixedSize(52, 52);
    {
        const qreal dpr = 2.0;
        QPixmap shieldPix(static_cast<int>(28 * dpr), static_cast<int>(28 * dpr));
        shieldPix.setDevicePixelRatio(dpr);
        shieldPix.fill(Qt::transparent);

        QPainter p(&shieldPix);
        p.setRenderHint(QPainter::Antialiasing, true);
        QPen pen(QColor(NeonTheme::NEON_CYAN), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);

        // Shield outline
        QPainterPath shieldPath;
        shieldPath.moveTo(14.0, 3.0);
        shieldPath.lineTo(22.5, 6.5);
        shieldPath.lineTo(22.5, 13.5);
        shieldPath.cubicTo(22.5, 19.0, 18.8, 22.8, 14.0, 25.0);
        shieldPath.cubicTo(9.2, 22.8, 5.5, 19.0, 5.5, 13.5);
        shieldPath.lineTo(5.5, 6.5);
        shieldPath.closeSubpath();
        p.drawPath(shieldPath);

        // Checkmark inside shield
        QPainterPath checkPath;
        checkPath.moveTo(10.2, 14.2);
        checkPath.lineTo(13.0, 17.0);
        checkPath.lineTo(18.2, 11.4);
        p.drawPath(checkPath);

        lblShield->setPixmap(shieldPix);
    }
    NeonTheme::applyNeonGlow(lblShield, QColor(NeonTheme::NEON_CYAN), 18.0, 150);

    auto* brandCol = new QVBoxLayout();
    brandCol->setSpacing(3);
    lblTitle_ = new QLabel(this);
    lblTitle_->setObjectName("lblLoginTitle");
    NeonTheme::applyNeonGlow(lblTitle_, QColor(NeonTheme::NEON_CYAN), 14.0, 110);

    lblSubtitle_ = new QLabel(this);
    lblSubtitle_->setProperty("role", "subtitle");
    lblSubtitle_->setWordWrap(true);

    brandCol->addWidget(lblTitle_);
    brandCol->addWidget(lblSubtitle_);

    brandRow->addWidget(lblShield);
    brandRow->addLayout(brandCol, 1);
    root->addLayout(brandRow);

    // Thẻ giới thiệu vai trò hệ thống
    auto* roleCard = new QFrame(this);
    roleCard->setObjectName("loginRoleCard");
    auto* roleLayout = new QVBoxLayout(roleCard);
    roleLayout->setContentsMargins(14, 12, 14, 12);
    roleLayout->setSpacing(4);

    lblRoleTitle_ = new QLabel(roleCard);
    lblRoleTitle_->setProperty("role", "sectionTitle");
    lblRoleDesc_ = new QLabel(roleCard);
    lblRoleDesc_->setProperty("role", "subtitle");
    lblRoleDesc_->setWordWrap(true);

    roleLayout->addWidget(lblRoleTitle_);
    roleLayout->addWidget(lblRoleDesc_);
    root->addWidget(roleCard);

    // Thẻ Form xác thực
    auto* formCard = new QFrame(this);
    formCard->setObjectName("loginFormCard");
    auto* formLayout = new QVBoxLayout(formCard);
    formLayout->setContentsMargins(18, 16, 18, 16);
    formLayout->setSpacing(8);

    lblUsername_ = new QLabel(formCard);
    lblUsername_->setProperty("role", "cardTitle");
    txtUsername_ = new QLineEdit(formCard);
    txtUsername_->setObjectName("txtUsername");
    txtUsername_->setPlaceholderText("Username...");
    txtUsername_->setFixedHeight(38);

    lblPassword_ = new QLabel(formCard);
    lblPassword_->setProperty("role", "cardTitle");
    txtPassword_ = new QLineEdit(formCard);
    txtPassword_->setObjectName("txtPassword");
    txtPassword_->setEchoMode(QLineEdit::Password);
    txtPassword_->setPlaceholderText("Password...");
    txtPassword_->setFixedHeight(38);

    lblError_ = new QLabel(formCard);
    lblError_->setObjectName("lblError_");
    lblError_->setWordWrap(true);
    lblError_->setVisible(false);

    formLayout->addWidget(lblUsername_);
    formLayout->addWidget(txtUsername_);
    formLayout->addSpacing(4);
    formLayout->addWidget(lblPassword_);
    formLayout->addWidget(txtPassword_);
    formLayout->addSpacing(4);
    formLayout->addWidget(lblError_);
    root->addWidget(formCard);

    root->addStretch();

    // Hàng nút Thoát & Đăng nhập
    auto* btnRow = new QHBoxLayout();
    btnRow->setSpacing(12);

    btnExit_ = new QPushButton(this);
    btnExit_->setObjectName("btnExit");
    btnExit_->setProperty("variant", "danger");
    btnExit_->setFixedHeight(40);
    btnExit_->setCursor(Qt::PointingHandCursor);
    connect(btnExit_, &QPushButton::clicked, this, &QDialog::reject);

    btnLogin_ = new QPushButton(this);
    btnLogin_->setObjectName("btnLogin");
    btnLogin_->setProperty("variant", "primary");
    btnLogin_->setFixedHeight(40);
    btnLogin_->setDefault(true);
    btnLogin_->setCursor(Qt::PointingHandCursor);
    NeonTheme::applyNeonGlow(btnLogin_, QColor(NeonTheme::NEON_CYAN), 16.0, 130);
    connect(btnLogin_, &QPushButton::clicked, this, &LoginDialog::handleLoginClicked);
    connect(txtPassword_, &QLineEdit::returnPressed, this, &LoginDialog::handleLoginClicked);
    connect(txtUsername_, &QLineEdit::returnPressed, this, &LoginDialog::handleLoginClicked);

    btnRow->addWidget(btnExit_, 1);
    btnRow->addWidget(btnLogin_, 2);
    root->addLayout(btnRow);
}

void LoginDialog::retranslateUi() {
    btnLangLogin_->setText(I18n::instance().language() == Language::VIETNAMESE ? "🌐 VI / EN" : "🌐 EN / VI");
    lblTitle_->setText(TR("login_title"));
    lblSubtitle_->setText(TR("login_sub"));
    lblRoleTitle_->setText(TR("login_role_title"));
    lblRoleDesc_->setText(TR("login_role_desc"));
    lblUsername_->setText(TR("lbl_username"));
    lblPassword_->setText(TR("lbl_password"));
    txtUsername_->setPlaceholderText(TR("ph_username"));
    txtPassword_->setPlaceholderText(TR("ph_password"));
    btnExit_->setText(TR("btn_exit"));
    btnLogin_->setText(TR("btn_login"));
}

void LoginDialog::handleLanguageToggle() {
    I18n::instance().toggleLanguage();
}

void LoginDialog::handleLoginClicked() {
    const QString user = txtUsername_->text().trimmed();
    const QString pass = txtPassword_->text();

    if (user.isEmpty() || pass.isEmpty()) {
        lblError_->setText(TR("err_login_empty"));
        lblError_->setVisible(true);
        return;
    }

    if (authService_ && authService_->login(user, pass)) {
        lblError_->setVisible(false);
        accept();
    } else {
        lblError_->setText(TR("err_login_invalid"));
        lblError_->setVisible(true);
        txtPassword_->selectAll();
        txtPassword_->setFocus();
    }
}
