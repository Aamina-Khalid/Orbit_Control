// uikit.cpp - painting and behaviour of the shared UI building blocks.
#include "uikit.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>
#include <QtMath>

// ------------------------------------------------------------------ colours

namespace Theme {
QColor statusColor(int s) {
    switch (s) {
    case 0: return Active;
    case 1: return Standby;
    default: return Retired;
    }
}
QColor shiftColor(int s) {
    static const QColor c[] = {QColor("#d97706"), QColor("#7c3aed"), QColor("#2563eb")};
    return (s >= 0 && s < 3) ? c[s] : Muted;
}
QColor eventColor(const QString& t) {
    if (t == "Downlink") return QColor("#0891b2");
    if (t == "Manoeuvre") return QColor("#7c3aed");
    if (t == "Telemetry") return QColor("#2563eb");
    if (t == "Maintenance") return QColor("#d97706");
    if (t == "Command") return QColor("#059669");
    if (t == "Warning") return QColor("#dc2626");
    return Muted;
}
QColor tint(QColor c, int alpha) {
    c.setAlpha(alpha);
    return c;
}
} // namespace Theme

// ------------------------------------------------------------------ icons

namespace Ui {

QPixmap glyph(Glyph g, const QColor& color, int size) {
    const qreal dpr = qApp ? qApp->devicePixelRatio() : 1.0;
    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size / 24.0, size / 24.0);
    QPen pen(color, 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    switch (g) {
    case Grid:
        p.drawRoundedRect(QRectF(3.5, 3.5, 7, 7), 2, 2);
        p.drawRoundedRect(QRectF(13.5, 3.5, 7, 7), 2, 2);
        p.drawRoundedRect(QRectF(3.5, 13.5, 7, 7), 2, 2);
        p.drawRoundedRect(QRectF(13.5, 13.5, 7, 7), 2, 2);
        break;
    case Satellite:
        p.translate(12, 12);
        p.rotate(-35);
        p.drawRoundedRect(QRectF(-3, -3.5, 6, 7), 1.5, 1.5);
        p.drawRect(QRectF(-10.5, -2.5, 5, 5));
        p.drawRect(QRectF(5.5, -2.5, 5, 5));
        p.drawLine(QPointF(-5.5, 0), QPointF(-3, 0));
        p.drawLine(QPointF(3, 0), QPointF(5.5, 0));
        p.drawLine(QPointF(0, -3.5), QPointF(0, -6.5));
        break;
    case List:
        for (int i = 0; i < 3; ++i) {
            qreal y = 6 + i * 6;
            p.drawLine(QPointF(9, y), QPointF(20.5, y));
            p.drawPoint(QPointF(4.5, y));
        }
        break;
    case People:
        p.drawEllipse(QPointF(12, 8), 3.6, 3.6);
        p.drawArc(QRectF(5, 14, 14, 12), 0, 180 * 16);
        break;
    case Send: {
        QPainterPath path;
        path.moveTo(3, 11);
        path.lineTo(21, 3);
        path.lineTo(14, 21);
        path.lineTo(11, 13);
        path.closeSubpath();
        p.drawPath(path);
        p.drawLine(QPointF(11, 13), QPointF(21, 3));
        break;
    }
    case Network:
        p.drawLine(QPointF(6, 18), QPointF(12, 6));
        p.drawLine(QPointF(18, 18), QPointF(12, 6));
        p.drawLine(QPointF(6, 18), QPointF(18, 18));
        p.setBrush(color);
        p.drawEllipse(QPointF(6, 18), 2.4, 2.4);
        p.drawEllipse(QPointF(18, 18), 2.4, 2.4);
        p.drawEllipse(QPointF(12, 6), 2.4, 2.4);
        break;
    case Plus:
        p.drawLine(QPointF(12, 5), QPointF(12, 19));
        p.drawLine(QPointF(5, 12), QPointF(19, 12));
        break;
    case Undo: {
        QPainterPath path;
        path.moveTo(5, 9);
        path.lineTo(14.5, 9);
        path.cubicTo(18, 9, 20, 11.5, 20, 14.5);
        path.cubicTo(20, 17.5, 18, 19.5, 14.5, 19.5);
        path.lineTo(9, 19.5);
        p.drawPath(path);
        p.drawPolyline(QPolygonF({QPointF(8.5, 5), QPointF(5, 9), QPointF(8.5, 13)}));
        break;
    }
    case Search:
        p.drawEllipse(QPointF(10.5, 10.5), 6, 6);
        p.drawLine(QPointF(15, 15), QPointF(20, 20));
        break;
    case Edit: {
        QPainterPath path;
        path.moveTo(4.5, 19.5);
        path.lineTo(5.5, 15.5);
        path.lineTo(15.5, 5.5);
        path.lineTo(18.5, 8.5);
        path.lineTo(8.5, 18.5);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case Trash:
        p.drawLine(QPointF(4, 7), QPointF(20, 7));
        p.drawPolyline(QPolygonF({QPointF(9, 7), QPointF(9, 4.5), QPointF(15, 4.5), QPointF(15, 7)}));
        p.drawPolyline(QPolygonF({QPointF(6, 7), QPointF(7, 20), QPointF(17, 20), QPointF(18, 7)}));
        break;
    case Rotate:
        p.drawArc(QRectF(4.5, 4.5, 15, 15), 60 * 16, 290 * 16);
        p.drawPolyline(QPolygonF({QPointF(16, 2.8), QPointF(16, 7.2), QPointF(20.2, 6)}));
        break;
    case Route: {
        p.setBrush(color);
        p.drawEllipse(QPointF(6, 18), 2.2, 2.2);
        p.drawEllipse(QPointF(18, 6), 2.2, 2.2);
        p.setBrush(Qt::NoBrush);
        QPainterPath path;
        path.moveTo(6, 15);
        path.cubicTo(6, 9, 18, 15, 18, 9);
        p.drawPath(path);
        break;
    }
    case Clock:
        p.drawEllipse(QPointF(12, 12), 8, 8);
        p.drawPolyline(QPolygonF({QPointF(12, 7.5), QPointF(12, 12), QPointF(15, 14)}));
        break;
    case Prev:
        p.drawPolyline(QPolygonF({QPointF(14.5, 6), QPointF(8.5, 12), QPointF(14.5, 18)}));
        break;
    case Next:
        p.drawPolyline(QPolygonF({QPointF(9.5, 6), QPointF(15.5, 12), QPointF(9.5, 18)}));
        break;
    case First:
        p.drawLine(QPointF(7, 6), QPointF(7, 18));
        p.drawPolyline(QPolygonF({QPointF(16.5, 6), QPointF(10.5, 12), QPointF(16.5, 18)}));
        break;
    case Last:
        p.drawLine(QPointF(17, 6), QPointF(17, 18));
        p.drawPolyline(QPolygonF({QPointF(7.5, 6), QPointF(13.5, 12), QPointF(7.5, 18)}));
        break;
    case Check:
        p.drawPolyline(QPolygonF({QPointF(6, 12.5), QPointF(10.5, 17), QPointF(18.5, 7.5)}));
        break;
    case Alert:
        p.drawLine(QPointF(12, 7), QPointF(12, 13.5));
        p.drawPoint(QPointF(12, 17.5));
        break;
    case Link:
        p.drawRoundedRect(QRectF(3, 9, 9, 6), 3, 3);
        p.drawRoundedRect(QRectF(12, 9, 9, 6), 3, 3);
        p.drawLine(QPointF(9, 12), QPointF(15, 12));
        break;
    }
    return pm;
}

QIcon icon(Glyph g, const QColor& color, int size) {
    return QIcon(glyph(g, color, size));
}

QIcon navIcon(Glyph g) {
    QIcon i;
    i.addPixmap(glyph(g, Theme::Muted, 20), QIcon::Normal, QIcon::Off);
    i.addPixmap(glyph(g, Theme::Blue, 20), QIcon::Normal, QIcon::On);
    i.addPixmap(glyph(g, Theme::Blue, 20), QIcon::Active, QIcon::On);
    i.addPixmap(glyph(g, Theme::Text, 20), QIcon::Active, QIcon::Off);
    return i;
}

QRectF paintCardShape(QPainter& p, const QRect& widgetRect, bool hero) {
    QRectF inner = QRectF(widgetRect).adjusted(SHADOW_L, SHADOW_T, -SHADOW_R, -SHADOW_B);
    p.setPen(Qt::NoPen);
    const QColor shadow = hero ? QColor(37, 99, 235) : QColor(15, 23, 42);
    for (int i = 6; i >= 1; --i) {                      // soft layered shadow, a little lower than the card
        p.setBrush(Theme::tint(shadow, hero ? (8 - i) * 4 : (7 - i) * 2));
        p.drawRoundedRect(inner.adjusted(-i, -i + 3, i, i + 3), 16 + i, 16 + i);
    }
    if (hero) {
        QLinearGradient g(inner.topLeft(), inner.bottomRight());
        g.setColorAt(0.0, QColor("#1e3a8a"));
        g.setColorAt(0.55, QColor("#1d4ed8"));
        g.setColorAt(1.0, QColor("#3b82f6"));
        p.setBrush(g);
        p.drawRoundedRect(inner, 16, 16);
    } else {
        p.setBrush(Qt::white);
        p.setPen(QPen(Theme::Line, 1));
        p.drawRoundedRect(inner.adjusted(0.5, 0.5, -0.5, -0.5), 16, 16);
    }
    return inner;
}

// ------------------------------------------------------------------ alert / confirm

namespace {
QDialog* baseDialog(QWidget* parent, const QString& title, const QString& text, Glyph g, const QColor& accent,
                    QPushButton*& ok, QPushButton*& cancel, const QString& okText, bool withCancel, bool danger) {
    auto* d = new QDialog(parent);
    d->setWindowTitle(title);
    d->setObjectName("appDialog");
    d->setMinimumWidth(420);
    auto* v = new QVBoxLayout(d);
    v->setContentsMargins(28, 26, 28, 22);
    v->setSpacing(18);
    auto* row = new QHBoxLayout;
    row->setSpacing(16);
    auto* badge = new QLabel;
    QPixmap pm(44, 44);
    pm.fill(Qt::transparent);
    {
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(Theme::tint(accent, 30));
        p.drawEllipse(QRectF(0, 0, 44, 44));
        p.drawPixmap(10, 10, glyph(g, accent, 24));
    }
    badge->setPixmap(pm);
    badge->setFixedSize(44, 44);
    row->addWidget(badge, 0, Qt::AlignTop);
    auto* texts = new QVBoxLayout;
    texts->setSpacing(6);
    auto* t = new QLabel(title);
    t->setObjectName("dialogTitle");
    auto* body = new QLabel(text);
    body->setObjectName("dialogText");
    body->setWordWrap(true);
    texts->addWidget(t);
    texts->addWidget(body);
    row->addLayout(texts, 1);
    v->addLayout(row);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    cancel = nullptr;
    if (withCancel) {
        cancel = new QPushButton("Cancel");
        cancel->setObjectName("ghost");
        cancel->setCursor(Qt::PointingHandCursor);
        QObject::connect(cancel, &QPushButton::clicked, d, &QDialog::reject);
        buttons->addWidget(cancel);
    }
    ok = new QPushButton(okText);
    ok->setObjectName(danger ? "danger" : "primary");
    ok->setProperty("role", "dialogOk");
    ok->setCursor(Qt::PointingHandCursor);
    ok->setDefault(true);
    QObject::connect(ok, &QPushButton::clicked, d, &QDialog::accept);
    buttons->addWidget(ok);
    v->addLayout(buttons);
    return d;
}
} // namespace

void alert(QWidget* parent, const QString& title, const QString& text) {
    QPushButton *ok, *cancel;
    QDialog* d = baseDialog(parent, title, text, Alert, Theme::Danger, ok, cancel, "OK", false, false);
    d->exec();
    delete d;
}

bool confirm(QWidget* parent, const QString& title, const QString& text, const QString& okText, bool danger) {
    QPushButton *ok, *cancel;
    QDialog* d = baseDialog(parent, title, text, danger ? Trash : Check, danger ? Theme::Danger : Theme::Blue,
                            ok, cancel, okText, true, danger);
    bool yes = d->exec() == QDialog::Accepted;
    delete d;
    return yes;
}

} // namespace Ui

// ------------------------------------------------------------------ Card

Card::Card(Style s, QWidget* parent) : QFrame(parent), style(s) {
    layout_ = new QVBoxLayout(this);
    layout_->setContentsMargins(Ui::SHADOW_L + 24, Ui::SHADOW_T + 22, Ui::SHADOW_R + 24, Ui::SHADOW_B + 22);
    layout_->setSpacing(14);
}

void Card::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    Ui::paintCardShape(p, rect(), style == Hero);
}

