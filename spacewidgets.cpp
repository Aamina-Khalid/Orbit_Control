// spacewidgets.cpp - painting code for the custom widgets (light theme).
#include "spacewidgets.h"

#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QTimer>
#include <QtMath>

using namespace Theme;

namespace {
QFont uiFont(qreal pt, bool bold = false) {
    QFont f;
    f.setPointSizeF(pt);
    f.setBold(bold);
    return f;
}

void drawGlow(QPainter& p, const QPointF& c, qreal radius, const QColor& color, int alpha) {
    QRadialGradient g(c, radius);
    g.setColorAt(0.0, tint(color, alpha));
    g.setColorAt(1.0, tint(color, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawEllipse(c, radius, radius);
}

void drawPill(QPainter& p, const QPointF& center, const QString& text, const QColor& fill,
              const QColor& border, const QColor& fg, qreal pt) {
    p.setFont(uiFont(pt, true));
    QFontMetrics fm(p.font());
    qreal w = fm.horizontalAdvance(text) + 14, h = fm.height() + 4;
    QRectF r(center.x() - w / 2, center.y() - h / 2, w, h);
    p.setPen(border.alpha() == 0 ? Qt::NoPen : QPen(border, 1));
    p.setBrush(fill);
    p.drawRoundedRect(r, h / 2, h / 2);
    p.setPen(fg);
    p.drawText(r, Qt::AlignCenter, text);
}

QPointF quadPoint(const QPointF& a, const QPointF& c, const QPointF& b, qreal t) {
    return (1 - t) * (1 - t) * a + 2 * (1 - t) * t * c + t * t * b;
}

void drawArrowHead(QPainter& p, const QPointF& tip, const QPointF& from, const QColor& col) {
    QPointF d = tip - from;
    qreal len = std::sqrt(d.x() * d.x() + d.y() * d.y());
    if (len < 0.001) return;
    d /= len;
    QPointF n(-d.y(), d.x());
    QPolygonF head;
    head << tip << tip - d * 9 + n * 4.5 << tip - d * 9 - n * 4.5;
    p.setPen(Qt::NoPen);
    p.setBrush(col);
    p.drawPolygon(head);
}

QString initialsOf(const QString& name) {
    QString out;
    const QStringList parts = name.split(' ', Qt::SkipEmptyParts);
    for (const QString& part : parts) {
        out += part.at(0).toUpper();
        if (out.size() == 2) break;
    }
    return out.isEmpty() ? QString("—") : out;
}

void drawAvatar(QPainter& p, const QPointF& c, qreal r, const QString& name, bool filled, const QColor& ring) {
    if (filled) {
        QLinearGradient g(c - QPointF(r, r), c + QPointF(r, r));
        g.setColorAt(0, QColor("#3b82f6"));
        g.setColorAt(1, QColor("#6366f1"));
        p.setBrush(g);
        p.setPen(QPen(Qt::white, 2.5));
    } else {
        p.setBrush(Qt::white);
        p.setPen(QPen(ring, 2));
    }
    p.drawEllipse(c, r, r);
    p.setPen(filled ? Qt::white : ring.darker(110));
    p.setFont(uiFont(r / 2.3, true));
    p.drawText(QRectF(c.x() - r, c.y() - r, 2 * r, 2 * r), Qt::AlignCenter, initialsOf(name));
}
} // namespace

// ------------------------------------------------------------------ LogoWidget

LogoWidget::LogoWidget(QWidget* parent) : QWidget(parent) { setFixedSize(40, 40); }

void LogoWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QRectF r(2, 2, 36, 36);
    QLinearGradient g(r.topLeft(), r.bottomRight());
    g.setColorAt(0, QColor("#1d4ed8"));
    g.setColorAt(1, QColor("#38bdf8"));
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawRoundedRect(r, 11, 11);
    QPointF c(20, 20);
    p.setBrush(Qt::white);
    p.drawEllipse(c, 6.5, 6.5);
    p.save();
    p.translate(c);
    p.rotate(-25);
    p.setPen(QPen(QColor(255, 255, 255, 220), 1.8));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(0, 0), 13, 4.8);
    p.restore();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#bae6fd"));
    p.drawEllipse(QPointF(30.5, 12), 2.2, 2.2);
}

// ------------------------------------------------------------------ StatCard

StatCard::StatCard(const QString& t, Ui::Glyph g, const QColor& a, QWidget* parent)
    : QWidget(parent), title(t), glyph(g), accent(a) {
    setMinimumHeight(158);
    setMinimumWidth(180);
}

void StatCard::setValue(const QString& v, const QString& c, int prog) {
    value = v;
    caption = c;
    progress = prog;
    update();
}

