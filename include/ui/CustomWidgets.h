#ifndef EPFD_UI_CUSTOMWIDGETS_H
#define EPFD_UI_CUSTOMWIDGETS_H

#include "ui/NeonTheme.h"

#include <QAbstractButton>
#include <QColor>
#include <QEasingCurve>
#include <QFont>
#include <QLabel>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPoint>
#include <QPointF>
#include <QRadialGradient>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantAnimation>
#include <QVector>
#include <QWidget>
#include <algorithm>
#include <cmath>

// Helper tạo pill badge có icon + chữ cho bảng và dialog
inline QLabel* makeNeonStatusPill(const QString& statusText, QWidget* parent = nullptr) {
    const QString up = statusText.trimmed().toUpper();
    QString icon = "•";
    QString badgeType = "cyan";
    if (up == "APPROVE" || up == "ACTIVE" || up == "VERIFIED" || up == "TRUSTED" || up == "LOW") {
        icon = "✓";
        badgeType = "approve";
    } else if (up == "CHALLENGE") {
        icon = "⚡";
        badgeType = "challenge";
    } else if (up == "REVIEW" || up == "SUSPICIOUS" || up == "UNVERIFIED") {
        icon = "⚠";
        badgeType = "review";
    } else if (up == "BLOCK" || up == "CRITICAL" || up == "FROZEN" || up == "BANNED" || up == "HIGH") {
        icon = "✕";
        badgeType = "block";
    }
    auto* lbl = new QLabel(QString("%1 %2").arg(icon, statusText), parent);
    lbl->setProperty("badge", badgeType);
    lbl->setAlignment(Qt::AlignCenter);
    return lbl;
}