// ------------------------------------------------------------------ TableDelegate

void TableDelegate::paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const {
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const QRect r = option.rect;
    const bool sel = option.state & QStyle::State_Selected;
    const bool hover = option.state & QStyle::State_MouseOver;
    const QVariant bg = index.data(Qt::BackgroundRole);
    if (sel) p->fillRect(r, Theme::BlueSoft);
    else if (hover) p->fillRect(r, QColor("#f7f9fe"));
    else if (bg.isValid()) p->fillRect(r, bg.value<QBrush>());
    p->setPen(QPen(QColor("#eef2f7"), 1));
    p->drawLine(r.bottomLeft(), r.bottomRight());
    if (index.column() == 0 && (sel || index.data(Ui::AccentRole).toBool())) {
        p->setPen(Qt::NoPen);
        p->setBrush(Theme::Blue);
        p->drawRoundedRect(QRectF(r.left(), r.top() + 12, 3, r.height() - 24), 1.5, 1.5);
    }

    const QRect c = r.adjusted(18, 0, -10, 0);
    const QString text = index.data(Qt::DisplayRole).toString();
    QFont f = option.font;
    const QVariant fv = index.data(Qt::FontRole);
    if (fv.isValid()) f = fv.value<QFont>();
    QColor fg = Theme::Text;
    const QVariant fgv = index.data(Qt::ForegroundRole);
    if (fgv.isValid()) fg = fgv.value<QBrush>().color();

    const QVariant pill = index.data(Ui::PillRole);
    const QVariant sub = index.data(Ui::SubtitleRole);
    if (pill.isValid()) {
        const QColor pc = pill.value<QColor>();
        QFont pf = f;
        pf.setPointSizeF(8.8);
        pf.setBold(true);
        QFontMetrics fm(pf);
        const int h = 26, w = fm.horizontalAdvance(text) + 32;
        QRectF pr(c.left(), r.center().y() - h / 2.0 + 1, w, h);
        p->setPen(Qt::NoPen);
        p->setBrush(Theme::tint(pc, 26));
        p->drawRoundedRect(pr, h / 2.0, h / 2.0);
        p->setBrush(pc);
        p->drawEllipse(QPointF(pr.left() + 13, pr.center().y()), 3.4, 3.4);
        p->setFont(pf);
        p->setPen(pc.darker(118));
        p->drawText(pr.adjusted(22, 0, -8, 0), Qt::AlignVCenter | Qt::AlignLeft, text);
    } else if (sub.isValid()) {
        QFont tf = f;
        tf.setBold(true);
        QFont sf = f;
        sf.setPointSizeF(f.pointSizeF() * 0.88);
        p->setFont(tf);
        p->setPen(Theme::Ink);
        p->drawText(QRect(c.left(), r.top(), c.width(), r.height() / 2 + 1), Qt::AlignLeft | Qt::AlignBottom,
                    QFontMetrics(tf).elidedText(text, Qt::ElideRight, c.width()));
        p->setFont(sf);
        p->setPen(Theme::Muted);
        p->drawText(QRect(c.left(), r.center().y() + 3, c.width(), r.height() / 2 - 3), Qt::AlignLeft | Qt::AlignTop,
                    QFontMetrics(sf).elidedText(sub.toString(), Qt::ElideRight, c.width()));
    } else {
        p->setFont(f);
        p->setPen(fg);
        p->drawText(c, Qt::AlignVCenter | Qt::AlignLeft, QFontMetrics(f).elidedText(text, Qt::ElideRight, c.width()));
    }
    p->restore();
}

