#ifndef EPFD_UI_CUSTOMWIDGETS_H
#define EPFD_UI_CUSTOMWIDGETS_H

#include "ui/NeonTheme.h"

#include <QAbstractButton>
#include <QColor>
#include <QEasingCurve>
#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QVariantAnimation>
#include <QVector>
#include <QWidget>
#include <algorithm>
#include <cmath>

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

        const double padX = 4.0;
        const double padY = 5.0;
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
            double y = padY + h * (1.0 - norm);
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
        topC.setAlpha(72);
        QColor botC = color_;
        botC.setAlpha(0);
        grad.setColorAt(0.0, topC);
        grad.setColorAt(1.0, botC);
        p.fillPath(fillPath, grad);

        // Lớp Neon Outer Glow
        QColor glowC = color_;
        glowC.setAlpha(55);
        p.setPen(QPen(glowC, 5.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(linePath);

        // Đường nét chính sắc nét
        p.setPen(QPen(color_, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(linePath);

        // Chấm sáng ở điểm cuối
        p.setBrush(color_);
        p.setPen(Qt::NoPen);
        p.drawEllipse(coords.last(), 2.8, 2.8);
    }

private:
    QVector<double> points_;
    QColor color_;
};

// ============================================================================
// 2. TrendChartWidget — Biểu đồ 2 chuỗi (Hợp lệ vs Đáng ngờ) vẽ bằng QPainter
// ============================================================================
class TrendChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit TrendChartWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(190);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        anim_ = new QVariantAnimation(this);
        anim_->setDuration(420);
        anim_->setEasingCurve(QEasingCurve::OutCubic);
        connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& val) {
            const double t = val.toDouble();
            auto lerpSeries = [t](const QVector<double>& from, const QVector<double>& to) -> QVector<double> {
                if (from.size() != to.size()) return to;
                QVector<double> out(to.size());
                for (int i = 0; i < to.size(); ++i) {
                    out[i] = from[i] + (to[i] - from[i]) * t;
                }
                return out;
            };
            valid_ = lerpSeries(startValid_, targetValid_);
            suspicious_ = lerpSeries(startSuspicious_, targetSuspicious_);
            update();
        });
    }

    void setSeries(const QStringList& labels,
                   const QVector<double>& validSeries,
                   const QVector<double>& suspiciousSeries) {
        labels_ = labels;
        if (valid_.size() != validSeries.size() || suspicious_.size() != suspiciousSeries.size()) {
            valid_ = validSeries;
            suspicious_ = suspiciousSeries;
            targetValid_ = validSeries;
            targetSuspicious_ = suspiciousSeries;
            update();
            return;
        }
        if (valid_ == validSeries && suspicious_ == suspiciousSeries) {
            return;
        }
        anim_->stop();
        startValid_ = valid_;
        startSuspicious_ = suspicious_;
        targetValid_ = validSeries;
        targetSuspicious_ = suspiciousSeries;
        anim_->setStartValue(0.0);
        anim_->setEndValue(1.0);
        anim_->start();
    }

    void setLegendLabels(const QString& validLabel, const QString& suspiciousLabel) {
        validLabel_ = validLabel;
        suspiciousLabel_ = suspiciousLabel;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const int leftPad = 42;
        const int rightPad = 16;
        const int topPad = 24;
        const int bottomPad = 28;
        const QRectF area(leftPad, topPad, width() - leftPad - rightPad, height() - topPad - bottomPad);
        if (area.width() < 20 || area.height() < 20 || valid_.size() < 2) return;

        // Tính max giá trị
        double maxVal = 10.0;
        for (double v : valid_) maxVal = std::max(maxVal, v);
        for (double v : suspicious_) maxVal = std::max(maxVal, v);
        maxVal = std::ceil(maxVal / 100.0) * 100.0;
        if (maxVal < 10.0) maxVal = 10.0;

        // Vẽ chú thích nhỏ góc trên phải
        QFont legendFont("Segoe UI", 9, QFont::DemiBold);
        p.setFont(legendFont);
        const int legY = 12;
        p.setBrush(QColor(NeonTheme::NEON_EMERALD));
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(area.right() - 185, legY - 3), 4, 4);
        p.setPen(QColor(NeonTheme::TEXT_SECONDARY));
        p.drawText(QRectF(area.right() - 176, 2, 80, 18), Qt::AlignVCenter | Qt::AlignLeft, validLabel_);

        p.setBrush(QColor(NeonTheme::NEON_CRIMSON));
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(area.right() - 92, legY - 3), 4, 4);
        p.setPen(QColor(NeonTheme::TEXT_SECONDARY));
        p.drawText(QRectF(area.right() - 83, 2, 85, 18), Qt::AlignVCenter | Qt::AlignLeft, suspiciousLabel_);

        // Lưới ngang nét đứt & trục Y
        QFont axisFont("JetBrains Mono", 8);
        p.setFont(axisFont);
        const int gridLines = 4;
        for (int i = 0; i <= gridLines; ++i) {
            double ratio = static_cast<double>(i) / gridLines;
            double y = area.bottom() - ratio * area.height();
            p.setPen(QPen(QColor(NeonTheme::BORDER_MUTED), 1.0, Qt::DashLine));
            p.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));

            p.setPen(QColor(NeonTheme::TEXT_MUTED));
            int val = static_cast<int>(std::round(ratio * maxVal));
            p.drawText(QRectF(0, y - 8, leftPad - 8, 16), Qt::AlignRight | Qt::AlignVCenter, QString::number(val));
        }

        // Nhãn trục X
        const int n = valid_.size();
        for (int i = 0; i < n; ++i) {
            double x = area.left() + (area.width() * i) / (n - 1);
            if (i < labels_.size()) {
                p.setPen(QColor(NeonTheme::TEXT_MUTED));
                p.drawText(QRectF(x - 24, area.bottom() + 6, 48, 18), Qt::AlignCenter, labels_[i]);
            }
        }

        auto drawSeries = [&](const QVector<double>& series, const QColor& color) {
            if (series.size() < 2) return;
            QVector<QPointF> pts;
            pts.reserve(series.size());
            for (int i = 0; i < series.size(); ++i) {
                double x = area.left() + (area.width() * i) / (series.size() - 1);
                double clampedVal = std::max(0.0, series[i]);
                double y = area.bottom() - (clampedVal / maxVal) * area.height();
                pts.push_back(QPointF(x, y));
            }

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
            cTop.setAlpha(46);
            QColor cBot = color;
            cBot.setAlpha(0);
            grad.setColorAt(0.0, cTop);
            grad.setColorAt(1.0, cBot);
            p.fillPath(fillPath, grad);

            p.setBrush(Qt::NoBrush);
            QColor glow = color;
            glow.setAlpha(48);
            p.setPen(QPen(glow, 6.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(path);

            p.setPen(QPen(color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(path);

            // Chấm dữ liệu
            for (const auto& pt : pts) {
                p.setBrush(QColor(NeonTheme::BG_SURFACE));
                p.setPen(QPen(color, 2.0));
                p.drawEllipse(pt, 3.3, 3.3);
            }
        };

        drawSeries(valid_, QColor(NeonTheme::NEON_EMERALD));
        drawSeries(suspicious_, QColor(NeonTheme::NEON_CRIMSON));
    }

private:
    QStringList labels_;
    QVector<double> valid_;
    QVector<double> suspicious_;
    QVector<double> startValid_;
    QVector<double> startSuspicious_;
    QVector<double> targetValid_;
    QVector<double> targetSuspicious_;
    QVariantAnimation* anim_ = nullptr;
    QString validLabel_ = "Hợp lệ";
    QString suspiciousLabel_ = "Đáng ngờ";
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
    }

    void setCounts(int approved, int review, int blocked) {
        approved_ = std::max(0, approved);
        review_   = std::max(0, review);
        blocked_  = std::max(0, blocked);
        update();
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

        // Vòng nền tĩnh
        p.setPen(QPen(QColor(NeonTheme::BORDER_MUTED), thickness, Qt::SolidLine, Qt::FlatCap));
        p.drawArc(rect, 0, 360 * 16);

        const int total = approved_ + review_ + blocked_;
        if (total > 0) {
            struct Seg { int val; QColor color; };
            const QVector<Seg> segs = {
                {approved_, QColor(NeonTheme::NEON_EMERALD)},
                {review_,   QColor(NeonTheme::NEON_AMBER)},
                {blocked_,  QColor(NeonTheme::NEON_CRIMSON)}
            };

            double startDeg = 90.0;
            const double gapDeg = 2.5;
            for (const auto& s : segs) {
                if (s.val <= 0) continue;
                double sweep = 360.0 * (static_cast<double>(s.val) / total);
                double drawSweep = std::max(2.0, sweep - gapDeg);

                // Glow nhẹ
                QColor glow = s.color;
                glow.setAlpha(42);
                p.setPen(QPen(glow, thickness + 5.0, Qt::SolidLine, Qt::FlatCap));
                p.drawArc(rect, static_cast<int>(startDeg * 16), static_cast<int>(-drawSweep * 16));

                // Cung chính
                p.setPen(QPen(s.color, thickness, Qt::SolidLine, Qt::FlatCap));
                p.drawArc(rect, static_cast<int>(startDeg * 16), static_cast<int>(-drawSweep * 16));

                startDeg -= sweep;
            }
        }

        // Nhãn tổng số chính giữa
        p.setPen(QColor(NeonTheme::TEXT_PRIMARY));
        p.setFont(QFont("JetBrains Mono", 15, QFont::Bold));
        p.drawText(rect.adjusted(0, -10, 0, 0), Qt::AlignCenter, QString::number(total));

        p.setPen(QColor(NeonTheme::TEXT_SECONDARY));
        p.setFont(QFont("Segoe UI", 8, QFont::DemiBold));
        p.drawText(rect.adjusted(0, 26, 0, 0), Qt::AlignCenter, centerSubLabel_);
    }

private:
    int approved_ = 4612;
    int review_ = 276;
    int blocked_ = 112;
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

#endif // EPFD_UI_CUSTOMWIDGETS_H