// ============================================================================
// 1. SparklineWidget — Biểu đồ đường mini phát sáng Neon cho 4 thẻ KPI
// ============================================================================
class SparklineWidget : public QWidget {
    Q_OBJECT
public:
    explicit SparklineWidget(const QColor& lineColor = QColor(NeonTheme::NEON_CYAN), QWidget* parent = nullptr)
        : QWidget(parent), color_(lineColor) {
        setMinimumSize(86, 36);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        auto* timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this]() {
            pulsePhase_ += 0.14;
            if (pulsePhase_ > 6.283185) pulsePhase_ -= 6.283185;
            update();
        });
        timer->start(50);
    }

    void setData(const QVector<double>& points) {
        points_ = points;
        update();
    }

    void appendValue(double v) {
        points_.push_back(v);
        if (points_.size() > 14) {
            points_.pop_front();
        }
        update();
    }

    void setLineColor(const QColor& c) {
        color_ = c;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        if (points_.size() < 2) return;

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const double padX = 5.0;
        const double padY = 6.0;
        const double w = width() - 2.0 * padX;
        const double h = height() - 2.0 * padY;
        if (w <= 2.0 || h <= 2.0) return;

        auto [minIt, maxIt] = std::minmax_element(points_.begin(), points_.end());
        double minV = *minIt;
        double maxV = *maxIt;
        double span = (maxV - minV) < 1e-6 ? 1.0 : (maxV - minV);

        QPainterPath linePath;
        QPainterPath fillPath;
        QVector<QPointF> coords;
        coords.reserve(points_.size());

        for (int i = 0; i < points_.size(); ++i) {
            double x = padX + (w * i) / (points_.size() - 1);
            double norm = (points_[i] - minV) / span;
            double osc = std::sin(pulsePhase_ + i * 0.65) * 1.4;
            double y = std::clamp(padY + h * (1.0 - norm) + osc, padY, padY + h);
            coords.push_back(QPointF(x, y));
        }

        linePath.moveTo(coords.first());
        for (int i = 1; i < coords.size(); ++i) {
            const QPointF prev = coords[i - 1];
            const QPointF curr = coords[i];
            const double midX = (prev.x() + curr.x()) * 0.5;
            linePath.cubicTo(QPointF(midX, prev.y()), QPointF(midX, curr.y()), curr);
        }

        fillPath = linePath;
        fillPath.lineTo(coords.last().x(), height() - 2.0);
        fillPath.lineTo(coords.first().x(), height() - 2.0);
        fillPath.closeSubpath();

        QLinearGradient grad(0, padY, 0, height());
        QColor topC = color_;
        topC.setAlpha(76);
        QColor botC = color_;
        botC.setAlpha(0);
        grad.setColorAt(0.0, topC);
        grad.setColorAt(1.0, botC);
        p.fillPath(fillPath, grad);

        QColor glowC = color_;
        glowC.setAlpha(58);
        p.setPen(QPen(glowC, 5.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(linePath);

        p.setPen(QPen(color_, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(linePath);

        // Chấm sáng pulsing ở điểm cuối
        const double ringR = 3.2 + 2.4 * (0.5 + 0.5 * std::sin(pulsePhase_ * 1.5));
        QColor ringC = color_;
        ringC.setAlpha(80);
        p.setBrush(ringC);
        p.setPen(Qt::NoPen);
        p.drawEllipse(coords.last(), ringR, ringR);

        p.setBrush(color_);
        p.drawEllipse(coords.last(), 2.8, 2.8);
    }

private:
    QVector<double> points_;
    QColor color_;
    double pulsePhase_ = 0.0;
};

// ============================================================================
// 2. TrendChartWidget — Biểu đồ sóng dao động SOC động, Dual-Axis + Hover Crosshair
// ============================================================================
class TrendChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit TrendChartWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(215);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setMouseTracking(true);

        animTimer_ = new QTimer(this);
        connect(animTimer_, &QTimer::timeout, this, &TrendChartWidget::onAnimTick);
        animTimer_->start(33); // ~30 FPS mượt mà
    }

    void setSeries(const QStringList& labels,
                   const QVector<double>& validSeries,
                   const QVector<double>& suspiciousSeries) {
        labels_ = labels;
        targetValid_ = validSeries;
        targetSuspicious_ = suspiciousSeries;

        if (displayValid_.size() != targetValid_.size()) {
            displayValid_.fill(0.0, targetValid_.size());
        }
        if (displaySuspicious_.size() != targetSuspicious_.size()) {
            displaySuspicious_.fill(0.0, targetSuspicious_.size());
        }
        update();
    }

    void setLegendLabels(const QString& validLabel, const QString& suspiciousLabel) {
        validLabel_ = validLabel;
        suspiciousLabel_ = suspiciousLabel;
        update();
    }

    void setLivePulseEnabled(bool enabled) {
        livePulseEnabled_ = enabled;
        update();
    }

    bool isLivePulseEnabled() const { return livePulseEnabled_; }

    void setDualAxisEnabled(bool enabled) {
        dualAxis_ = enabled;
        update();
    }

protected:
    void mouseMoveEvent(QMouseEvent* event) override {
        mousePos_ = event->pos();
        hoverActive_ = true;
        update();
        QWidget::mouseMoveEvent(event);
    }

    void leaveEvent(QEvent* event) override {
        hoverActive_ = false;
        hoveredIndex_ = -1;
        update();
        QWidget::leaveEvent(event);
    }

    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const int leftPad = 46;
        const int rightPad = dualAxis_ ? 44 : 18;
        const int topPad = 26;
        const int bottomPad = 28;
        const QRectF area(leftPad, topPad, width() - leftPad - rightPad, height() - topPad - bottomPad);
        if (area.width() < 30 || area.height() < 30 || displayValid_.size() < 2) return;

        // Tính thang đo trục Y trái (Valid) và trục Y phải (Suspicious)
        auto computeNiceMax = [](const QVector<double>& vec, double minFloor) {
            double mx = minFloor;
            for (double v : vec) mx = std::max(mx, v);
            if (mx <= 10.0) return std::ceil(mx / 2.0) * 2.0;
            if (mx <= 50.0) return std::ceil(mx / 10.0) * 10.0;
            if (mx <= 200.0) return std::ceil(mx / 25.0) * 25.0;
            return std::ceil(mx / 100.0) * 100.0;
        };

        const double maxValid = computeNiceMax(targetValid_, 10.0);
        const double maxSusp = dualAxis_ ? computeNiceMax(targetSuspicious_, 6.0)
                                         : std::max(maxValid, computeNiceMax(targetSuspicious_, 10.0));
        const double effMaxValid = dualAxis_ ? maxValid : maxSusp;

        // Chú thích góc trên phải
        QFont legendFont("Segoe UI", 9, QFont::DemiBold);
        p.setFont(legendFont);
        const int legY = 12;
        p.setBrush(QColor(NeonTheme::NEON_EMERALD));
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(area.right() - 210, legY - 3), 4, 4);
        p.setPen(QColor(NeonTheme::TEXT_SECONDARY));
        p.drawText(QRectF(area.right() - 201, 2, 95, 18), Qt::AlignVCenter | Qt::AlignLeft, validLabel_);

        p.setBrush(QColor(NeonTheme::NEON_CRIMSON));
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(area.right() - 102, legY - 3), 4, 4);
        p.setPen(QColor(NeonTheme::TEXT_SECONDARY));
        p.drawText(QRectF(area.right() - 93, 2, 95, 18), Qt::AlignVCenter | Qt::AlignLeft, suspiciousLabel_);
        // Chú thích Live Pulse góc trên trái
        if (livePulseEnabled_) {
            const int pulseAlpha = 140 + static_cast<int>(100 * std::sin(wavePhase_ * 2.0));
            p.setBrush(QColor(0, 229, 255, pulseAlpha));
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(area.left() + 6, legY - 3), 3.5, 3.5);
            p.setPen(QColor(NeonTheme::NEON_CYAN));
            p.drawText(QRectF(area.left() + 14, 2, 120, 18), Qt::AlignVCenter | Qt::AlignLeft, "LIVE OSCILLATION");
        }

        // Lưới ngang & nhãn trục Y trái + phải
        QFont axisFont("JetBrains Mono", 8);
        p.setFont(axisFont);
        const int gridLines = 4;
        for (int i = 0; i <= gridLines; ++i) {
            const double ratio = static_cast<double>(i) / gridLines;
            const double y = area.bottom() - ratio * area.height();
            p.setPen(QPen(QColor(NeonTheme::BORDER_MUTED), 1.0, Qt::DashLine));
            p.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));

            p.setPen(QColor(NeonTheme::NEON_EMERALD));
            p.drawText(QRectF(0, y - 8, leftPad - 8, 16),
                       Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(static_cast<int>(std::round(ratio * effMaxValid))));

            if (dualAxis_) {
                p.setPen(QColor(NeonTheme::NEON_CRIMSON));
                p.drawText(QRectF(area.right() + 6, y - 8, rightPad - 8, 16),
                           Qt::AlignLeft | Qt::AlignVCenter,
                           QString::number(static_cast<int>(std::round(ratio * maxSusp))));
            }
        }

        // Nhãn trục X (giãn cách thông minh để không đè chữ khi có 24 điểm)
        const int n = displayValid_.size();
        const int labelStep = std::max(1, n / 7);
        for (int i = 0; i < n; ++i) {
            if (i % labelStep != 0 && i != n - 1) continue;
            const double x = area.left() + (area.width() * i) / (n - 1);
            if (i < labels_.size()) {
                p.setPen(QColor(NeonTheme::TEXT_MUTED));
                p.drawText(QRectF(x - 26, area.bottom() + 6, 52, 18), Qt::AlignCenter, labels_[i]);
            }
        }

        // Vẽ tia quét Radar dọc khi Live Pulse bật
        if (livePulseEnabled_) {
            const double scanX = area.left() + scanRatio_ * area.width();
            QLinearGradient scanGrad(scanX - 36, 0, scanX + 4, 0);
            scanGrad.setColorAt(0.0, QColor(0, 229, 255, 0));
            scanGrad.setColorAt(0.85, QColor(0, 229, 255, 22));
            scanGrad.setColorAt(1.0, QColor(0, 229, 255, 52));
            p.fillRect(QRectF(std::max(area.left(), scanX - 36), area.top(),
                              std::min(40.0, area.right() - std::max(area.left(), scanX - 36)),
                              area.height()), scanGrad);
        }

        auto buildPoints = [&](const QVector<double>& series, double yMax, double phaseShift) -> QVector<QPointF> {
            QVector<QPointF> pts;
            pts.reserve(series.size());
            for (int i = 0; i < series.size(); ++i) {
                const double x = area.left() + (area.width() * i) / (series.size() - 1);
                double norm = std::clamp(series[i] / std::max(1.0, yMax), 0.0, 1.0);
                // Dao động sóng nhẹ theo thời gian thực khi Live Pulse bật
                double oscPx = 0.0;
                if (livePulseEnabled_) {
                    oscPx = std::sin(wavePhase_ * 1.4 + i * 0.72 + phaseShift) * 2.6;
                }
                double y = std::clamp(area.bottom() - norm * area.height() + oscPx, area.top() + 2.0, area.bottom() - 2.0);
                pts.push_back(QPointF(x, y));
            }
            return pts;
        };

        const QVector<QPointF> validPts = buildPoints(displayValid_, effMaxValid, 0.0);
        const QVector<QPointF> suspPts = buildPoints(displaySuspicious_, maxSusp, 1.9);

        auto drawWave = [&](const QVector<QPointF>& pts, const QColor& color, int fillAlpha) {
            if (pts.size() < 2) return;
            QPainterPath path;
            path.moveTo(pts.first());
            for (int i = 1; i < pts.size(); ++i) {
                const double midX = (pts[i - 1].x() + pts[i].x()) * 0.5;
                path.cubicTo(QPointF(midX, pts[i - 1].y()), QPointF(midX, pts[i].y()), pts[i]);
            }

            QPainterPath fillPath = path;
            fillPath.lineTo(pts.last().x(), area.bottom());
            fillPath.lineTo(pts.first().x(), area.bottom());
            fillPath.closeSubpath();

            QLinearGradient grad(0, area.top(), 0, area.bottom());
            QColor cTop = color;
            cTop.setAlpha(fillAlpha);
            QColor cBot = color;
            cBot.setAlpha(0);
            grad.setColorAt(0.0, cTop);
            grad.setColorAt(1.0, cBot);
            p.fillPath(fillPath, grad);

            p.setBrush(Qt::NoBrush);
            QColor glow = color;
            glow.setAlpha(55);
            p.setPen(QPen(glow, 6.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(path);

            p.setPen(QPen(color, 2.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(path);

            // Chấm nút
            for (int i = 0; i < pts.size(); ++i) {
                const bool isLast = (i == pts.size() - 1);
                if (isLast && livePulseEnabled_) {
                    const double haloR = 5.5 + 3.5 * (0.5 + 0.5 * std::sin(wavePhase_ * 2.2));
                    QColor halo = color;
                    halo.setAlpha(70);
                    p.setBrush(halo);
                    p.setPen(Qt::NoPen);
                    p.drawEllipse(pts[i], haloR, haloR);
                }
                p.setBrush(isLast ? color : QColor(NeonTheme::BG_SURFACE));
                p.setPen(QPen(color, 2.0));
                p.drawEllipse(pts[i], isLast ? 3.8 : 2.8, isLast ? 3.8 : 2.8);
            }
        };

        drawWave(validPts, QColor(NeonTheme::NEON_EMERALD), 54);
        drawWave(suspPts, QColor(NeonTheme::NEON_CRIMSON), 46);

        // Interactive Hover Crosshair & Tooltip nổi
        hoveredIndex_ = -1;
        if (hoverActive_ && area.contains(mousePos_) && n >= 2) {
            double bestDist = 1e9;
            for (int i = 0; i < n; ++i) {
                const double d = std::abs(mousePos_.x() - validPts[i].x());
                if (d < bestDist) {
                    bestDist = d;
                    hoveredIndex_ = i;
                }
            }
            if (hoveredIndex_ >= 0 && hoveredIndex_ < n) {
                const double hx = validPts[hoveredIndex_].x();
                p.setPen(QPen(QColor(0, 229, 255, 160), 1.2, Qt::DashLine));
                p.drawLine(QPointF(hx, area.top()), QPointF(hx, area.bottom()));

                // Vòng sáng tại 2 điểm đang hover
                p.setBrush(QColor(NeonTheme::NEON_EMERALD));
                p.setPen(QPen(Qt::white, 1.5));
                p.drawEllipse(validPts[hoveredIndex_], 5.2, 5.2);

                p.setBrush(QColor(NeonTheme::NEON_CRIMSON));
                p.setPen(QPen(Qt::white, 1.5));
                p.drawEllipse(suspPts[hoveredIndex_], 5.2, 5.2);

                const double vVal = (hoveredIndex_ < targetValid_.size()) ? targetValid_[hoveredIndex_] : 0.0;
                const double sVal = (hoveredIndex_ < targetSuspicious_.size()) ? targetSuspicious_[hoveredIndex_] : 0.0;
                const double tot = std::max(1.0, vVal + sVal);
                const QString lbl = (hoveredIndex_ < labels_.size()) ? labels_[hoveredIndex_] : "";

                const double boxW = 166.0;
                const double boxH = 68.0;
                double boxX = hx + 12.0;
                if (boxX + boxW > area.right()) boxX = hx - boxW - 12.0;
                double boxY = std::clamp(mousePos_.y() - boxH * 0.5, area.top() + 4.0, area.bottom() - boxH - 4.0);
                const QRectF tipRect(boxX, boxY, boxW, boxH);

                p.setBrush(QColor(9, 16, 36, 236));
                p.setPen(QPen(QColor(NeonTheme::NEON_CYAN), 1.2));
                p.drawRoundedRect(tipRect, 8, 8);

                p.setFont(QFont("JetBrains Mono", 8, QFont::Bold));
                p.setPen(QColor(NeonTheme::NEON_CYAN));
                p.drawText(QRectF(boxX + 10, boxY + 6, boxW - 20, 16), Qt::AlignLeft | Qt::AlignVCenter,
                           QString("Window %1").arg(lbl));

                p.setFont(QFont("Segoe UI", 8, QFont::DemiBold));
                p.setPen(QColor(NeonTheme::NEON_EMERALD));
                p.drawText(QRectF(boxX + 10, boxY + 25, boxW - 20, 16), Qt::AlignLeft | Qt::AlignVCenter,
                           QString("● %1: %2").arg(validLabel_).arg(static_cast<int>(std::round(vVal))));

                p.setPen(QColor(NeonTheme::NEON_CRIMSON));
                p.drawText(QRectF(boxX + 10, boxY + 43, boxW - 20, 16), Qt::AlignLeft | Qt::AlignVCenter,
                           QString("● %1: %2 (%3%)").arg(suspiciousLabel_)
                               .arg(static_cast<int>(std::round(sVal)))
                               .arg(100.0 * sVal / tot, 0, 'f', 1));
            }
        }
    }

private slots:
    void onAnimTick() {
        bool needRepaint = livePulseEnabled_;
        const double ease = 0.22;

        for (int i = 0; i < displayValid_.size() && i < targetValid_.size(); ++i) {
            const double diff = targetValid_[i] - displayValid_[i];
            if (std::abs(diff) > 0.05) {
                displayValid_[i] += diff * ease;
                needRepaint = true;
            } else {
                displayValid_[i] = targetValid_[i];
            }
        }
        for (int i = 0; i < displaySuspicious_.size() && i < targetSuspicious_.size(); ++i) {
            const double diff = targetSuspicious_[i] - displaySuspicious_[i];
            if (std::abs(diff) > 0.05) {
                displaySuspicious_[i] += diff * ease;
                needRepaint = true;
            } else {
                displaySuspicious_[i] = targetSuspicious_[i];
            }
        }

        if (livePulseEnabled_) {
            wavePhase_ += 0.08;
            if (wavePhase_ > 628.318) wavePhase_ = 0.0;
            scanRatio_ += 0.0045;
            if (scanRatio_ > 1.0) scanRatio_ = 0.0;
        }
        if (needRepaint) update();
    }

private:
    QStringList labels_;
    QVector<double> targetValid_;
    QVector<double> targetSuspicious_;
    QVector<double> displayValid_;
    QVector<double> displaySuspicious_;
    QString validLabel_ = "Hợp lệ";
    QString suspiciousLabel_ = "Đáng ngờ";

    QTimer* animTimer_ = nullptr;
    bool livePulseEnabled_ = true;
    bool dualAxis_ = true;
    double wavePhase_ = 0.0;
    double scanRatio_ = 0.0;

    bool hoverActive_ = false;
    QPoint mousePos_;
    int hoveredIndex_ = -1;
};

// ============================================================================
// 3. DonutChartWidget — Biểu đồ tròn khuyết phân bố quyết định APPROVE/REVIEW/BLOCK
// ============================================================================
class DonutChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit DonutChartWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumSize(156, 156);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

        anim_ = new QVariantAnimation(this);
        anim_->setDuration(420);
        anim_->setEasingCurve(QEasingCurve::OutCubic);
        connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& val) {
            const double t = val.toDouble();
            dispApproved_ = startApproved_ + (approved_ - startApproved_) * t;
            dispReview_   = startReview_   + (review_   - startReview_)   * t;
            dispBlocked_  = startBlocked_  + (blocked_  - startBlocked_)  * t;
            update();
        });
    }

    void setCounts(int approved, int review, int blocked) {
        const int nextA = std::max(0, approved);
        const int nextR = std::max(0, review);
        const int nextB = std::max(0, blocked);
        if (nextA == approved_ && nextR == review_ && nextB == blocked_) return;

        startApproved_ = dispApproved_;
        startReview_   = dispReview_;
        startBlocked_  = dispBlocked_;
        approved_ = nextA;
        review_   = nextR;
        blocked_  = nextB;

        anim_->stop();
        anim_->setStartValue(0.0);
        anim_->setEndValue(1.0);
        anim_->start();
    }

    void setCenterSubLabel(const QString& label) {
        centerSubLabel_ = label;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const int side = std::min(width(), height());
        const double thickness = 16.0;
        const double pad = thickness * 0.8 + 4.0;
        const QRectF rect((width() - side) * 0.5 + pad,
                          (height() - side) * 0.5 + pad,
                          side - 2.0 * pad,
                          side - 2.0 * pad);

        p.setPen(QPen(QColor(NeonTheme::BORDER_MUTED), thickness, Qt::SolidLine, Qt::FlatCap));
        p.drawArc(rect, 0, 360 * 16);

        const double total = dispApproved_ + dispReview_ + dispBlocked_;
        if (total > 0.5) {
            struct Seg { double val; QColor color; };
            const QVector<Seg> segs = {
                {dispApproved_, QColor(NeonTheme::NEON_EMERALD)},
                {dispReview_,   QColor(NeonTheme::NEON_AMBER)},
                {dispBlocked_,  QColor(NeonTheme::NEON_CRIMSON)}
            };

            double startDeg = 90.0;
            const double gapDeg = 2.5;
            for (const auto& s : segs) {
                if (s.val <= 0.05) continue;
                double sweep = 360.0 * (s.val / total);
                double drawSweep = std::max(2.0, sweep - gapDeg);

                QColor glow = s.color;
                glow.setAlpha(42);
                p.setPen(QPen(glow, thickness + 5.0, Qt::SolidLine, Qt::FlatCap));
                p.drawArc(rect, static_cast<int>(startDeg * 16), static_cast<int>(-drawSweep * 16));

                p.setPen(QPen(s.color, thickness, Qt::SolidLine, Qt::FlatCap));
                p.drawArc(rect, static_cast<int>(startDeg * 16), static_cast<int>(-drawSweep * 16));

                startDeg -= sweep;
            }
        }

        p.setPen(QColor(NeonTheme::TEXT_PRIMARY));
        p.setFont(QFont("JetBrains Mono", 15, QFont::Bold));
        p.drawText(rect.adjusted(0, -10, 0, 0), Qt::AlignCenter,
                   QString::number(static_cast<int>(std::round(total))));

        p.setPen(QColor(NeonTheme::TEXT_SECONDARY));
        p.setFont(QFont("Segoe UI", 8, QFont::DemiBold));
        p.drawText(rect.adjusted(0, 26, 0, 0), Qt::AlignCenter, centerSubLabel_);
    }

