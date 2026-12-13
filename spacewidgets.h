// spacewidgets.h - custom painted widgets.
// None of these widgets keep a copy of the fleet data: each one is given a callback
// ("source") and walks the controller's data structures every time it paints.
#pragma once
#include <QElapsedTimer>
#include <QPointF>
#include <QString>
#include <QWidget>
#include <functional>

#include "uikit.h"

// Blue planet logo for the sidebar.
class LogoWidget : public QWidget {
public:
    explicit LogoWidget(QWidget* parent = nullptr);
protected:
    void paintEvent(QPaintEvent*) override;
};

// Key figure card: label, big value, caption, icon tile, optional progress bar.
class StatCard : public QWidget {
public:
    StatCard(const QString& title, Ui::Glyph glyph, const QColor& accent, QWidget* parent = nullptr);
    void setValue(const QString& value, const QString& caption, int progress = -1);
protected:
    void paintEvent(QPaintEvent*) override;
private:
    QString title, value, caption;
    Ui::Glyph glyph;
    QColor accent;
    int progress = -1;
};

// Live constellation: Earth, Moon, orbit rings and a moving dot per satellite.
// Drawn on the blue hero card, so it paints no background of its own.
class OrbitView : public QWidget {
public:
    using Visitor = std::function<void(const QString& id, int orbit, int status)>;
    using Source = std::function<void(const Visitor&)>;
    explicit OrbitView(QWidget* parent = nullptr);
    void setSource(Source s) { source = std::move(s); }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    Source source;
    QElapsedTimer clock;
    QPointF stars[70];
};

// Horizontal bar chart.
class BarChart : public QWidget {
public:
    using Visitor = std::function<void(const QString& label, int value, const QColor& color)>;
    using Source = std::function<void(const Visitor&)>;
    explicit BarChart(QWidget* parent = nullptr);
    void setSource(Source s) { source = std::move(s); update(); }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    Source source;
};

// Vertical timeline of recent events.
class FeedView : public QWidget {
public:
    using Visitor = std::function<void(const QString& title, const QString& detail, const QString& time, const QColor& color)>;
    using Source = std::function<void(const Visitor&)>;
    explicit FeedView(QWidget* parent = nullptr);
    void setSource(Source s) { source = std::move(s); update(); }
    void setEmptyText(const QString& t) { emptyText = t; }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    Source source;
    QString emptyText = "Nothing here yet.";
};

// Route / scan result as a vertical list of stops.
class StepsView : public QWidget {
public:
    using Visitor = std::function<void(const QString& title, const QString& detail, bool highlight)>;
    using Source = std::function<void(const Visitor&)>;
    explicit StepsView(QWidget* parent = nullptr);
    void setSource(Source s) { source = std::move(s); update(); }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    Source source;
};

// Shift rotation wheel: operators around a ring, arrows to the next one.
class RingView : public QWidget {
public:
    using Visitor = std::function<void(const QString& name, int shift, bool onDuty)>;
    using Source = std::function<void(const Visitor&)>;   // walks the rotation in order
    explicit RingView(QWidget* parent = nullptr);
    void setSource(Source s) { source = std::move(s); update(); }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    Source source;
};

// Network map: ground stations at the bottom, satellites in altitude bands.
class NetworkView : public QWidget {
public:
    using NodeVisitor = std::function<void(const QString& name, bool station, int orbit, int status)>;
    using LinkVisitor = std::function<void(const QString& a, const QString& b, int ms)>;
    using HighlightVisitor = std::function<void(const QString& name, int value)>;
    explicit NetworkView(QWidget* parent = nullptr);
    void setSources(std::function<void(const NodeVisitor&)> n, std::function<void(const LinkVisitor&)> l,
                    std::function<int(const HighlightVisitor&)> h) {
        nodes = std::move(n); links = std::move(l); highlight = std::move(h);
    }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    std::function<void(const NodeVisitor&)> nodes;
    std::function<void(const LinkVisitor&)> links;
    std::function<int(const HighlightVisitor&)> highlight;   // returns 0 none, 1 route, 2 reach, 3 trace
};

// Index inspector: draws the satellite ID index tree and a search path.
class AvlTreeView : public QWidget {
public:
    using NodeVisitor = std::function<void(const QString& key, int status, int depth, int x, int lx, int rx, int balance)>;
    using Source = std::function<void(const NodeVisitor&)>;
    using PathSource = std::function<void(const QString& key, const std::function<void(const QString&)>&)>;
    explicit AvlTreeView(QWidget* parent = nullptr);
    void setSources(Source nodes, PathSource path) { source = std::move(nodes); pathSource = std::move(path); }
    void setHighlight(const QString& key, bool found) { target = key; targetFound = found; update(); }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    Source source;
    PathSource pathSource;
    QString target;
    bool targetFound = false;
};

// Gradient circle with initials.
class AvatarWidget : public QWidget {
public:
    explicit AvatarWidget(int size, bool onDark = false, QWidget* parent = nullptr);
    void setName(const QString& name);
protected:
    void paintEvent(QPaintEvent*) override;
private:
    QString initials;
    bool onDark;
};