void StatCard::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF in = Ui::paintCardShape(p, rect(), false);
    const qreal pad = 24;
    QRectF tile(in.right() - pad - 42, in.top() + pad - 4, 42, 42);
    p.setPen(Qt::NoPen);
    p.setBrush(tint(accent, 26));
    p.drawRoundedRect(tile, 12, 12);
    p.drawPixmap(QPointF(tile.left() + 10, tile.top() + 10), Ui::glyph(glyph, accent, 22));

    p.setFont(uiFont(9.5, true));
    p.setPen(Muted);
    p.drawText(QRectF(in.left() + pad, in.top() + pad - 2, in.width() - 2 * pad - 50, 20), Qt::AlignLeft | Qt::AlignVCenter, title);
    p.setFont(uiFont(25, true));
    p.setPen(Ink);
    p.drawText(QRectF(in.left() + pad, in.top() + pad + 22, in.width() - 2 * pad, 44), Qt::AlignLeft | Qt::AlignVCenter, value);
    p.setFont(uiFont(9));
    p.setPen(Muted);
    p.drawText(QRectF(in.left() + pad, in.top() + pad + 68, in.width() - 2 * pad, 18), Qt::AlignLeft | Qt::AlignVCenter,
               QFontMetrics(p.font()).elidedText(caption, Qt::ElideRight, int(in.width() - 2 * pad)));
    if (progress >= 0) {
        QRectF track(in.left() + pad, in.top() + pad + 94, in.width() - 2 * pad, 6);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#eef2f7"));
        p.drawRoundedRect(track, 3, 3);
        QRectF fill = track;
        fill.setWidth(track.width() * qBound(0, progress, 100) / 100.0);
        p.setBrush(accent);
        if (fill.width() > 0) p.drawRoundedRect(fill, 3, 3);
    }
}

// ------------------------------------------------------------------ OrbitView

OrbitView::OrbitView(QWidget* parent) : QWidget(parent) {
    setMinimumSize(420, 300);
    QRandomGenerator rng(1957);
    for (QPointF& s : stars) s = QPointF(rng.bounded(1.0), rng.bounded(1.0));
    clock.start();
    auto* t = new QTimer(this);
    connect(t, &QTimer::timeout, this, qOverload<>(&QWidget::update));
    t->start(33);
}

