// theme.h - Qt stylesheet for the light blue look.
#pragma once
#include <QString>

inline QString appStyleSheet() {
    return QStringLiteral(R"QSS(
* {
    font-family: "Segoe UI", "Inter", "DM Sans", "Noto Sans", "DejaVu Sans";
    font-size: 10pt;
    color: #1e293b;
}
QMainWindow, QWidget#canvas { background: #f4f7fc; }
QToolTip { background: #0f172a; color: #ffffff; border: none; padding: 6px 8px; }

QFrame#sidebar { background: #ffffff; border-right: 1px solid #e6ebf3; }
QFrame#sideCard { background: #f4f7fc; border-radius: 14px; }

QLabel { background: transparent; }
QLabel#brand { font-size: 13.5pt; font-weight: 800; color: #0f172a; }
QLabel#brandSub { color: #64748b; font-size: 8.8pt; }
QLabel#navSection { color: #94a3b8; font-size: 8pt; font-weight: 700; }
QLabel#pageTitle { font-size: 21pt; font-weight: 800; color: #0f172a; }
QLabel#pageSubtitle { color: #64748b; font-size: 10.5pt; }
QLabel#cardTitle { font-size: 11.5pt; font-weight: 700; color: #0f172a; }
QLabel#cardSubtitle { color: #64748b; font-size: 9pt; }
QLabel#heroTitle { color: #ffffff; font-size: 12.5pt; font-weight: 700; }
QLabel#heroSub { color: rgba(255, 255, 255, 0.80); font-size: 9.5pt; }
QLabel#heroBig { color: #ffffff; font-size: 20pt; font-weight: 800; }
QLabel#heroCaption { color: rgba(255, 255, 255, 0.75); font-size: 8.5pt; font-weight: 700; }
QLabel#muted { color: #64748b; }
QLabel#faint { color: #94a3b8; font-size: 9pt; }
QLabel#fieldLabel { color: #475569; font-size: 9pt; font-weight: 600; }
QLabel#detailKey { color: #64748b; font-size: 9pt; }
QLabel#detailValue { color: #0f172a; font-size: 10pt; font-weight: 600; }
QLabel#bigId { font-size: 19pt; font-weight: 800; color: #0f172a; }
QLabel#bodyText { color: #334155; font-size: 10pt; }
QLabel#clock {
    color: #1d4ed8; background: #eaf1ff; border-radius: 10px; padding: 0 14px; font-weight: 700;
    font-family: "Consolas", "DejaVu Sans Mono", monospace;
}
QLabel#emptyState { color: #94a3b8; font-size: 10.5pt; }
QLabel#dialogTitle { font-size: 14pt; font-weight: 800; color: #0f172a; }
QLabel#dialogText { color: #475569; font-size: 10pt; }
QLabel#formError { color: #b91c1c; background: #fef2f2; border: 1px solid #fecaca; border-radius: 8px; padding: 9px 12px; }
QLabel#sideName { font-weight: 700; color: #0f172a; }
QLabel#sideDetail { color: #64748b; font-size: 8.8pt; }
QLabel#statusOk { color: #15803d; font-size: 8.8pt; font-weight: 600; }

QLineEdit, QComboBox {
    background: #ffffff; border: 1px solid #dbe3ef; border-radius: 10px; padding: 8px 12px; min-height: 20px;
    selection-background-color: #bfdbfe; selection-color: #0f172a;
}
QLineEdit:hover, QComboBox:hover { border: 1px solid #bcd0ee; }
QLineEdit:focus, QComboBox:focus { border: 1px solid #2563eb; }
QLineEdit:disabled, QComboBox:disabled { background: #f1f5f9; color: #64748b; }
QComboBox::drop-down { border: none; width: 30px; }
QComboBox::down-arrow { image: url(:/icons/arrow-down.png); width: 12px; height: 12px; }
QComboBox QAbstractItemView {
    background: #ffffff; border: 1px solid #dbe3ef; padding: 6px; outline: none;
    selection-background-color: #eaf1ff; selection-color: #1d4ed8;
}
QComboBox QLineEdit { border: none; padding: 0; background: transparent; }

QPushButton {
    border-radius: 10px; padding: 9px 16px; font-weight: 600;
    background: #ffffff; border: 1px solid #dbe3ef; color: #1e293b;
}
QPushButton:hover { background: #f8fafc; border: 1px solid #bcd0ee; }
QPushButton:pressed { background: #eef2f7; }
QPushButton:disabled { color: #a8b3c4; background: #f8fafc; border: 1px solid #e6ebf3; }
QPushButton#primary { background: #2563eb; border: 1px solid #2563eb; color: #ffffff; }
QPushButton#primary:hover { background: #1d4ed8; border: 1px solid #1d4ed8; }
QPushButton#primary:pressed { background: #1e40af; }
QPushButton#danger { background: #ffffff; border: 1px solid #fecaca; color: #dc2626; }
QPushButton#danger:hover { background: #fef2f2; }
QPushButton#danger[role="dialogOk"] { background: #dc2626; border: 1px solid #dc2626; color: #ffffff; }
QPushButton#danger[role="dialogOk"]:hover { background: #b91c1c; }
QPushButton#ghost { background: transparent; border: 1px solid transparent; color: #475569; }
QPushButton#ghost:hover { background: #eef2f7; }
QPushButton#onHero { background: #ffffff; border: none; color: #1d4ed8; padding: 10px 18px; }
QPushButton#onHero:hover { background: #eff6ff; }
QPushButton#navButton {
    text-align: left; padding: 10px 14px; border: none; border-radius: 10px;
    background: transparent; color: #475569; font-weight: 600;
}
QPushButton#navButton:hover { background: #f4f7fc; color: #0f172a; }
QPushButton#navButton:checked { background: #eaf1ff; color: #1d4ed8; }
QPushButton#toastAction { background: transparent; border: none; color: #93c5fd; font-weight: 700; padding: 4px 8px; }
QPushButton#toastAction:hover { color: #ffffff; background: transparent; }

QTableWidget { background: transparent; border: none; gridline-color: transparent; outline: none; }
QHeaderView { background: transparent; }
QHeaderView::section {
    background: transparent; color: #94a3b8; border: none; border-bottom: 1px solid #e6ebf3;
    padding: 10px 18px; font-weight: 700; font-size: 8.5pt;
}
QTableCornerButton::section { background: transparent; border: none; }

QScrollArea { background: transparent; border: none; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #d5ddea; border-radius: 4px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: #b6c3d8; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: #d5ddea; border-radius: 4px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; background: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QCheckBox { spacing: 10px; color: #475569; font-weight: 600; }
QCheckBox::indicator { width: 36px; height: 20px; }
QCheckBox::indicator:unchecked { image: url(:/icons/switch-off.png); }
QCheckBox::indicator:checked { image: url(:/icons/switch-on.png); }

QDialog#appDialog { background: #ffffff; }
QMessageBox { background: #ffffff; }
)QSS");
}