private:
    int approved_ = 0;
    int review_ = 0;
    int blocked_ = 0;
    double dispApproved_ = 0.0;
    double dispReview_ = 0.0;
    double dispBlocked_ = 0.0;
    double startApproved_ = 0.0;
    double startReview_ = 0.0;
    double startBlocked_ = 0.0;
    QVariantAnimation* anim_ = nullptr;
    QString centerSubLabel_ = "TOTAL";
};

// ============================================================================
// 4. NeonToggleSwitch — Công tắc bật/tắt 4 luật gian lận ở Right Panel
// ============================================================================
class NeonToggleSwitch : public QAbstractButton {
    Q_OBJECT
public:
    explicit NeonToggleSwitch(bool checked = true, QWidget* parent = nullptr)
        : QAbstractButton(parent) {
        setCheckable(true);
        setChecked(checked);
        setFixedSize(42, 22);
        setCursor(Qt::PointingHandCursor);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const QRectF track(1.5, 1.5, width() - 3.0, height() - 3.0);
        const double radius = track.height() * 0.5;

        if (isChecked()) {
            p.setBrush(QColor(0, 229, 255, 45));
            p.setPen(QPen(QColor(NeonTheme::NEON_CYAN), 1.4));
        } else {
            p.setBrush(QColor(NeonTheme::BG_INPUT));
            p.setPen(QPen(QColor(NeonTheme::BORDER_SUBTLE), 1.4));
        }
        p.drawRoundedRect(track, radius, radius);

        const double knobD = height() - 8.0;
        const double knobX = isChecked() ? (width() - knobD - 4.0) : 4.0;
        const QRectF knob(knobX, 4.0, knobD, knobD);

        if (isChecked()) {
            p.setBrush(QColor(NeonTheme::NEON_CYAN));
            p.setPen(Qt::NoPen);
        } else {
            p.setBrush(QColor(NeonTheme::TEXT_MUTED));
            p.setPen(Qt::NoPen);
        }
        p.drawEllipse(knob);
    }
};