void OrbitView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const double t = clock.elapsed() / 1000.0;
    const qreal w = width(), h = height();

    for (int i = 0; i < 70; ++i) {                     // faint twinkling stars
        double a = 0.25 + 0.25 * std::sin(t * (0.6 + (i % 5) * 0.3) + i);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, int(255 * a)));
        p.drawEllipse(QPointF(stars[i].x() * w, stars[i].y() * h), i % 9 == 0 ? 1.4 : 0.8, i % 9 == 0 ? 1.4 : 0.8);
    }

    const QPointF c(w / 2, h / 2);
    const qreal tilt = qBound<qreal>(0.34, (h / 2 - 34) / (w / 2 - 70), 0.6);
    const qreal maxRx = qMin(w / 2 - 70, (h / 2 - 34) / tilt);
    const qreal factor[5] = {0.30, 0.42, 0.57, 0.74, 0.96};
    const qreal speed[5] = {0.38, 0.30, 0.17, 0.08, 0.035};
    const char* names[5] = {"LEO", "SSO", "MEO", "GEO", "Lunar"};
    const qreal earthR = qMax<qreal>(24, qMin(maxRx * 0.30 * tilt * 0.95, maxRx * 0.17));
    const QColor dot[3] = {QColor("#4ade80"), QColor("#fcd34d"), QColor("#cbd5e1")};

    int count[5] = {0, 0, 0, 0, 0};
    int total = 0;
    if (source) source([&](const QString&, int o, int) { if (o >= 0 && o < 5) { ++count[o]; ++total; } });

    const double moonAngle = -0.5 + t * 0.02;
    const QPointF moon(c.x() + maxRx * factor[4] * std::cos(moonAngle), c.y() + maxRx * factor[4] * tilt * std::sin(moonAngle));
    auto ringRect = [&](int i) {
        qreal rx = maxRx * factor[i], ry = rx * tilt;
        return QRectF(c.x() - rx, c.y() - ry, rx * 2, ry * 2);
    };
    auto drawRingHalf = [&](int i, bool back) {
        QPen pen(QColor(255, 255, 255, back ? 55 : 110), 1.2, Qt::CustomDashLine);
        pen.setDashPattern({3, 5});
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawArc(ringRect(i), back ? 0 : 180 * 16, 180 * 16);
    };
    auto drawSat = [&](const QPointF& pos, const QString& id, int status, bool back) {
        QColor col = dot[qBound(0, status, 2)];
        if (status != 2) drawGlow(p, pos, 14, col, back ? 70 : 140);
        p.setPen(QPen(QColor(255, 255, 255, back ? 120 : 230), 1.4));
        p.setBrush(tint(col, back ? 150 : 255));
        p.drawEllipse(pos, 4.4, 4.4);
        p.setFont(uiFont(7.8, true));
        p.setPen(QColor(15, 23, 42, 90));
        p.drawText(pos + QPointF(9, -5), id);
        p.setPen(QColor(255, 255, 255, back ? 160 : 245));
        p.drawText(pos + QPointF(8, -6), id);
    };
    auto forEachPlaced = [&](const std::function<void(const QPointF&, const QString&, int, bool)>& fn) {
        int seen[5] = {0, 0, 0, 0, 0};
        if (!source) return;
        source([&](const QString& id, int orbit, int status) {
            if (orbit < 0 || orbit > 4) return;
            int k = seen[orbit]++;
            double spread = 2 * M_PI * k / qMax(1, count[orbit]);
            if (orbit == 4) {                              // lunar satellites circle the Moon
                double a = t * 0.9 + spread;
                fn(QPointF(moon.x() + 22 * std::cos(a), moon.y() + 12 * std::sin(a)), id, status, std::sin(a) < 0);
                return;
            }
            double a = t * speed[orbit] + spread + orbit * 0.9;
            qreal rx = maxRx * factor[orbit], ry = rx * tilt;
            fn(QPointF(c.x() + rx * std::cos(a), c.y() + ry * std::sin(a)), id, status, std::sin(a) < 0);
        });
    };

    for (int i = 0; i < 5; ++i) drawRingHalf(i, true);
    forEachPlaced([&](const QPointF& pos, const QString& id, int st, bool back) { if (back) drawSat(pos, id, st, true); });

    // Earth
    drawGlow(p, c, earthR * 2.2, QColor("#bfdbfe"), 70);
    QRadialGradient eg(c - QPointF(earthR * 0.35, earthR * 0.4), earthR * 1.35);
    eg.setColorAt(0.0, QColor("#93c5fd"));
    eg.setColorAt(0.5, QColor("#2563eb"));
    eg.setColorAt(1.0, QColor("#172554"));
    p.setPen(Qt::NoPen);
    p.setBrush(eg);
    p.drawEllipse(c, earthR, earthR);
    p.save();
    QPainterPath clip;
    clip.addEllipse(c, earthR, earthR);
    p.setClipPath(clip);
    p.setBrush(QColor(74, 222, 128, 110));
    double drift = std::fmod(t * 6.0, earthR * 4);
    for (int k = 0; k < 2; ++k) {
        qreal off = -earthR * 2 + drift + k * earthR * 2;
        p.drawEllipse(QPointF(c.x() + off - earthR * 0.3, c.y() - earthR * 0.35), earthR * 0.45, earthR * 0.28);
        p.drawEllipse(QPointF(c.x() + off + earthR * 0.25, c.y() + earthR * 0.25), earthR * 0.30, earthR * 0.42);
        p.drawEllipse(QPointF(c.x() + off - earthR * 0.65, c.y() + earthR * 0.45), earthR * 0.22, earthR * 0.16);
    }
    QLinearGradient night(c.x() - earthR, 0, c.x() + earthR, 0);
    night.setColorAt(0.4, QColor(2, 6, 23, 0));
    night.setColorAt(1.0, QColor(2, 6, 23, 150));
    p.fillRect(QRectF(c.x() - earthR, c.y() - earthR, earthR * 2, earthR * 2), night);
    p.restore();
    p.setPen(QPen(QColor(255, 255, 255, 170), 1.4));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(c, earthR, earthR);

    for (int i = 0; i < 5; ++i) drawRingHalf(i, false);

    drawGlow(p, moon, 16, Qt::white, 70);
    QRadialGradient mg(moon - QPointF(2, 2), 8);
    mg.setColorAt(0, QColor("#f8fafc"));
    mg.setColorAt(1, QColor("#94a3b8"));
    p.setPen(Qt::NoPen);
    p.setBrush(mg);
    p.drawEllipse(moon, 6.5, 6.5);

    forEachPlaced([&](const QPointF& pos, const QString& id, int st, bool back) { if (!back) drawSat(pos, id, st, false); });

    for (int i = 0; i < 5; ++i)
        drawPill(p, QPointF(c.x() + maxRx * factor[i] + (i == 4 ? 24 : 18), c.y()), names[i],
                 QColor(255, 255, 255, 34), QColor(255, 255, 255, 60), QColor(255, 255, 255, 235), 7);

    // legend
    p.setFont(uiFont(8.5, true));
    qreal lx = 2, ly = h - 8;
    const char* st[3] = {"Active", "Standby", "Decommissioned"};
    for (int i = 0; i < 3; ++i) {
        p.setPen(Qt::NoPen);
        p.setBrush(dot[i]);
        p.drawEllipse(QPointF(lx + 5, ly - 5), 4.5, 4.5);
        p.setPen(QColor(255, 255, 255, 220));
        p.drawText(QPointF(lx + 15, ly), st[i]);
        lx += 32 + QFontMetrics(p.font()).horizontalAdvance(st[i]);
    }
    p.setPen(QColor(255, 255, 255, 170));
    p.drawText(QRectF(0, h - 22, w - 2, 20), Qt::AlignRight | Qt::AlignVCenter,
               total == 0 ? QString("No satellites tracked") : QString("Tracking %1 satellites").arg(total));
}

