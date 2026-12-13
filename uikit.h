// uikit.h - small UI building blocks for the light theme:
// colours, painted icons, cards with soft shadows, status pills in tables,
// toasts, and clean modal dialogs.
#pragma once
#include <QColor>
#include <QDialog>
#include <QFrame>
#include <QIcon>
#include <QStyledItemDelegate>
#include <QTimer>
#include <functional>

class QGridLayout;
class QLabel;
class QPushButton;
class QVBoxLayout;

namespace Theme {
inline const QColor Ink("#0f172a");
inline const QColor Text("#1e293b");
inline const QColor Muted("#64748b");
inline const QColor Faint("#94a3b8");
inline const QColor Line("#e6ebf3");
inline const QColor Canvas("#f4f7fc");
inline const QColor Blue("#2563eb");
inline const QColor BlueDark("#1d4ed8");
inline const QColor BlueSoft("#eaf1ff");
inline const QColor Sky("#0ea5e9");
inline const QColor Active("#16a34a");
inline const QColor Standby("#d97706");
inline const QColor Retired("#64748b");
inline const QColor Danger("#dc2626");

QColor statusColor(int status);           // 0 Active, 1 Standby, 2 Decommissioned
QColor shiftColor(int shift);             // Morning, Evening, Night
QColor eventColor(const QString& type);
QColor tint(QColor c, int alpha);
}

namespace Ui {
enum Role { PillRole = Qt::UserRole + 10, SubtitleRole, AccentRole, KeyRole };
enum Glyph { Grid, Satellite, List, People, Send, Network, Plus, Undo, Search, Edit, Trash,
             Rotate, Route, Clock, Prev, Next, First, Last, Check, Alert, Link };

QPixmap glyph(Glyph g, const QColor& color, int size = 20);
QIcon icon(Glyph g, const QColor& color, int size = 18);
QIcon navIcon(Glyph g);                   // grey, blue when checked

// Paints the soft shadow and the card surface; returns the inner card rectangle.
QRectF paintCardShape(class QPainter& p, const QRect& widgetRect, bool hero);
constexpr int SHADOW_L = 7, SHADOW_T = 5, SHADOW_R = 7, SHADOW_B = 10;

// Modal helpers (styled to match the app). Return true when the user confirms.
void alert(QWidget* parent, const QString& title, const QString& text);
bool confirm(QWidget* parent, const QString& title, const QString& text, const QString& okText, bool danger = true);
}

// White card with a soft shadow; Hero is the blue gradient version.
class Card : public QFrame {
public:
    enum Style { Plain, Hero };
    explicit Card(Style s = Plain, QWidget* parent = nullptr);
    QVBoxLayout* body() const { return layout_; }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    Style style;
    QVBoxLayout* layout_;
};

// Table cells: status pills, two-line cells, selected-row accent, roomy rows.
class TableDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};

// Dark rounded notification at the bottom of the window, with an optional action (e.g. Undo).
class Toast : public QFrame {
public:
    explicit Toast(QWidget* parent);
    void showMessage(const QString& text, const QString& actionText = QString(), std::function<void()> action = {});
    void reposition();
protected:
    void paintEvent(QPaintEvent*) override;
private:
    QLabel* text;
    QPushButton* actionButton;
    QTimer timer;
    std::function<void()> act;
};

// Modal form: title, subtitle, fields with labels above, inline error, Cancel / OK.
class FormDialog : public QDialog {
public:
    FormDialog(const QString& title, const QString& subtitle, const QString& okText, QWidget* parent);
    void addField(const QString& label, QWidget* field, int row, int col, int colSpan = 1);
    void setError(const QString& message);
    void onSubmit(std::function<bool()> handler) { submit = std::move(handler); }  // true closes the dialog
private:
    QGridLayout* grid;
    QLabel* error;
    std::function<bool()> submit;
};