// ============================================================================
// 5. RiskGaugeWidget — Đồng hồ bán nguyệt Neon (0 - 100) cho RiskScore / ML Prob
// ============================================================================
class RiskGaugeWidget : public QWidget {
    Q_OBJECT
public:
    explicit RiskGaugeWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumSize(180, 118);
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

        anim_ = new QVariantAnimation(this);
        anim_->setDuration(360);
        anim_->setEasingCurve(QEasingCurve::OutCubic);
        connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& val) {
            displayScore_ = val.toDouble();
            update();
        });
    }

    void setScore(double score, const QString& badgeText = QString()) {
        const double clamped = std::clamp(score, 0.0, 100.0);
        if (!badgeText.isEmpty()) {
            badgeText_ = badgeText;
        } else if (clamped >= 80.0) {
            badgeText_ = "BLOCK";
        } else if (clamped >= 60.0) {
            badgeText_ = "REVIEW";
        } else if (clamped >= 40.0) {
            badgeText_ = "CHALLENGE";
        } else {
            badgeText_ = "APPROVE";
        }

        if (std::abs(clamped - targetScore_) < 0.05) {
            targetScore_ = clamped;
            displayScore_ = clamped;
            update();
            return;
        }
        anim_->stop();
        anim_->setStartValue(displayScore_);
        anim_->setEndValue(clamped);
        targetScore_ = clamped;
        anim_->start();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const double thickness = 12.0;
        const double availW = width() - 28.0;
        const double availH = (height() - 28.0) * 2.0;
        const double d = std::max(60.0, std::min(availW, availH));
        const QRectF arcRect((width() - d) * 0.5, 10.0, d, d);

        p.setPen(QPen(QColor(NeonTheme::BORDER_MUTED), thickness, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arcRect, 180 * 16, -180 * 16);

        QColor activeColor(NeonTheme::NEON_EMERALD);
        if (displayScore_ >= 80.0) activeColor = QColor(NeonTheme::NEON_CRIMSON);
        else if (displayScore_ >= 60.0) activeColor = QColor(NeonTheme::NEON_AMBER);
        else if (displayScore_ >= 40.0) activeColor = QColor(NeonTheme::NEON_CYAN);

        const double spanDeg = 180.0 * (std::clamp(displayScore_, 0.0, 100.0) / 100.0);
        if (spanDeg > 0.5) {
            QColor glow = activeColor;
            glow.setAlpha(48);
            p.setPen(QPen(glow, thickness + 6.0, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(arcRect, 180 * 16, static_cast<int>(-spanDeg * 16));

            p.setPen(QPen(activeColor, thickness, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(arcRect, 180 * 16, static_cast<int>(-spanDeg * 16));
        }

        const QRectF textRect(arcRect.left(), arcRect.top() + d * 0.16, d, d * 0.34);
        p.setPen(activeColor);
        p.setFont(QFont("JetBrains Mono", 16, QFont::Bold));
        p.drawText(textRect, Qt::AlignCenter, QString::number(displayScore_, 'f', 1));

        p.setPen(QColor(NeonTheme::TEXT_SECONDARY));
        p.setFont(QFont("Segoe UI", 8, QFont::Bold));
        p.drawText(QRectF(0, height() - 22, width(), 18), Qt::AlignCenter, badgeText_);
    }

private:
    double targetScore_ = 0.0;
    double displayScore_ = 0.0;
    QString badgeText_ = "APPROVE";
    QVariantAnimation* anim_ = nullptr;
};

// ============================================================================
// 6. NeonScoreBar — Thanh tiến độ phát sáng cho Rule / ML / Profile Score
// ============================================================================
class NeonScoreBar : public QWidget {
    Q_OBJECT
public:
    explicit NeonScoreBar(const QString& title, const QColor& color, QWidget* parent = nullptr)
        : QWidget(parent), title_(title), color_(color) {
        setFixedHeight(32);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        anim_ = new QVariantAnimation(this);
        anim_->setDuration(320);
        anim_->setEasingCurve(QEasingCurve::OutCubic);
        connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& val) {
            dispVal_ = val.toDouble();
            update();
        });
    }

    void setTitle(const QString& title) {
        title_ = title;
        update();
    }

    void setValue(double value) {
        const double clamped = std::clamp(value, 0.0, 100.0);
        anim_->stop();
        anim_->setStartValue(dispVal_);
        anim_->setEndValue(clamped);
        anim_->start();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        p.setFont(QFont("Segoe UI", 8, QFont::DemiBold));
        p.setPen(QColor(NeonTheme::TEXT_SECONDARY));
        p.drawText(QRectF(0, 0, width() - 56, 16), Qt::AlignLeft | Qt::AlignVCenter, title_);

        p.setFont(QFont("JetBrains Mono", 8, QFont::Bold));
        p.setPen(color_);
        p.drawText(QRectF(width() - 56, 0, 56, 16), Qt::AlignRight | Qt::AlignVCenter,
                   QString("%1 / 100").arg(dispVal_, 0, 'f', 1));

        const QRectF track(0, 20, width(), 8);
        p.setBrush(QColor(NeonTheme::BG_INPUT));
        p.setPen(QPen(QColor(NeonTheme::BORDER_MUTED), 1.0));
        p.drawRoundedRect(track, 4, 4);

        const double fillW = std::max(0.0, track.width() * (dispVal_ / 100.0));
        if (fillW > 2.0) {
            QLinearGradient grad(0, 0, fillW, 0);
            QColor cStart = color_;
            cStart.setAlpha(180);
            grad.setColorAt(0.0, cStart);
            grad.setColorAt(1.0, color_);
            p.setBrush(grad);
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(QRectF(0, 20, fillW, 8), 4, 4);
        }
    }

private:
    QString title_;
    QColor color_;
    double dispVal_ = 0.0;
    QVariantAnimation* anim_ = nullptr;
};

#endif // EPFD_UI_CUSTOMWIDGETS_H