// ------------------------------------------------------------------ BarChart

BarChart::BarChart(QWidget* parent) : QWidget(parent) { setMinimumHeight(110); }

void BarChart::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    int rows = 0, maxV = 0;
    if (source) source([&](const QString&, int v, const QColor&) { ++rows; if (v > maxV) maxV = v; });
    if (rows == 0) return;
    const qreal labelW = 108, valueW = 30;
    const qreal rowH = qMin<qreal>(34, height() / qreal(rows));
    qreal y = 0;
    QFont f = uiFont(9.2);
    source([&](const QString& label, int v, const QColor& col) {
        qreal cy = y + rowH / 2;
        p.setFont(f);
        p.setPen(Text);
        p.drawText(QRectF(0, y, labelW - 8, rowH), Qt::AlignLeft | Qt::AlignVCenter,
                   QFontMetrics(f).elidedText(label, Qt::ElideRight, int(labelW - 10)));
        QRectF track(labelW, cy - 4, width() - labelW - valueW, 8);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#eef2f7"));
        p.drawRoundedRect(track, 4, 4);
        if (v > 0 && maxV > 0) {
            QRectF fill = track;
            fill.setWidth(qMax<qreal>(8, track.width() * v / maxV));
            p.setBrush(col);
            p.drawRoundedRect(fill, 4, 4);
        }
        p.setFont(uiFont(9.2, true));
        p.setPen(Ink);
        p.drawText(QRectF(width() - valueW, y, valueW, rowH), Qt::AlignRight | Qt::AlignVCenter, QString::number(v));
        y += rowH;
    });
}

// ------------------------------------------------------------------ FeedView

FeedView::FeedView(QWidget* parent) : QWidget(parent) { setMinimumHeight(120); }

void FeedView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    int rows = 0;
    if (source) source([&](const QString&, const QString&, const QString&, const QColor&) { ++rows; });
    if (rows == 0) {
        p.setPen(Faint);
        p.setFont(uiFont(9.5));
        p.drawText(rect(), Qt::AlignCenter, emptyText);
        return;
    }
    const qreal rowH = qMin<qreal>(66, height() / qreal(rows));
    if (rows > 1) {
        p.setPen(QPen(Line, 2));
        p.drawLine(QPointF(8, rowH / 2 - 6), QPointF(8, rowH * (rows - 1) + rowH / 2 - 6));
    }
    qreal y = 0;
    QFont tf = uiFont(9.6, true), df = uiFont(9), timeF = uiFont(8.5);
    source([&](const QString& title, const QString& detail, const QString& time, const QColor& col) {
        QPointF dotC(8, y + rowH / 2 - 6);
        p.setPen(QPen(Qt::white, 3));
        p.setBrush(col);
        p.drawEllipse(dotC, 6, 6);
        p.setFont(tf);
        p.setPen(Ink);
        p.drawText(QRectF(28, y, width() - 130, rowH / 2 - 2), Qt::AlignLeft | Qt::AlignBottom, title);
        p.setFont(timeF);
        p.setPen(Faint);
        p.drawText(QRectF(width() - 110, y, 110, rowH / 2 - 2), Qt::AlignRight | Qt::AlignBottom, time);
        p.setFont(df);
        p.setPen(Muted);
        p.drawText(QRectF(28, y + rowH / 2 + 2, width() - 30, rowH / 2 - 2), Qt::AlignLeft | Qt::AlignTop,
                   QFontMetrics(df).elidedText(detail, Qt::ElideRight, width() - 32));
        y += rowH;
    });
}

// ------------------------------------------------------------------ StepsView

StepsView::StepsView(QWidget* parent) : QWidget(parent) { setMinimumHeight(80); }