QSize TableDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const {
    QFont f = option.font;
    if (index.data(Qt::FontRole).isValid()) f = index.data(Qt::FontRole).value<QFont>();
    f.setBold(true);
    QFontMetrics fm(f);
    int w = fm.horizontalAdvance(index.data(Qt::DisplayRole).toString());
    if (index.data(Ui::SubtitleRole).isValid())
        w = qMax(w, fm.horizontalAdvance(index.data(Ui::SubtitleRole).toString()));
    if (index.data(Ui::PillRole).isValid()) w += 32;
    return QSize(w + 40, 58);
}

// ------------------------------------------------------------------ Toast

Toast::Toast(QWidget* parent) : QFrame(parent) {
    auto* h = new QHBoxLayout(this);
    h->setContentsMargins(16, 11, 12, 11);
    h->setSpacing(12);
    auto* ic = new QLabel;
    QPixmap pm(22, 22);
    pm.fill(Qt::transparent);
    {
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#22c55e"));
        p.drawEllipse(QRectF(0, 0, 22, 22));
        p.drawPixmap(3, 3, Ui::glyph(Ui::Check, Qt::white, 16));
    }
    ic->setPixmap(pm);
    text = new QLabel;
    text->setStyleSheet("color: white; font-weight: 600; background: transparent;");
    actionButton = new QPushButton;
    actionButton->setObjectName("toastAction");
    actionButton->setCursor(Qt::PointingHandCursor);
    h->addWidget(ic);
    h->addWidget(text);
    h->addWidget(actionButton);
    hide();
    timer.setSingleShot(true);
    connect(&timer, &QTimer::timeout, this, &QWidget::hide);
    connect(actionButton, &QPushButton::clicked, this, [this] {
        hide();
        if (act) act();
    });
}

