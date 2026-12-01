#ifndef EPFD_UI_NEONTHEME_H
#define EPFD_UI_NEONTHEME_H

#include <QApplication>
#include <QColor>
#include <QFile>
#include <QGraphicsDropShadowEffect>
#include <QString>
#include <QTextStream>
#include <QWidget>

namespace NeonTheme {

// Design Tokens — Neon Cyber-Fintech Dark Mode
inline constexpr const char* BG_VOID        = "#070B19";
inline constexpr const char* BG_DEEP        = "#0B132B";
inline constexpr const char* BG_SURFACE     = "#101935";
inline constexpr const char* BG_ELEVATED    = "#152247";
inline constexpr const char* BG_INPUT       = "#091024";

inline constexpr const char* BORDER_SUBTLE  = "#1E3A8A";
inline constexpr const char* BORDER_MUTED   = "#172554";
inline constexpr const char* BORDER_NEON    = "#00F0FF";

inline constexpr const char* NEON_CYAN      = "#00E5FF";
inline constexpr const char* NEON_BLUE      = "#3B82F6";
inline constexpr const char* NEON_EMERALD   = "#00FF9D";
inline constexpr const char* NEON_AMBER     = "#FFB800";
inline constexpr const char* NEON_CRIMSON   = "#FF3366";

inline constexpr const char* TEXT_PRIMARY   = "#F1F5F9";
inline constexpr const char* TEXT_SECONDARY = "#94A3B8";
inline constexpr const char* TEXT_MUTED     = "#64748B";

inline void applyNeonGlow(QWidget* target, const QColor& glowColor, qreal blurRadius = 18.0, int alpha = 140) {
    if (!target) return;
    auto* effect = new QGraphicsDropShadowEffect(target);
    effect->setBlurRadius(blurRadius);
    effect->setOffset(0.0, 0.0);
    QColor c = glowColor;
    c.setAlpha(alpha);
    effect->setColor(c);
    target->setGraphicsEffect(effect);
}

inline QColor decisionColor(const QString& decision) {
    const QString d = decision.toUpper();
    if (d == "APPROVE" || d == "ACTIVE" || d == "VERIFIED" || d == "TRUSTED") {
        return QColor(NEON_EMERALD);
    }
    if (d == "REVIEW" || d == "CHALLENGE" || d == "SUSPICIOUS" || d == "HIGH") {
        return QColor(NEON_AMBER);
    }
    if (d == "BLOCK" || d == "CRITICAL" || d == "FROZEN" || d == "BANNED") {
        return QColor(NEON_CRIMSON);
    }
    return QColor(NEON_CYAN);
}

inline bool loadNeonStyleSheet(QApplication& app) {
    QFile qssFile(":/styles/neon_dark.qss");
    if (!qssFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        // Fallback khi chạy ngoài qrc
        qssFile.setFileName("resources/neon_dark.qss");
        if (!qssFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return false;
        }
    }
    QTextStream in(&qssFile);
    app.setStyleSheet(in.readAll());
    return true;
}

} // namespace NeonTheme

#endif // EPFD_UI_NEONTHEME_H