void StepsView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    int rows = 0;
    if (source) source([&](const QString&, const QString&, bool) { ++rows; });
    if (rows == 0) return;
    const qreal rowH = qMin<qreal>(46, height() / qreal(rows));
    if (rows > 1) {
        p.setPen(QPen(QColor("#bfdbfe"), 2));
        p.drawLine(QPointF(9, rowH / 2), QPointF(9, rowH * (rows - 0.5)));
    }
    qreal y = 0;
    source([&](const QString& title, const QString& detail, bool hi) {
        QPointF c(9, y + rowH / 2);
        p.setPen(QPen(Blue, 2));
        p.setBrush(hi ? Blue : Qt::white);
        p.drawEllipse(c, hi ? 6.5 : 5, hi ? 6.5 : 5);
        p.setFont(uiFont(9.6, hi));
        p.setPen(Ink);
        p.drawText(QRectF(28, y, width() - 120, rowH), Qt::AlignLeft | Qt::AlignVCenter, title);
        p.setFont(uiFont(9, true));
        p.setPen(hi ? Blue : Muted);
        p.drawText(QRectF(width() - 110, y, 110, rowH), Qt::AlignRight | Qt::AlignVCenter, detail);
        y += rowH;
    });
}

// ------------------------------------------------------------------ RingView

RingView::RingView(QWidget* parent) : QWidget(parent) { setMinimumHeight(260); }