void Toast::showMessage(const QString& msg, const QString& actionText, std::function<void()> action) {
    text->setText(msg);
    act = std::move(action);
    actionButton->setVisible(!actionText.isEmpty());
    actionButton->setText(actionText);
    adjustSize();
    reposition();
    show();
    raise();
    timer.start(actionText.isEmpty() ? 3200 : 6000);
}

void Toast::reposition() {
    if (!parentWidget()) return;
    adjustSize();
    QWidget* pw = parentWidget();
    move((pw->width() - width()) / 2 + 116, pw->height() - height() - 28);
}

void Toast::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(15, 23, 42, 240));
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 14, 14);
}

// ------------------------------------------------------------------ FormDialog

FormDialog::FormDialog(const QString& title, const QString& subtitle, const QString& okText, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(title);
    setObjectName("appDialog");
    setMinimumWidth(470);
    auto* v = new QVBoxLayout(this);
    v->setContentsMargins(30, 26, 30, 24);
    v->setSpacing(6);
    auto* t = new QLabel(title);
    t->setObjectName("dialogTitle");
    v->addWidget(t);
    if (!subtitle.isEmpty()) {
        auto* s = new QLabel(subtitle);
        s->setObjectName("dialogText");
        s->setWordWrap(true);
        v->addWidget(s);
    }
    v->addSpacing(14);
    grid = new QGridLayout;
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(14);
    v->addLayout(grid);
    v->addSpacing(8);
    error = new QLabel;
    error->setObjectName("formError");
    error->setWordWrap(true);
    error->hide();
    v->addWidget(error);
    v->addSpacing(12);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    auto* cancel = new QPushButton("Cancel");
    cancel->setObjectName("ghost");
    cancel->setCursor(Qt::PointingHandCursor);
    auto* ok = new QPushButton(okText);
    ok->setObjectName("primary");
    ok->setProperty("role", "dialogOk");
    ok->setCursor(Qt::PointingHandCursor);
    ok->setDefault(true);
    buttons->addWidget(cancel);
    buttons->addWidget(ok);
    v->addLayout(buttons);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(ok, &QPushButton::clicked, this, [this] {
        if (!submit || submit()) accept();
    });
}

void FormDialog::addField(const QString& label, QWidget* field, int row, int col, int colSpan) {
    auto* box = new QWidget;
    auto* v = new QVBoxLayout(box);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(6);
    auto* l = new QLabel(label);
    l->setObjectName("fieldLabel");
    v->addWidget(l);
    v->addWidget(field);
    grid->addWidget(box, row, col, 1, colSpan);
}

void FormDialog::setError(const QString& message) {
    error->setText(message);
    error->setVisible(!message.isEmpty());
}