void RingView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    struct R { QString name; int shift; bool duty; QPointF pos; };
    int n = 0;
    if (source) source([&](const QString&, int, bool) { ++n; });
    if (n == 0) {
        p.setPen(Faint);
        p.setFont(uiFont(10));
        p.drawText(rect(), Qt::AlignCenter, "No operators in the rotation yet.");
        return;
    }
    R* r = new R[n];
    int i = 0;
    source([&](const QString& name, int shift, bool duty) { r[i++] = {name, shift, duty, QPointF()}; });

    const QPointF c(width() / 2.0, height() / 2.0 - 6);
    const qreal rx = qMax<qreal>(80, qMin(width() / 2.0 - 90, 260.0)), ry = qMax<qreal>(50, height() / 2.0 - 78);
    for (int k = 0; k < n; ++k) {
        double a = -M_PI / 2 + 2 * M_PI * k / n;
        r[k].pos = n == 1 ? c : QPointF(c.x() + rx * std::cos(a), c.y() + ry * std::sin(a));
    }

    p.setFont(uiFont(8.5, true));
    p.setPen(Faint);
    p.drawText(QRectF(c.x() - 80, c.y() - 20, 160, 40), Qt::AlignCenter, n == 1 ? "" : "HAND-OVER ORDER\n↻ clockwise");

    const QColor arrow("#93a4c3");
    for (int k = 0; k < n && n > 1; ++k) {
        QPointF a = r[k].pos, b = r[(k + 1) % n].pos;
        QPointF mid = (a + b) / 2, out = mid - c;
        qreal ol = std::sqrt(out.x() * out.x() + out.y() * out.y());
        if (ol < 1) { out = QPointF(0, -1); ol = 1; }
        QPointF d = b - a;
        qreal dist = std::sqrt(d.x() * d.x() + d.y() * d.y());
        QPointF ctrl = mid + out / ol * (dist * (n == 2 ? 0.45 : 0.28));
        const qreal t0 = 0.27, t1 = 0.73;
        QPainterPath path(quadPoint(a, ctrl, b, t0));
        for (int s = 1; s <= 24; ++s) path.lineTo(quadPoint(a, ctrl, b, t0 + (t1 - t0) * s / 24.0));
        p.setPen(QPen(arrow, 1.6, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        drawArrowHead(p, quadPoint(a, ctrl, b, t1), quadPoint(a, ctrl, b, t1 - 0.04), arrow);
    }
    if (n == 1) {
        QPointF a = r[0].pos + QPointF(26, -10), b = r[0].pos + QPointF(-26, -10);
        QPainterPath loop(a);
        loop.cubicTo(a + QPointF(40, -70), b + QPointF(-40, -70), b);
        p.setPen(QPen(arrow, 1.6));
        p.setBrush(Qt::NoBrush);
        p.drawPath(loop);
        drawArrowHead(p, b, b + QPointF(-8, -14), arrow);
    }

    for (int k = 0; k < n; ++k) {
        const R& x = r[k];
        const qreal rad = x.duty ? 30 : 24;
        if (x.duty) drawGlow(p, x.pos, 58, QColor("#60a5fa"), 90);
        drawAvatar(p, x.pos, rad, x.name, x.duty, shiftColor(x.shift));
        p.setFont(uiFont(9.5, true));
        p.setPen(Ink);
        p.drawText(QRectF(x.pos.x() - 90, x.pos.y() + rad + 6, 180, 18), Qt::AlignCenter, x.name);
        p.setFont(uiFont(8.5));
        p.setPen(Muted);
        static const char* shifts[] = {"Morning", "Evening", "Night"};
        p.drawText(QRectF(x.pos.x() - 90, x.pos.y() + rad + 23, 180, 16), Qt::AlignCenter, shifts[qBound(0, x.shift, 2)]);
        if (x.duty)
            drawPill(p, x.pos + QPointF(0, -rad - 16), "ON DUTY", Blue, QColor(0, 0, 0, 0), Qt::white, 7.5);
        else if (k == 1)
            drawPill(p, x.pos + QPointF(0, -rad - 14), "NEXT", BlueSoft, QColor(0, 0, 0, 0), Blue, 7.5);
    }
    delete[] r;
}

// ------------------------------------------------------------------ NetworkView

NetworkView::NetworkView(QWidget* parent) : QWidget(parent) { setMinimumSize(420, 300); }

void NetworkView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    struct P { QString name; bool station; int orbit, status; QPointF pos; int hl; int order; };
    int n = 0;
    if (nodes) nodes([&](const QString&, bool, int, int) { ++n; });
    if (n == 0) {
        p.setPen(Faint);
        p.drawText(rect(), Qt::AlignCenter, "No ground stations or satellites yet.");
        return;
    }
    P* v = new P[n];
    int i = 0;
    nodes([&](const QString& name, bool st, int orbit, int status) { v[i++] = {name, st, orbit, status, QPointF(), -1, -1}; });

    const qreal w = width(), h = height(), left = 86, right = 30;
    const qreal bandY[5] = {h - 46, h * 0.66, h * 0.47, h * 0.29, h * 0.11};
    const char* bandName[5] = {"GROUND", "LOW ORBIT", "MID ORBIT", "GEO", "LUNAR"};
    auto bandOf = [](const P& x) { return x.station ? 0 : (x.orbit <= 1 ? 1 : x.orbit); };
    auto find = [&](const QString& name) -> P* {
        for (int j = 0; j < n; ++j) if (v[j].name == name) return &v[j];
        return nullptr;
    };
    // Place band by band, bottom up. Inside a band, each node sits near the average x of
    // the neighbours already placed below it, which keeps links from crossing over labels.
    bool* done = new bool[n]();
    int* idx = new int[n];
    double* key = new double[n];
    for (int b = 0; b < 5; ++b) {
        int cnt = 0;
        for (int j = 0; j < n; ++j) if (bandOf(v[j]) == b) idx[cnt++] = j;
        for (int k = 0; k < cnt; ++k) {
            double sum = 0;
            int num = 0;
            const QString& me = v[idx[k]].name;
            if (links) links([&](const QString& a, const QString& bb, int) {
                const QString* other = a == me ? &bb : (bb == me ? &a : nullptr);
                if (!other) return;
                P* o = find(*other);
                if (o && done[o - v]) { sum += o->pos.x(); ++num; }
            });
            key[k] = num ? sum / num : 1e9 + k;
        }
        for (int k = 1; k < cnt; ++k) {                   // insertion sort by key (stable)
            int id = idx[k];
            double kv = key[k];
            int m = k - 1;
            while (m >= 0 && key[m] > kv) { key[m + 1] = key[m]; idx[m + 1] = idx[m]; --m; }
            key[m + 1] = kv;
            idx[m + 1] = id;
        }
        for (int k = 0; k < cnt; ++k) {
            qreal x = left + (k + 0.5) * (w - left - right) / cnt;
            qreal y = bandY[b] + ((b == 1 && cnt > 3) ? (k % 2 ? 12 : -12) : 0);
            v[idx[k]].pos = QPointF(x, y);
            done[idx[k]] = true;
        }
    }
    delete[] done;
    delete[] idx;
    delete[] key;

    p.setFont(uiFont(7.2, true));
    for (int b = 0; b < 5; ++b) {
        p.setPen(QPen(QColor("#eef2f7"), 1, Qt::DashLine));
        p.drawLine(QPointF(left - 6, bandY[b]), QPointF(w - 8, bandY[b]));
        p.setPen(Faint);
        p.drawText(QRectF(0, bandY[b] - 9, left - 12, 18), Qt::AlignLeft | Qt::AlignVCenter, bandName[b]);
    }

    int mode = 0, order = 0;
    if (highlight) mode = highlight([&](const QString& name, int value) {
        if (P* x = find(name)) { x->hl = value; x->order = order; }
        ++order;
    });

    if (links) links([&](const QString& a, const QString& b, int) {
        P* pa = find(a);
        P* pb = find(b);
        if (!pa || !pb) return;
        bool dead = (!pa->station && pa->status == 2) || (!pb->station && pb->status == 2);
        QPen pen(dead ? QColor("#e2e8f0") : QColor("#c7d2e3"), 1.5);
        if (dead) pen.setStyle(Qt::DotLine);
        p.setPen(pen);
        p.drawLine(pa->pos, pb->pos);
    });

    if (mode == 1) {
        P* prev = nullptr;
        for (int k = 0; k < order; ++k) {
            P* cur = nullptr;
            for (int j = 0; j < n; ++j) if (v[j].order == k) cur = &v[j];
            if (prev && cur) {
                p.setPen(QPen(QColor(147, 197, 253, 150), 10, Qt::SolidLine, Qt::RoundCap));
                p.drawLine(prev->pos, cur->pos);
                p.setPen(QPen(Blue, 3, Qt::SolidLine, Qt::RoundCap));
                p.drawLine(prev->pos, cur->pos);
            }
            prev = cur;
        }
    }

    if (links) links([&](const QString& a, const QString& b, int ms) {
        P* pa = find(a);
        P* pb = find(b);
        if (!pa || !pb) return;
        bool hot = mode == 1 && pa->order >= 0 && pb->order >= 0 && qAbs(pa->order - pb->order) == 1;
        drawPill(p, (pa->pos + pb->pos) / 2, QString("%1 ms").arg(ms), hot ? BlueSoft : Qt::white,
                 hot ? QColor("#93c5fd") : QColor("#e2e8f0"), hot ? BlueDark : Muted, 7);
    });

    for (int j = 0; j < n; ++j) {
        const P& x = v[j];
        const bool hot = x.hl >= 0;
        if (hot) drawGlow(p, x.pos, 32, QColor("#60a5fa"), 80);
        if (x.station) {
            QRectF r(x.pos.x() - 16, x.pos.y() - 16, 32, 32);
            p.setPen(QPen(Blue, hot ? 2.4 : 1.6));
            p.setBrush(hot ? BlueSoft : Qt::white);
            p.drawRoundedRect(r, 9, 9);
            p.setPen(QPen(Blue, 1.7, Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(x.pos.x() - 8, x.pos.y() - 10, 16, 14), 200 * 16, 140 * 16);
            p.drawLine(x.pos + QPointF(0, -1), x.pos + QPointF(0, 8));
            p.drawLine(x.pos + QPointF(-5, 8), x.pos + QPointF(5, 8));
        } else {
            const bool retired = x.status == 2;
            QColor col = statusColor(x.status);
            p.setPen(Qt::NoPen);
            p.setBrush(retired ? QColor("#e2e8f0") : QColor("#93c5fd"));
            p.drawRoundedRect(QRectF(x.pos.x() - 19, x.pos.y() - 3.5, 9, 7), 1.5, 1.5);
            p.drawRoundedRect(QRectF(x.pos.x() + 10, x.pos.y() - 3.5, 9, 7), 1.5, 1.5);
            p.setBrush(Qt::white);
            p.setPen(QPen(hot ? Blue : col, hot ? 2.6 : 2));
            p.drawEllipse(x.pos, 9, 9);
            p.setPen(Qt::NoPen);
            p.setBrush(col);
            p.drawEllipse(x.pos, 3.6, 3.6);
        }
        p.setFont(uiFont(8, true));
        const qreal tw = QFontMetrics(p.font()).horizontalAdvance(x.name) + 10;
        const QRectF nameBox(x.pos.x() - tw / 2, x.pos.y() + 17, tw, 16);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 235));                 // halo keeps names readable over lines
        p.drawRoundedRect(nameBox, 5, 5);
        p.setPen((!x.station && x.status == 2) ? Faint : Ink);
        p.drawText(nameBox, Qt::AlignCenter, x.name);
        if (hot) {
            QString badge = mode == 1 ? QString("%1 ms").arg(x.hl)
                          : mode == 2 ? (x.hl == 0 ? QString("start") : QString("%1 hop%2").arg(x.hl).arg(x.hl == 1 ? "" : "s"))
                                      : QString("#%1").arg(x.hl + 1);
            drawPill(p, x.pos + QPointF(0, -27), badge, Blue, QColor(0, 0, 0, 0), Qt::white, 7);
        }
    }
    delete[] v;

    p.setFont(uiFont(8.5));
    p.setPen(Muted);
    QString legend = mode == 1 ? "Blue line: fastest route"
                   : mode == 2 ? "Badges: hops from the start station"
                   : mode == 3 ? "Badges: order in which links were followed"
                               : "Dotted links lead to retired satellites and are never used";
    p.drawText(QRectF(0, 0, w - 4, 18), Qt::AlignRight | Qt::AlignVCenter, legend);
}

// ------------------------------------------------------------------ AvlTreeView

AvlTreeView::AvlTreeView(QWidget* parent) : QWidget(parent) { setMinimumSize(420, 300); }

void AvlTreeView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    struct N { QString key; int status, depth, x, lx, rx, bal; };
    int n = 0, maxDepth = 0;
    if (source) source([&](const QString&, int, int d, int, int, int, int) { ++n; if (d > maxDepth) maxDepth = d; });
    if (n == 0) {
        p.setPen(Faint);
        p.drawText(rect(), Qt::AlignCenter, "The index is empty.");
        return;
    }
    N* nodes = new N[n];
    int i = 0;
    source([&](const QString& k, int st, int d, int x, int lx, int rx, int b) { nodes[i++] = {k, st, d, x, lx, rx, b}; });
    const int MAXPATH = 64;
    QString path[MAXPATH];
    int pathLen = 0;
    if (!target.isEmpty() && pathSource)
        pathSource(target, [&](const QString& k) { if (pathLen < MAXPATH) path[pathLen++] = k; });
    auto onPath = [&](const QString& k) {
        for (int j = 0; j < pathLen; ++j) if (path[j] == k) return true;
        return false;
    };

    const qreal margin = 16, top0 = 40, bottom = 40;
    const qreal colW = (width() - 2 * margin) / n;
    const qreal gap = maxDepth == 0 ? 0 : qMin<qreal>(110, (height() - top0 - bottom) / maxDepth);
    const qreal top = top0 + qMax<qreal>(0, (height() - top0 - bottom - maxDepth * gap) / 2);
    auto px = [&](int x) { return margin + (x + 0.5) * colW; };
    auto py = [&](int d) { return top + d * gap; };

    for (int j = 0; j < n; ++j) {
        const N& a = nodes[j];
        for (int child : {a.lx, a.rx}) {
            if (child < 0) continue;
            QString childKey;
            for (int k = 0; k < n; ++k) if (nodes[k].x == child) childKey = nodes[k].key;
            bool hot = onPath(a.key) && onPath(childKey);
            p.setPen(QPen(hot ? Blue : QColor("#cbd5e1"), hot ? 2.6 : 1.4));
            p.drawLine(QPointF(px(a.x), py(a.depth)), QPointF(px(child), py(a.depth + 1)));
        }
    }
    QFont kf = uiFont(n > 14 ? 7.5 : 8.8, true);
    for (int j = 0; j < n; ++j) {
        const N& a = nodes[j];
        QPointF c(px(a.x), py(a.depth));
        bool hot = onPath(a.key);
        bool isTarget = targetFound && a.key == target;
        p.setFont(kf);
        qreal tw = QFontMetrics(kf).horizontalAdvance(a.key) + 24;
        qreal w = qMax<qreal>(qMin(tw, colW - 6), 36), hh = 30;
        QRectF r(c.x() - w / 2, c.y() - hh / 2, w, hh);
        if (hot) drawGlow(p, c, w * 0.75, QColor("#60a5fa"), isTarget ? 90 : 50);
        p.setBrush(isTarget ? Blue : Qt::white);
        p.setPen(QPen(hot ? Blue : statusColor(a.status), hot ? 2 : 1.5));
        p.drawRoundedRect(r, 15, 15);
        p.setPen(isTarget ? Qt::white : Ink);
        p.drawText(r, Qt::AlignCenter, QFontMetrics(kf).elidedText(a.key, Qt::ElideRight, int(w - 8)));
        p.setFont(uiFont(7.2));
        p.setPen(Faint);
        p.drawText(QRectF(c.x() - 30, r.bottom() + 2, 60, 14), Qt::AlignCenter,
                   QString("balance %1%2").arg(a.bal > 0 ? "+" : "").arg(a.bal));
    }
    delete[] nodes;
}

// ------------------------------------------------------------------ AvatarWidget

AvatarWidget::AvatarWidget(int size, bool dark, QWidget* parent) : QWidget(parent), onDark(dark) { setFixedSize(size, size); }

void AvatarWidget::setName(const QString& name) {
    initials = name.isEmpty() ? QString() : initialsOf(name);
    update();
}

void AvatarWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal s = width();
    QRectF r(2, 2, s - 4, s - 4);
    if (initials.isEmpty()) {
        p.setPen(QPen(onDark ? QColor(255, 255, 255, 120) : Line, 2, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(r);
        return;
    }
    if (onDark) {
        p.setPen(QPen(QColor(255, 255, 255, 200), 2.5));
        p.setBrush(QColor(255, 255, 255, 40));
    } else {
        QLinearGradient g(r.topLeft(), r.bottomRight());
        g.setColorAt(0, QColor("#3b82f6"));
        g.setColorAt(1, QColor("#6366f1"));
        p.setPen(Qt::NoPen);
        p.setBrush(g);
    }
    p.drawEllipse(r);
    p.setPen(Qt::white);
    p.setFont(uiFont(s / 4.4, true));
    p.drawText(rect(), Qt::AlignCenter, initials);
}
