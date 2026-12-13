// mainwindow.cpp - builds the pages and connects every action to the controller.
#include "mainwindow.h"

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include "spacewidgets.h"
#include "uikit.h"

// ================================================================== helpers

namespace {

QString qs(const std::string& s) { return QString::fromStdString(s); }
std::string ss(const QString& s) { return s.toStdString(); }

const char* const PAGE_TITLES[] = {"Overview", "Satellites", "Mission log", "Duty roster", "Commands", "Network",
                                   "Index inspector"};
const char* const PAGE_SUBTITLES[] = {
    "A live look at your fleet, your crew and the uplinks waiting to go out.",
    "Every spacecraft under mission control.",
    "Everything that has happened, in the order it happened.",
    "Who is on console now, and who takes over next.",
    "Commands go out first come, first served, over the fastest available route.",
    "Ground stations, satellites and the links between them.",
    "Developer view of the satellite ID index. Press Ctrl+I to open it, or pick any page to leave."};

QLabel* label(const QString& text, const char* name) {
    auto* l = new QLabel(text);
    l->setObjectName(name);
    return l;
}

QPushButton* button(const QString& text, const char* kind, Ui::Glyph g, bool withIcon = true) {
    auto* b = new QPushButton(text);
    b->setObjectName(kind);
    b->setCursor(Qt::PointingHandCursor);
    if (withIcon) {
        QColor c = QString(kind) == "primary" ? Qt::white
                 : QString(kind) == "danger"  ? Theme::Danger
                 : QString(kind) == "onHero"  ? Theme::BlueDark
                                              : Theme::Text;
        b->setIcon(Ui::icon(g, c, 16));
        b->setIconSize(QSize(16, 16));
    }
    return b;
}

QPushButton* iconButton(Ui::Glyph g, const QString& tip) {
    auto* b = new QPushButton;
    b->setIcon(Ui::icon(g, Theme::Text, 18));
    b->setIconSize(QSize(18, 18));
    b->setToolTip(tip);
    b->setCursor(Qt::PointingHandCursor);
    b->setFixedSize(44, 40);
    return b;
}

QLineEdit* searchField(const QString& placeholder) {
    auto* e = new QLineEdit;
    e->setPlaceholderText(placeholder);
    e->setClearButtonEnabled(true);
    e->addAction(Ui::icon(Ui::Search, Theme::Faint, 16), QLineEdit::LeadingPosition);
    return e;
}

// Title + optional subtitle; the caller can add buttons to the right.
QHBoxLayout* headerRow(const QString& title, const QString& subtitle = QString()) {
    auto* h = new QHBoxLayout;
    h->setSpacing(10);
    auto* v = new QVBoxLayout;
    v->setSpacing(3);
    v->addWidget(label(title, "cardTitle"));
    if (!subtitle.isEmpty()) {
        auto* s = label(subtitle, "cardSubtitle");
        s->setWordWrap(true);
        v->addWidget(s);
    }
    h->addLayout(v, 1);
    return h;
}

QTableWidget* makeTable(const QStringList& headers, int stretchColumn) {
    auto* t = new QTableWidget(0, headers.size());
    QStringList up;
    for (const QString& h : headers) up << h.toUpper();
    t->setHorizontalHeaderLabels(up);
    t->setItemDelegate(new TableDelegate(t));
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    t->verticalHeader()->setDefaultSectionSize(58);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setShowGrid(false);
    t->setWordWrap(false);
    t->setFocusPolicy(Qt::NoFocus);
    t->setMouseTracking(true);
    t->setFrameShape(QFrame::NoFrame);
    t->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    t->setCursor(Qt::PointingHandCursor);
    QHeaderView* h = t->horizontalHeader();
    h->setHighlightSections(false);
    h->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    h->setSectionResizeMode(QHeaderView::ResizeToContents);
    h->setStretchLastSection(false);
    h->setSectionResizeMode(stretchColumn, QHeaderView::Stretch);
    return t;
}

QTableWidgetItem* textItem(const QString& text, const QColor& fg = QColor(), bool bold = false) {
    auto* it = new QTableWidgetItem(text);
    if (fg.isValid()) it->setForeground(fg);
    if (bold) {
        QFont f = it->font();
        f.setBold(true);
        it->setFont(f);
    }
    return it;
}

QTableWidgetItem* pillItem(const QString& text, const QColor& color) {
    auto* it = new QTableWidgetItem(text);
    it->setData(Ui::PillRole, color);
    return it;
}

QTableWidgetItem* twoLineItem(const QString& title, const QString& subtitle) {
    auto* it = new QTableWidgetItem(title);
    it->setData(Ui::SubtitleRole, subtitle);
    return it;
}

QString pillCss(const QColor& c) {
    return QString("background: rgba(%1,%2,%3,0.12); color: %4; border-radius: 12px; padding: 5px 12px; font-weight: 700;")
        .arg(c.red()).arg(c.green()).arg(c.blue()).arg(c.darker(118).name());
}

QWidget* detailRow(const QString& key, QLabel*& value) {
    auto* w = new QWidget;
    auto* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 8, 0, 8);
    h->addWidget(label(key, "detailKey"));
    h->addStretch();
    value = label("", "detailValue");
    h->addWidget(value);
    return w;
}

QFrame* divider() {
    auto* f = new QFrame;
    f->setFixedHeight(1);
    f->setStyleSheet("background: #e6ebf3;");
    return f;
}

using Walker = std::function<void(const std::function<void(const QString&)>&)>;

void refill(QComboBox* box, const Walker& walk) {
    const QString keep = box->currentText();
    QSignalBlocker block(box);
    box->clear();
    walk([&](const QString& s) { box->addItem(s); });
    int idx = keep.isEmpty() ? -1 : box->findText(keep);
    if (idx >= 0) box->setCurrentIndex(idx);
    else if (!keep.isEmpty() && box->isEditable()) box->setEditText(keep);
    else if (box->count() > 0) box->setCurrentIndex(0);
}

QComboBox* combo(bool editable = false) {
    auto* c = new QComboBox;
    c->setEditable(editable);
    c->setInsertPolicy(QComboBox::NoInsert);
    c->setCursor(Qt::PointingHandCursor);
    return c;
}

QWidget* field(const QString& name, QWidget* w) {
    auto* box = new QWidget;
    auto* v = new QVBoxLayout(box);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(6);
    v->addWidget(label(name, "fieldLabel"));
    v->addWidget(w);
    return box;
}

QString plural(int n, const QString& word) { return QString("%1 %2%3").arg(n).arg(word).arg(n == 1 ? "" : "s"); }

} // namespace

// ================================================================== construction

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Orbit Control");
    setWindowIcon(QIcon(":/icons/app.png"));
    fc.loadSampleData();

    auto* canvas = new QWidget;
    canvas->setObjectName("canvas");
    setCentralWidget(canvas);
    auto* root = new QHBoxLayout(canvas);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(buildSidebar());

    auto* main = new QWidget;
    auto* mv = new QVBoxLayout(main);
    mv->setContentsMargins(30, 26, 30, 18);
    mv->setSpacing(18);
    mv->addWidget(buildHeader());
    pages = new QStackedWidget;
    pages->addWidget(buildOverview());
    pages->addWidget(buildSatellites());
    pages->addWidget(buildLog());
    pages->addWidget(buildRoster());
    pages->addWidget(buildCommands());
    pages->addWidget(buildNetwork());
    pages->addWidget(buildInspector());
    mv->addWidget(pages, 1);
    root->addWidget(main, 1);
    toast = new Toast(canvas);

    // ---- painted views get callbacks into the controller (no copies of the data)
    orbitView->setSource([this](const OrbitView::Visitor& v) {
        fc.forEachSatellite([&](const Satellite& s) { v(qs(s.id), int(s.orbit), int(s.status)); });
    });
    feed->setSource([this](const FeedView::Visitor& v) {
        fc.forEachRecentLog(5, [&](const LogEntry& e) {
            v(qs(e.type) + "  ·  " + qs(e.satId), qs(e.note), qs(e.timestamp).mid(5, 11), Theme::eventColor(qs(e.type)));
        });
    });
    orbitChart->setSource([this](const BarChart::Visitor& v) {
        const char* label[] = {"Low Earth", "Sun-synchronous", "Medium Earth", "Geostationary", "Lunar"};
        for (int o = 0; o < ORBIT_COUNT; ++o) v(label[o], fc.countByOrbit(Orbit(o)), Theme::Blue);
    });
    statusChart->setSource([this](const BarChart::Visitor& v) {
        for (int s = 0; s < STATUS_COUNT; ++s)
            v(statusName(SatStatus(s)), fc.countByStatus(SatStatus(s)), Theme::statusColor(s));
    });
    ringView->setSource([this](const RingView::Visitor& v) {
        bool first = true;
        fc.forEachOperatorFromDuty([&](const Operator& o) {
            v(qs(o.name), int(o.shift), first);
            first = false;
        });
    });
    sentFeed->setEmptyText("No commands sent yet.");
    sentFeed->setSource([this](const FeedView::Visitor& v) {
        int shown = 0;
        fc.forEachLog(true, "", [&](const LogEntry& e) {
            if (e.type != "Command" || shown >= 6) return;
            ++shown;
            QString note = qs(e.note);
            v(qs(e.satId), note.section(QString::fromUtf8(" \u00b7 sent by "), 0, 0), qs(e.timestamp).mid(5, 11), Theme::eventColor("Command"));
        });
    });
    netView->setSources(
        [this](const NetworkView::NodeVisitor& v) {
            fc.forEachNode([&](const std::string& name, bool station, int, bool) {
                int orbit = 0, status = 0;
                Satellite s;
                if (!station && fc.getSatellite(name, s)) { orbit = int(s.orbit); status = int(s.status); }
                v(qs(name), station, orbit, status);
            });
        },
        [this](const NetworkView::LinkVisitor& v) {
            fc.forEachLink([&](const std::string& a, const std::string& b, int ms) { v(qs(a), qs(b), ms); });
        },
        [this](const NetworkView::HighlightVisitor& v) {
            fc.forEachHighlight([&](const std::string& n, int val) { v(qs(n), val); });
            return fc.highlightMode();
        });
    routeSteps->setSource([this](const StepsView::Visitor& v) {
        const int mode = fc.highlightMode();
        int total = 0;
        fc.forEachHighlight([&](const std::string&, int) { ++total; });
        int i = 0, prev = 0;
        fc.forEachHighlight([&](const std::string& n, int val) {
            QString detail;
            if (mode == 1) detail = i == 0 ? QString("start") : QString("+%1 ms").arg(val - prev);
            else if (mode == 2) detail = val == 0 ? QString("start") : plural(val, "hop");
            else detail = QString("#%1").arg(val + 1);
            v(qs(n), detail, i == 0 || (mode == 1 && i == total - 1));
            prev = val;
            ++i;
        });
    });
    treeView->setSources(
        [this](const AvlTreeView::NodeVisitor& v) {
            fc.forEachIndexNode([&](const std::string& k, SatStatus st, int d, int x, int lx, int rx, int b) {
                v(qs(k), int(st), d, x, lx, rx, b);
            });
        },
        [this](const QString& key, const std::function<void(const QString&)>& v) {
            fc.forEachIndexPath(ss(key), [&](const std::string& k) { v(qs(k)); });
        });

    auto* inspect = new QShortcut(QKeySequence("Ctrl+I"), this);
    connect(inspect, &QShortcut::activated, this, [this] { showPage(6); });

    refreshAll();
    routeFrom->setCurrentText("Islamabad-GS");
    routeTo->setCurrentText("ICUBE-Q");
    showPage(0);
    setMinimumSize(1180, 720);
    resize(1480, 920);
}

void MainWindow::resizeEvent(QResizeEvent* e) {
    QMainWindow::resizeEvent(e);
    if (toast) toast->reposition();
}

void MainWindow::showPage(int index) {
    if (index < 0 || index >= pages->count()) return;
    pages->setCurrentIndex(index);
    if (QAbstractButton* b = navGroup->button(index)) {
        b->setChecked(true);
    } else {
        navGroup->setExclusive(false);
        for (QAbstractButton* nb : navGroup->buttons()) nb->setChecked(false);
        navGroup->setExclusive(true);
    }
    pageTitle->setText(PAGE_TITLES[index]);
    pageSubtitle->setText(PAGE_SUBTITLES[index]);
}

bool MainWindow::handle(const Result& r, bool offerUndo) {
    if (r.ok) {
        if (offerUndo && fc.canUndo()) toast->showMessage(qs(r.message), "Undo", [this] { doUndo(); });
        else toast->showMessage(qs(r.message));
    } else {
        Ui::alert(this, "Heads up", qs(r.message));
    }
    return r.ok;
}

// ================================================================== shell

QWidget* MainWindow::buildSidebar() {
    auto* side = new QFrame;
    side->setObjectName("sidebar");
    side->setFixedWidth(252);
    auto* v = new QVBoxLayout(side);
    v->setContentsMargins(20, 26, 20, 22);
    v->setSpacing(4);

    auto* brand = new QHBoxLayout;
    brand->setSpacing(12);
    brand->addWidget(new LogoWidget);
    auto* bt = new QVBoxLayout;
    bt->setSpacing(0);
    bt->addWidget(label("Orbit Control", "brand"));
    bt->addWidget(label("Mission operations", "brandSub"));
    brand->addLayout(bt);
    brand->addStretch();
    v->addLayout(brand);
    v->addSpacing(34);
    v->addWidget(label("MENU", "navSection"));
    v->addSpacing(6);

    struct Item { const char* text; Ui::Glyph glyph; };
    const Item items[] = {{"Overview", Ui::Grid}, {"Satellites", Ui::Satellite}, {"Mission log", Ui::List},
                          {"Duty roster", Ui::People}, {"Commands", Ui::Send}, {"Network", Ui::Network}};
    navGroup = new QButtonGroup(this);
    navGroup->setExclusive(true);
    for (int i = 0; i < 6; ++i) {
        auto* b = new QPushButton(QString("   ") + items[i].text);
        b->setObjectName("navButton");
        b->setIcon(Ui::navIcon(items[i].glyph));
        b->setIconSize(QSize(20, 20));
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        navGroup->addButton(b, i);
        v->addWidget(b);
    }
    connect(navGroup, &QButtonGroup::idClicked, this, &MainWindow::showPage);
    v->addStretch();

    auto* card = new QFrame;
    card->setObjectName("sideCard");
    auto* ch = new QHBoxLayout(card);
    ch->setContentsMargins(14, 12, 14, 12);
    ch->setSpacing(12);
    sideAvatar = new AvatarWidget(40);
    ch->addWidget(sideAvatar);
    auto* ct = new QVBoxLayout;
    ct->setSpacing(1);
    sideName = label("", "sideName");
    sideDetail = label("", "sideDetail");
    ct->addWidget(sideName);
    ct->addWidget(sideDetail);
    ch->addLayout(ct, 1);
    v->addWidget(card);
    v->addSpacing(12);
    auto* ok = label("●  All ground stations online", "statusOk");
    v->addWidget(ok);
    return side;
}

QWidget* MainWindow::buildHeader() {
    auto* w = new QWidget;
    auto* h = new QHBoxLayout(w);
    h->setContentsMargins(6, 0, 6, 0);
    h->setSpacing(14);
    auto* titles = new QVBoxLayout;
    titles->setSpacing(4);
    pageTitle = label("", "pageTitle");
    pageSubtitle = label("", "pageSubtitle");
    titles->addWidget(pageTitle);
    titles->addWidget(pageSubtitle);
    h->addLayout(titles, 1);

    findBox = searchField("Find a satellite by ID");
    findBox->setFixedWidth(270);
    findBox->setFixedHeight(40);
    connect(findBox, &QLineEdit::returnPressed, this, &MainWindow::findSatellite);
    h->addWidget(findBox);

    clockLabel = label("", "clock");
    clockLabel->setFixedHeight(40);
    h->addWidget(clockLabel);
    auto tick = [this] { clockLabel->setText("UTC  " + QDateTime::currentDateTimeUtc().toString("HH:mm:ss")); };
    tick();
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, tick);
    timer->start(1000);
    return w;
}

void MainWindow::findSatellite() {
    const QString id = findBox->text().trimmed().toUpper();
    Satellite s;
    int steps = 0;
    Result r = fc.findInIndex(ss(id), s, steps);          // O(log n) lookup in the ID index
    if (!r.ok) {
        Ui::alert(this, "Heads up", qs(r.message));
        return;
    }
    findBox->clear();
    satSearch->clear();
    selectedSat = qs(s.id);
    showPage(1);
    refreshSatellites();
}

// ================================================================== Overview

QWidget* MainWindow::buildOverview() {
    auto* page = new QWidget;
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(4);

    auto* kpis = new QHBoxLayout;
    kpis->setSpacing(4);
    kFleet = new StatCard("Satellites", Ui::Satellite, Theme::Blue);
    kHealth = new StatCard("Operational", Ui::Check, Theme::Active);
    kQueue = new StatCard("Uplinks waiting", Ui::Send, QColor("#6366f1"));
    kEvents = new StatCard("Mission events", Ui::List, Theme::Sky);
    for (StatCard* c : {kFleet, kHealth, kQueue, kEvents}) kpis->addWidget(c);
    v->addLayout(kpis);

    auto* row = new QHBoxLayout;
    row->setSpacing(4);
    auto* hero = new Card(Card::Hero);
    auto* hh = new QHBoxLayout;
    auto* ht = new QVBoxLayout;
    ht->setSpacing(3);
    ht->addWidget(label("Live constellation", "heroTitle"));
    ht->addWidget(label("Every tracked satellite on its orbit, updated in real time", "heroSub"));
    hh->addLayout(ht, 1);
    hero->body()->addLayout(hh);
    orbitView = new OrbitView;
    hero->body()->addWidget(orbitView, 1);
    row->addWidget(hero, 1);

    auto* right = new QWidget;
    right->setFixedWidth(392);
    auto* rv = new QVBoxLayout(right);
    rv->setContentsMargins(0, 0, 0, 0);
    rv->setSpacing(4);

    auto* duty = new Card;
    auto* dh = headerRow("On duty");
    auto* rosterLink = button("Roster", "ghost", Ui::Next);
    rosterLink->setLayoutDirection(Qt::RightToLeft);
    connect(rosterLink, &QPushButton::clicked, this, [this] { showPage(3); });
    dh->addWidget(rosterLink);
    duty->body()->addLayout(dh);
    auto* person = new QHBoxLayout;
    person->setSpacing(16);
    dutyAvatar = new AvatarWidget(58);
    person->addWidget(dutyAvatar);
    auto* pt = new QVBoxLayout;
    pt->setSpacing(2);
    dutyName = label("", "cardTitle");
    dutyDetail = label("", "muted");
    dutyNext = label("", "faint");
    pt->addWidget(dutyName);
    pt->addWidget(dutyDetail);
    pt->addWidget(dutyNext);
    person->addLayout(pt, 1);
    duty->body()->addLayout(person);
    rv->addWidget(duty);

    auto* activity = new Card;
    auto* ah = headerRow("Recent activity");
    auto* logLink = button("Mission log", "ghost", Ui::Next);
    logLink->setLayoutDirection(Qt::RightToLeft);
    connect(logLink, &QPushButton::clicked, this, [this] { showPage(2); });
    ah->addWidget(logLink);
    activity->body()->addLayout(ah);
    activity->body()->addSpacing(4);
    feed = new FeedView;
    activity->body()->addWidget(feed, 1);
    rv->addWidget(activity, 1);

    row->addWidget(right);
    v->addLayout(row, 1);
    return page;
}

// ================================================================== Satellites

QWidget* MainWindow::buildSatellites() {
    auto* listCard = new Card;
    auto* tools = new QHBoxLayout;
    tools->setSpacing(10);
    satSearch = searchField("Search by ID or name");
    satSearch->setFixedWidth(280);
    satSort = combo();
    satSort->addItems({"Sort by ID", "Sort by name", "Sort by launch year", "Sort by orbit", "Sort by status"});
    satSort->setCurrentIndex(-1);
    satSort->setPlaceholderText("Sort…");
    satCount = label("", "faint");
    undoButton = button("Undo", "ghost", Ui::Undo);
    auto* addB = button("Add satellite", "primary", Ui::Plus);
    tools->addWidget(satSearch);
    tools->addSpacing(4);
    tools->addWidget(satSort);
    tools->addStretch();
    tools->addWidget(satCount);
    tools->addWidget(undoButton);
    tools->addWidget(addB);
    listCard->body()->addLayout(tools);
    listCard->body()->addSpacing(6);
    satTable = makeTable({"Satellite", "Orbit", "Launched", "Status", "Events"}, 0);
    listCard->body()->addWidget(satTable, 1);
    satEmpty = label("", "emptyState");
    satEmpty->setAlignment(Qt::AlignCenter);
    listCard->body()->addWidget(satEmpty, 1);

    auto* panel = new Card;
    panel->setFixedWidth(372);
    satPanel = new QStackedWidget;
    // summary (nothing selected)
    auto* summary = new QWidget;
    auto* sv = new QVBoxLayout(summary);
    sv->setContentsMargins(0, 0, 0, 0);
    sv->setSpacing(10);
    sv->addLayout(headerRow("Fleet at a glance", "Select a satellite in the list to see its details."));
    sv->addSpacing(12);
    sv->addWidget(label("BY ORBIT", "navSection"));
    orbitChart = new BarChart;
    orbitChart->setMinimumHeight(170);
    sv->addWidget(orbitChart);
    sv->addSpacing(14);
    sv->addWidget(label("BY STATUS", "navSection"));
    statusChart = new BarChart;
    statusChart->setMinimumHeight(104);
    sv->addWidget(statusChart);
    sv->addStretch();
    satPanel->addWidget(summary);
    // detail (one satellite selected)
    auto* detail = new QWidget;
    auto* dv = new QVBoxLayout(detail);
    dv->setContentsMargins(0, 0, 0, 0);
    dv->setSpacing(6);
    auto* top = new QHBoxLayout;
    top->addWidget(label("SATELLITE", "navSection"));
    top->addStretch();
    auto* close = iconButton(Ui::Prev, "Back to fleet summary");
    close->setObjectName("ghost");
    close->setFixedSize(34, 30);
    top->addWidget(close);
    dv->addLayout(top);
    dId = label("", "bigId");
    dName = label("", "muted");
    dName->setWordWrap(true);
    dv->addWidget(dId);
    dv->addWidget(dName);
    dv->addSpacing(8);
    auto* pillRow = new QHBoxLayout;
    dStatus = new QLabel;
    pillRow->addWidget(dStatus);
    pillRow->addStretch();
    dv->addLayout(pillRow);
    dv->addSpacing(16);
    dv->addWidget(divider());
    dv->addWidget(detailRow("Orbit", dOrbit));
    dv->addWidget(detailRow("Launched", dYear));
    dv->addWidget(detailRow("Events logged", dEvents));
    dv->addWidget(detailRow("Commands waiting", dCommands));
    dv->addWidget(detailRow("Network links", dLinks));
    dv->addWidget(divider());
    dv->addStretch();
    auto* actions = new QHBoxLayout;
    actions->setSpacing(10);
    auto* editB = button("Edit", "", Ui::Edit);
    auto* delB = button("Delete", "danger", Ui::Trash);
    actions->addWidget(editB, 1);
    actions->addWidget(delB, 1);
    dv->addLayout(actions);
    satPanel->addWidget(detail);
    panel->body()->addWidget(satPanel, 1);

    connect(addB, &QPushButton::clicked, this, [this] { openSatelliteDialog(false); });
    connect(editB, &QPushButton::clicked, this, [this] { openSatelliteDialog(true); });
    connect(delB, &QPushButton::clicked, this, &MainWindow::deleteSelectedSatellite);
    connect(undoButton, &QPushButton::clicked, this, &MainWindow::doUndo);
    connect(close, &QPushButton::clicked, this, [this] {
        selectedSat.clear();
        refreshSatellites();
    });
    connect(satSearch, &QLineEdit::textChanged, this, [this] { refreshSatellites(); });
    connect(satSort, qOverload<int>(&QComboBox::activated), this, [this](int key) {
        handle(fc.sortRegistry(key));                    // merge sort on the registry list
        refreshAll();
    });
    connect(satTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        selectedSat = satTable->item(row, 0)->data(Ui::KeyRole).toString();
        refreshSatellites();
    });

    auto* page = new QWidget;
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(4);
    h->addWidget(listCard, 1);
    h->addWidget(panel);
    return page;
}

void MainWindow::openSatelliteDialog(bool edit) {
    Satellite cur;
    if (edit && !fc.getSatellite(ss(selectedSat), cur)) {
        Ui::alert(this, "Heads up", fc.satelliteCount() == 0 ? "The list is empty." : "Select a satellite first.");
        return;
    }
    FormDialog d(edit ? "Edit " + selectedSat : "Add a satellite",
                 edit ? "Change the details below. The ID stays the same."
                      : "New satellites appear in the live constellation straight away.",
                 edit ? "Save changes" : "Add satellite", this);
    auto* id = new QLineEdit;
    id->setPlaceholderText("e.g. PRSS-2");
    auto* year = new QLineEdit;
    year->setPlaceholderText(QString("1957 – %1").arg(FleetController::currentYear()));
    auto* name = new QLineEdit;
    name->setPlaceholderText("Full name");
    auto* orbit = combo();
    orbit->addItems({"LEO · Low Earth", "SSO · Sun-synchronous", "MEO · Medium Earth",
                     "GEO · Geostationary", "Lunar"});
    auto* status = combo();
    for (int s = 0; s < STATUS_COUNT; ++s) status->addItem(statusName(SatStatus(s)));
    d.addField("Satellite ID", id, 0, 0);
    d.addField("Launch year", year, 0, 1);
    d.addField("Name", name, 1, 0, 2);
    d.addField("Orbit", orbit, 2, 0);
    d.addField("Status", status, 2, 1);
    if (edit) {
        id->setText(qs(cur.id));
        id->setEnabled(false);
        name->setText(qs(cur.name));
        year->setText(QString::number(cur.launchYear));
        orbit->setCurrentIndex(int(cur.orbit));
        status->setCurrentIndex(int(cur.status));
    }
    Result result{false, ""};
    d.onSubmit([&] {
        result = edit ? fc.updateSatellite(ss(id->text()), ss(name->text()), Orbit(orbit->currentIndex()),
                                           ss(year->text()), SatStatus(status->currentIndex()))
                      : fc.addSatellite(ss(id->text()), ss(name->text()), Orbit(orbit->currentIndex()),
                                        ss(year->text()), SatStatus(status->currentIndex()));
        d.setError(result.ok ? QString() : qs(result.message));
        return result.ok;
    });
    if (d.exec() != QDialog::Accepted) return;
    selectedSat = id->text().trimmed().toUpper();
    refreshAll();
    handle(result, true);
}

void MainWindow::deleteSelectedSatellite() {
    if (fc.satelliteCount() == 0) { handle(fc.deleteSatellite("")); return; }
    if (selectedSat.isEmpty() || !fc.satelliteExists(ss(selectedSat))) {
        Ui::alert(this, "Heads up", "Select a satellite first.");
        return;
    }
    const std::string id = ss(selectedSat);
    const int logs = fc.logCountFor(id), cmds = fc.pendingCommandsFor(id), links = fc.linkCountFor(id);
    QString detail = "It will be removed from the fleet and the network.";
    if (logs || cmds || links)
        detail = QString("%1 has %2, %3 and %4. Its log entries stay in the mission log.")
                     .arg(selectedSat, plural(logs, "log entry").replace("entrys", "entries"),
                          plural(cmds, "waiting command"), plural(links, "network link"));
    if (!Ui::confirm(this, "Delete " + selectedSat + "?", detail + " You can undo this.", "Delete satellite")) return;
    Result r = fc.deleteSatellite(id);
    if (r.ok) selectedSat.clear();
    refreshAll();
    handle(r, true);
}

void MainWindow::doUndo() {
    Result r = fc.undo();                                  // pops the most recent change off the stack
    refreshAll();
    handle(r);
}

// ================================================================== Mission log

QWidget* MainWindow::buildLog() {
    auto* listCard = new Card;
    auto* tools = new QHBoxLayout;
    tools->setSpacing(14);
    logFilter = searchField("Filter by satellite");
    logFilter->setFixedWidth(260);
    logNewest = new QCheckBox("Newest first");
    logNewest->setCursor(Qt::PointingHandCursor);
    logCount = label("", "faint");
    auto* addB = button("New entry", "primary", Ui::Plus);
    tools->addWidget(logFilter);
    tools->addWidget(logNewest);
    tools->addStretch();
    tools->addWidget(logCount);
    tools->addWidget(addB);
    listCard->body()->addLayout(tools);
    listCard->body()->addSpacing(6);
    logTable = makeTable({"#", "Time (UTC)", "Satellite", "Event", "Note"}, 4);
    listCard->body()->addWidget(logTable, 1);
    logEmpty = label("", "emptyState");
    logEmpty->setAlignment(Qt::AlignCenter);
    listCard->body()->addWidget(logEmpty, 1);

    auto* panel = new Card;
    panel->setFixedWidth(372);
    logPanel = new QStackedWidget;
    auto* none = new QWidget;
    auto* nv = new QVBoxLayout(none);
    nv->setContentsMargins(0, 0, 0, 0);
    nv->addStretch();
    auto* noneText = label("The mission log is empty.\nAdd an entry to start the record.", "emptyState");
    noneText->setAlignment(Qt::AlignCenter);
    nv->addWidget(noneText);
    nv->addStretch();
    logPanel->addWidget(none);

    auto* detail = new QWidget;
    auto* dv = new QVBoxLayout(detail);
    dv->setContentsMargins(0, 0, 0, 0);
    dv->setSpacing(8);
    dv->addWidget(label("SELECTED ENTRY", "navSection"));
    eNo = label("", "bigId");
    dv->addWidget(eNo);
    ePos = label("", "faint");
    dv->addWidget(ePos);
    dv->addSpacing(6);
    auto* pr = new QHBoxLayout;
    eType = new QLabel;
    pr->addWidget(eType);
    pr->addStretch();
    dv->addLayout(pr);
    dv->addSpacing(10);
    dv->addWidget(divider());
    dv->addWidget(detailRow("Satellite", eSat));
    dv->addWidget(detailRow("Time (UTC)", eTime));
    dv->addWidget(divider());
    dv->addSpacing(6);
    eNote = label("", "bodyText");
    eNote->setWordWrap(true);
    eNote->setMinimumHeight(48);
    eNote->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    dv->addWidget(eNote);
    dv->addStretch();
    logPanel->addWidget(detail);
    panel->body()->addWidget(logPanel, 1);

    // stepping and actions stay visible even when the log is empty
    auto* steps = new QHBoxLayout;
    steps->setSpacing(8);
    auto* firstB = iconButton(Ui::First, "First entry");
    auto* prevB = iconButton(Ui::Prev, "Previous entry");
    auto* nextB = iconButton(Ui::Next, "Next entry");
    auto* lastB = iconButton(Ui::Last, "Last entry");
    steps->addWidget(firstB);
    steps->addWidget(prevB);
    steps->addStretch();
    steps->addWidget(nextB);
    steps->addWidget(lastB);
    panel->body()->addLayout(steps);
    panel->body()->addSpacing(4);
    auto* acts = new QGridLayout;
    acts->setSpacing(10);
    auto* insertB = button("Insert after", "", Ui::Plus);
    auto* editB = button("Edit note", "", Ui::Edit);
    auto* delB = button("Delete entry", "danger", Ui::Trash);
    acts->addWidget(insertB, 0, 0);
    acts->addWidget(editB, 0, 1);
    acts->addWidget(delB, 1, 0, 1, 2);
    panel->body()->addLayout(acts);

    connect(addB, &QPushButton::clicked, this, [this] { openLogDialog(false); });
    connect(insertB, &QPushButton::clicked, this, [this] { openLogDialog(true); });
    connect(editB, &QPushButton::clicked, this, &MainWindow::openEditNoteDialog);
    connect(delB, &QPushButton::clicked, this, &MainWindow::deleteCurrentEntry);
    connect(firstB, &QPushButton::clicked, this, [this] { stepLog(&FleetController::logFirst); });
    connect(prevB, &QPushButton::clicked, this, [this] { stepLog(&FleetController::logPrev); });
    connect(nextB, &QPushButton::clicked, this, [this] { stepLog(&FleetController::logNext); });
    connect(lastB, &QPushButton::clicked, this, [this] { stepLog(&FleetController::logLast); });
    connect(logFilter, &QLineEdit::textChanged, this, [this] { refreshLog(); });
    connect(logNewest, &QCheckBox::toggled, this, [this] { refreshLog(); });
    connect(logTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (fc.selectLog(logTable->item(row, 0)->data(Ui::KeyRole).toInt())) refreshLog();
    });

    auto* page = new QWidget;
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(4);
    h->addWidget(listCard, 1);
    h->addWidget(panel);
    return page;
}

void MainWindow::stepLog(Result (FleetController::*move)()) {
    Result r = (fc.*move)();
    if (!r.ok) Ui::alert(this, "Heads up", qs(r.message));
    refreshLog();
}

void MainWindow::openLogDialog(bool afterCurrent) {
    LogEntry cur;
    const bool hasCur = fc.currentLog(cur);
    FormDialog d(afterCurrent && hasCur ? QString("Insert after entry #%1").arg(cur.logNo) : QString("New log entry"),
                 afterCurrent && hasCur ? "The new entry is placed right after the selected one."
                                        : "The entry is added at the end of the mission log.",
                 "Save entry", this);
    auto* sat = combo(true);
    fc.forEachSatellite([&](const Satellite& s) { sat->addItem(qs(s.id)); });
    if (hasCur) sat->setCurrentText(qs(cur.satId));
    auto* type = combo();
    for (int i = 0; i < EVENT_TYPE_COUNT; ++i) type->addItem(EVENT_TYPES[i]);
    auto* note = new QLineEdit;
    note->setPlaceholderText("What happened?");
    d.addField("Satellite", sat, 0, 0);
    d.addField("Event", type, 0, 1);
    d.addField("Note", note, 1, 0, 2);
    Result result{false, ""};
    d.onSubmit([&] {
        result = afterCurrent ? fc.insertLogAfterCurrent(ss(sat->currentText()), ss(type->currentText()), ss(note->text()))
                              : fc.appendLog(ss(sat->currentText()), ss(type->currentText()), ss(note->text()));
        d.setError(result.ok ? QString() : qs(result.message));
        return result.ok;
    });
    if (d.exec() != QDialog::Accepted) return;
    refreshAll();
    handle(result);
}

void MainWindow::openEditNoteDialog() {
    LogEntry cur;
    if (!fc.currentLog(cur)) { handle(fc.editCurrentNote("")); return; }
    FormDialog d(QString("Edit entry #%1").arg(cur.logNo), qs(cur.type) + " · " + qs(cur.satId), "Save note", this);
    auto* note = new QLineEdit(qs(cur.note));
    note->setMinimumWidth(380);
    d.addField("Note", note, 0, 0);
    Result result{false, ""};
    d.onSubmit([&] {
        result = fc.editCurrentNote(ss(note->text()));
        d.setError(result.ok ? QString() : qs(result.message));
        return result.ok;
    });
    if (d.exec() != QDialog::Accepted) return;
    refreshAll();
    handle(result);
}

void MainWindow::deleteCurrentEntry() {
    LogEntry cur;
    if (!fc.currentLog(cur)) { handle(fc.deleteCurrentLog()); return; }
    if (!Ui::confirm(this, QString("Delete entry #%1?").arg(cur.logNo),
                     qs(cur.type) + " · " + qs(cur.satId) + ": " + qs(cur.note), "Delete entry"))
        return;
    Result r = fc.deleteCurrentLog();
    refreshAll();
    handle(r);
}

// ================================================================== Duty roster

QWidget* MainWindow::buildRoster() {
    auto* hero = new Card(Card::Hero);
    auto* hh = new QHBoxLayout;
    hh->setSpacing(20);
    heroAvatar = new AvatarWidget(70, true);
    hh->addWidget(heroAvatar);
    auto* ht = new QVBoxLayout;
    ht->setSpacing(2);
    ht->addWidget(label("ON DUTY NOW", "heroCaption"));
    heroName = label("", "heroBig");
    heroDetail = label("", "heroSub");
    ht->addWidget(heroName);
    ht->addWidget(heroDetail);
    hh->addLayout(ht, 1);
    auto* nt = new QVBoxLayout;
    nt->setSpacing(2);
    nt->addWidget(label("UP NEXT", "heroCaption"));
    heroNext = label("", "heroTitle");
    nt->addWidget(heroNext);
    hh->addLayout(nt);
    hh->addSpacing(24);
    auto* rotateB = button("Hand over to next shift", "onHero", Ui::Rotate);
    hh->addWidget(rotateB);
    hero->body()->addLayout(hh);

    auto* wheel = new Card;
    wheel->body()->addLayout(headerRow("Rotation", "Duty passes clockwise. After the last operator it returns to the first."));
    ringView = new RingView;
    wheel->body()->addWidget(ringView, 1);

    auto* team = new Card;
    auto* th = headerRow("Team");
    auto* editB = button("Edit", "ghost", Ui::Edit);
    auto* remB = button("Remove", "ghost", Ui::Trash);
    auto* addB = button("Add operator", "primary", Ui::Plus);
    th->addWidget(editB);
    th->addWidget(remB);
    th->addWidget(addB);
    team->body()->addLayout(th);
    teamTable = makeTable({"Operator", "Shift", "Turn"}, 0);
    team->body()->addWidget(teamTable, 1);
    teamEmpty = label("No operators yet. Add one to start the rotation.", "emptyState");
    teamEmpty->setAlignment(Qt::AlignCenter);
    team->body()->addWidget(teamEmpty, 1);

    connect(rotateB, &QPushButton::clicked, this, [this] {
        Result r = fc.rotateShift();
        refreshAll();
        handle(r);
    });
    connect(addB, &QPushButton::clicked, this, [this] { openOperatorDialog(false); });
    connect(editB, &QPushButton::clicked, this, [this] { openOperatorDialog(true); });
    connect(remB, &QPushButton::clicked, this, &MainWindow::removeSelectedOperator);
    connect(teamTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        selectedOp = teamTable->item(row, 0)->text();
    });

    auto* page = new QWidget;
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(4);
    v->addWidget(hero);
    auto* row = new QHBoxLayout;
    row->setSpacing(4);
    row->addWidget(wheel, 5);
    row->addWidget(team, 6);
    v->addLayout(row, 1);
    return page;
}

void MainWindow::openOperatorDialog(bool edit) {
    Operator cur;
    if (edit && !fc.getOperator(ss(selectedOp), cur)) {
        Ui::alert(this, "Heads up", fc.operatorCount() == 0 ? "The list is empty." : "Select an operator in the team list first.");
        return;
    }
    FormDialog d(edit ? "Edit " + qs(cur.name) : "Add an operator",
                 edit ? "Move them to another station or shift." : "New operators join the end of the rotation.",
                 edit ? "Save changes" : "Add operator", this);
    auto* name = new QLineEdit;
    name->setPlaceholderText("Full name");
    auto* station = combo();
    fc.forEachStation([&](const std::string& s) { station->addItem(qs(s)); });
    auto* shift = combo();
    for (int s = 0; s < SHIFT_COUNT; ++s) shift->addItem(shiftName(Shift(s)));
    d.addField("Name", name, 0, 0, 2);
    d.addField("Ground station", station, 1, 0);
    d.addField("Shift", shift, 1, 1);
    if (edit) {
        name->setText(qs(cur.name));
        name->setEnabled(false);
        station->setCurrentText(qs(cur.station));
        shift->setCurrentIndex(int(cur.shift));
    }
    Result result{false, ""};
    d.onSubmit([&] {
        result = edit ? fc.updateOperator(ss(name->text()), ss(station->currentText()), Shift(shift->currentIndex()))
                      : fc.addOperator(ss(name->text()), ss(station->currentText()), Shift(shift->currentIndex()));
        d.setError(result.ok ? QString() : qs(result.message));
        return result.ok;
    });
    if (d.exec() != QDialog::Accepted) return;
    refreshAll();
    handle(result);
}

void MainWindow::removeSelectedOperator() {
    if (fc.operatorCount() == 0) { handle(fc.removeOperator("")); return; }
    Operator o, duty;
    if (!fc.getOperator(ss(selectedOp), o)) {
        Ui::alert(this, "Heads up", "Select an operator in the team list first.");
        return;
    }
    QString detail = "They will be taken out of the rotation.";
    if (fc.onDuty(duty) && duty.name == o.name) {
        QString next;
        int i = 0;
        fc.forEachOperatorFromDuty([&](const Operator& x) { if (i++ == 1) next = qs(x.name); });
        detail = next.isEmpty() ? QString("%1 is on duty and is the only operator. Nobody will be on duty.").arg(qs(o.name))
                                : QString("%1 is on duty now. Duty passes to %2.").arg(qs(o.name), next);
    }
    if (!Ui::confirm(this, "Remove " + qs(o.name) + "?", detail, "Remove operator")) return;
    Result r = fc.removeOperator(o.name);
    if (r.ok) selectedOp.clear();
    refreshAll();
    handle(r);
}

// ================================================================== Commands

QWidget* MainWindow::buildCommands() {
    auto* next = new Card(Card::Hero);
    auto* nh = new QHBoxLayout;
    nh->setSpacing(20);
    auto* nt = new QVBoxLayout;
    nt->setSpacing(4);
    nt->addWidget(label("NEXT UPLINK", "heroCaption"));
    nextTitle = label("", "heroBig");
    nextText = label("", "heroTitle");
    nextRoute = label("", "heroSub");
    nextBy = label("", "heroSub");
    nt->addWidget(nextTitle);
    nt->addWidget(nextText);
    nt->addSpacing(6);
    nt->addWidget(nextRoute);
    nt->addWidget(nextBy);
    nh->addLayout(nt, 1);
    auto* sendB = button("Send now", "onHero", Ui::Send);
    nh->addWidget(sendB, 0, Qt::AlignVCenter);
    next->body()->addLayout(nh);

    auto* queue = new Card;
    auto* qh = headerRow("Waiting to send", "Commands go out in the order they were scheduled.");
    cmdCount = label("", "faint");
    auto* addB = button("Schedule command", "primary", Ui::Plus);
    qh->addWidget(cmdCount);
    qh->addWidget(addB);
    queue->body()->addLayout(qh);
    cmdTable = makeTable({"Position", "Command", "Satellite", "Scheduled"}, 1);
    queue->body()->addWidget(cmdTable, 1);
    cmdEmpty = label("Nothing waiting. Scheduled commands will line up here.", "emptyState");
    cmdEmpty->setAlignment(Qt::AlignCenter);
    queue->body()->addWidget(cmdEmpty, 1);

    auto* sent = new Card;
    sent->setFixedWidth(372);
    sent->body()->addLayout(headerRow("Recently sent", "Each uplink is also written to the mission log."));
    sent->body()->addSpacing(6);
    sentFeed = new FeedView;
    sent->body()->addWidget(sentFeed, 1);

    connect(sendB, &QPushButton::clicked, this, [this] {
        Result r = fc.sendNextCommand();                 // dequeue + route + log entry
        refreshAll();
        handle(r);
    });
    connect(addB, &QPushButton::clicked, this, &MainWindow::openCommandDialog);

    auto* left = new QWidget;
    auto* lv = new QVBoxLayout(left);
    lv->setContentsMargins(0, 0, 0, 0);
    lv->setSpacing(4);
    lv->addWidget(next);
    lv->addWidget(queue, 1);
    auto* page = new QWidget;
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(4);
    h->addWidget(left, 1);
    h->addWidget(sent);
    return page;
}

void MainWindow::openCommandDialog() {
    FormDialog d("Schedule a command", "It joins the end of the line and goes out after the ones already waiting.",
                 "Schedule", this);
    auto* sat = combo(true);
    fc.forEachSatellite([&](const Satellite& s) {
        if (s.status != SatStatus::Decommissioned) sat->addItem(qs(s.id));
    });
    auto* text = new QLineEdit;
    text->setPlaceholderText("e.g. Capture image over Karachi");
    text->setMinimumWidth(380);
    d.addField("Satellite", sat, 0, 0);
    d.addField("Command", text, 1, 0);
    Result result{false, ""};
    d.onSubmit([&] {
        result = fc.queueCommand(ss(sat->currentText()), ss(text->text()));
        d.setError(result.ok ? QString() : qs(result.message));
        return result.ok;
    });
    if (d.exec() != QDialog::Accepted) return;
    refreshAll();
    handle(result);
}

// ================================================================== Network

QWidget* MainWindow::buildNetwork() {
    auto* map = new Card;
    auto* mh = headerRow("Network map");
    netCount = label("", "faint");
    auto* remLinkB = button("Remove link", "ghost", Ui::Trash);
    auto* addStB = button("Station", "", Ui::Plus);
    auto* addLinkB = button("Link", "primary", Ui::Plus);
    mh->addWidget(netCount);
    mh->addSpacing(6);
    mh->addWidget(remLinkB);
    mh->addWidget(addStB);
    mh->addWidget(addLinkB);
    map->body()->addLayout(mh);
    netView = new NetworkView;
    map->body()->addWidget(netView, 1);

    auto* conn = new Card;
    auto* ch = headerRow("Connections");
    auto* remStB = button("Remove station", "ghost", Ui::Trash);
    ch->addWidget(remStB);
    conn->body()->addLayout(ch);
    connTable = makeTable({"Node", "Links", "Connected to"}, 2);
    conn->body()->addWidget(connTable, 1);

    auto* planner = new Card;
    planner->setFixedWidth(360);
    planner->body()->addLayout(headerRow("Route planner", "Find the fastest path for an uplink, or see what a station can reach."));
    planner->body()->addSpacing(4);
    routeMode = combo();
    routeMode->addItems({"Fastest route", "Reachability", "Link trace"});
    routeFrom = combo();
    routeTo = combo();
    planner->body()->addWidget(field("Mode", routeMode));
    auto* ends = new QHBoxLayout;
    ends->setSpacing(10);
    ends->addWidget(field("From", routeFrom));
    ends->addWidget(field("To", routeTo));
    planner->body()->addLayout(ends);
    auto* rb = new QHBoxLayout;
    rb->setSpacing(10);
    auto* runB = button("Find route", "primary", Ui::Route);
    auto* clrB = button("Clear", "ghost", Ui::Undo, false);
    rb->addWidget(runB, 1);
    rb->addWidget(clrB);
    planner->body()->addLayout(rb);
    planner->body()->addSpacing(6);
    planner->body()->addWidget(divider());
    planner->body()->addSpacing(4);
    routeSummary = new QLabel;
    routeSummary->setWordWrap(true);
    planner->body()->addWidget(routeSummary);
    routeSteps = new StepsView;
    planner->body()->addWidget(routeSteps, 1);

    connect(addStB, &QPushButton::clicked, this, &MainWindow::openStationDialog);
    connect(addLinkB, &QPushButton::clicked, this, [this] { openLinkDialog(false); });
    connect(remLinkB, &QPushButton::clicked, this, [this] { openLinkDialog(true); });
    connect(remStB, &QPushButton::clicked, this, &MainWindow::removeSelectedStation);
    connect(runB, &QPushButton::clicked, this, &MainWindow::runRoute);
    connect(clrB, &QPushButton::clicked, this, [this] {
        fc.clearNetworkHighlight();
        refreshNetwork();
    });
    connect(routeMode, qOverload<int>(&QComboBox::currentIndexChanged), this, [this, runB](int i) {
        routeTo->setEnabled(i == 0);
        runB->setText(i == 0 ? "Find route" : i == 1 ? "Check reach" : "Trace links");
    });
    connect(connTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        selectedNode = connTable->item(row, 0)->text();
        routeFrom->setCurrentText(selectedNode);
    });

    auto* left = new QWidget;
    auto* lv = new QVBoxLayout(left);
    lv->setContentsMargins(0, 0, 0, 0);
    lv->setSpacing(4);
    lv->addWidget(map, 3);
    lv->addWidget(conn, 2);
    auto* page = new QWidget;
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(4);
    h->addWidget(left, 1);
    h->addWidget(planner);
    return page;
}

void MainWindow::runRoute() {
    const int mode = routeMode->currentIndex();
    Result r = mode == 0 ? fc.findRoute(ss(routeFrom->currentText()), ss(routeTo->currentText()))   // Dijkstra
                         : fc.traverse(ss(routeFrom->currentText()), mode == 2);                     // BFS / DFS
    refreshNetwork();
    if (!r.ok) Ui::alert(this, "Heads up", qs(r.message));
}

void MainWindow::openStationDialog() {
    FormDialog d("Add a ground station", "Link it to satellites afterwards so it can carry uplinks.", "Add station", this);
    auto* name = new QLineEdit;
    name->setPlaceholderText("e.g. Karachi-GS");
    name->setMinimumWidth(380);
    d.addField("Station name", name, 0, 0);
    Result result{false, ""};
    d.onSubmit([&] {
        result = fc.addStation(ss(name->text()));
        d.setError(result.ok ? QString() : qs(result.message));
        return result.ok;
    });
    if (d.exec() != QDialog::Accepted) return;
    refreshAll();
    handle(result);
}

void MainWindow::openLinkDialog(bool remove) {
    if (remove && fc.linkCount() == 0) { handle(fc.removeLink("", "")); return; }
    FormDialog d(remove ? "Remove a link" : "Add a link",
                 remove ? "Routes will no longer use this connection." : "Latency is the one-way delay in milliseconds.",
                 remove ? "Remove link" : "Add link", this);
    auto* a = combo();
    auto* b = combo();
    fc.forEachNode([&](const std::string& n, bool, int, bool) {
        a->addItem(qs(n));
        b->addItem(qs(n));
    });
    if (!selectedNode.isEmpty()) a->setCurrentText(selectedNode);
    if (b->count() > 1) b->setCurrentIndex(a->currentIndex() == 0 ? 1 : 0);
    auto* ms = new QLineEdit;
    ms->setPlaceholderText("1 – 100000");
    d.addField("From", a, 0, 0);
    d.addField("To", b, 0, 1);
    if (!remove) d.addField("Latency (ms)", ms, 1, 0, 2);
    Result result{false, ""};
    d.onSubmit([&] {
        if (remove && !Ui::confirm(this, "Remove this link?", a->currentText() + " ↔ " + b->currentText(), "Remove link"))
            return false;
        result = remove ? fc.removeLink(ss(a->currentText()), ss(b->currentText()))
                        : fc.addLink(ss(a->currentText()), ss(b->currentText()), ss(ms->text()));
        d.setError(result.ok ? QString() : qs(result.message));
        return result.ok;
    });
    if (d.exec() != QDialog::Accepted) return;
    refreshAll();
    handle(result);
}

void MainWindow::removeSelectedStation() {
    if (selectedNode.isEmpty()) {
        Ui::alert(this, "Heads up", "Select a ground station in the connections list first.");
        return;
    }
    bool station = false;
    int degree = 0;
    fc.forEachNode([&](const std::string& n, bool st, int d, bool) {
        if (qs(n) == selectedNode) { station = st; degree = d; }
    });
    if (station && !Ui::confirm(this, "Remove " + selectedNode + "?",
                                QString("Its %1 will be removed too.").arg(plural(degree, "link")), "Remove station"))
        return;
    Result r = fc.removeStation(ss(selectedNode));
    if (r.ok) selectedNode.clear();
    refreshAll();
    handle(r);
}

// ================================================================== Index inspector (hidden developer page)

QWidget* MainWindow::buildInspector() {
    auto* left = new Card;
    left->setFixedWidth(360);
    left->body()->addLayout(headerRow("Look up an ID", "Each comparison moves one level down the tree."));
    auto* row = new QHBoxLayout;
    row->setSpacing(8);
    inspSearch = searchField("e.g. ICUBE-Q");
    auto* findB = button("Find", "primary", Ui::Search, false);
    row->addWidget(inspSearch, 1);
    row->addWidget(findB);
    left->body()->addLayout(row);
    inspResult = label("", "bodyText");
    inspResult->setWordWrap(true);
    left->body()->addWidget(inspResult);
    left->body()->addWidget(divider());
    inspStats = label("", "bodyText");
    inspStats->setWordWrap(true);
    left->body()->addWidget(inspStats);
    left->body()->addWidget(divider());
    left->body()->addWidget(label("SORTED IDS", "navSection"));
    inspOrder = label("", "muted");
    inspOrder->setWordWrap(true);
    left->body()->addWidget(inspOrder);
    left->body()->addStretch();

    auto* right = new Card;
    right->body()->addLayout(headerRow("Index tree", "Smaller IDs to the left, larger to the right; the tree rebalances itself."));
    treeView = new AvlTreeView;
    right->body()->addWidget(treeView, 1);

    connect(findB, &QPushButton::clicked, this, &MainWindow::runInspectorSearch);
    connect(inspSearch, &QLineEdit::returnPressed, this, &MainWindow::runInspectorSearch);

    auto* page = new QWidget;
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(4);
    h->addWidget(left);
    h->addWidget(right, 1);
    return page;
}

void MainWindow::runInspectorSearch() {
    const QString id = inspSearch->text().trimmed().toUpper();
    Satellite s;
    int steps = 0;
    Result r = fc.findInIndex(ss(id), s, steps);
    int scanned = 0;
    bool inList = false;
    fc.forEachSatellite([&](const Satellite& x) {
        if (inList) return;
        ++scanned;
        if (qs(x.id) == id) inList = true;
    });
    treeView->setHighlight(id, r.ok);
    if (r.ok)
        inspResult->setText(QString("<b>%1</b> found in <b>%2</b> step(s).<br>Scanning the fleet list from the top "
                                    "takes <b>%3</b>.").arg(id.toHtmlEscaped()).arg(steps).arg(scanned));
    else {
        inspResult->setText(id.isEmpty() ? QString() : QString("<b>%1</b> is not in the index (stopped after %2 step(s)).")
                                                          .arg(id.toHtmlEscaped()).arg(steps));
        Ui::alert(this, "Heads up", qs(r.message));
    }
}

// ================================================================== refresh (walk the structures)

void MainWindow::refreshAll() {
    refreshShell();
    refreshOverview();
    refreshSatellites();
    refreshLog();
    refreshRoster();
    refreshCommands();
    refreshNetwork();
    refreshInspector();
}

void MainWindow::refreshShell() {
    Operator op;
    if (fc.onDuty(op)) {
        sideAvatar->setName(qs(op.name));
        sideName->setText(qs(op.name));
        sideDetail->setText("On duty now");
    } else {
        sideAvatar->setName("");
        sideName->setText("Nobody on duty");
        sideDetail->setText("Add an operator to the roster");
    }
}

void MainWindow::refreshOverview() {
    const int n = fc.satelliteCount();
    const int a = fc.countByStatus(SatStatus::Active);
    const int s = fc.countByStatus(SatStatus::Standby);
    const int d = fc.countByStatus(SatStatus::Decommissioned);
    const int pct = n ? (a * 100 + n / 2) / n : 0;
    kFleet->setValue(QString::number(n), QString("%1 active · %2 standby · %3 retired").arg(a).arg(s).arg(d));
    kHealth->setValue(QString("%1%").arg(pct), QString("%1 of %2 satellites active").arg(a).arg(n), pct);
    Command next;
    kQueue->setValue(QString::number(fc.pendingCommands()),
                     fc.peekCommand(next) ? QString("Next: #%1 to %2").arg(next.cmdNo).arg(qs(next.satId))
                                          : QString("Nothing waiting"));
    LogEntry latest;
    bool any = false;
    fc.forEachRecentLog(1, [&](const LogEntry& e) { latest = e; any = true; });
    kEvents->setValue(QString::number(fc.logSize()),
                      any ? QString("Latest: %1 · %2").arg(qs(latest.type), qs(latest.satId)) : QString("No events yet"));

    Operator op;
    if (fc.onDuty(op)) {
        dutyAvatar->setName(qs(op.name));
        dutyName->setText(qs(op.name));
        dutyDetail->setText(QString("%1 · %2 shift").arg(qs(op.station), QString(shiftName(op.shift))));
        QString nx;
        int i = 0;
        fc.forEachOperatorFromDuty([&](const Operator& o) { if (i++ == 1) nx = qs(o.name); });
        dutyNext->setText(nx.isEmpty() ? QString("No one else in the rotation") : "Next up: " + nx);
    } else {
        dutyAvatar->setName("");
        dutyName->setText("Nobody on duty");
        dutyDetail->setText("Add an operator on the Duty roster page.");
        dutyNext->clear();
    }
    feed->update();
}

void MainWindow::refreshSatellites() {
    satTable->setRowCount(0);
    const QString q = satSearch->text().trimmed();
    const char* orbitLong[] = {"Low Earth", "Sun-synchronous", "Medium Earth", "Geostationary", "Lunar"};
    if (!selectedSat.isEmpty() && !fc.satelliteExists(ss(selectedSat))) selectedSat.clear();
    int row = 0, selRow = -1;
    fc.searchSatellites(ss(q), [&](const Satellite& s) {
        satTable->insertRow(row);
        auto* first = twoLineItem(qs(s.id), qs(s.name));
        first->setData(Ui::KeyRole, qs(s.id));
        satTable->setItem(row, 0, first);
        satTable->setItem(row, 1, textItem(orbitLong[int(s.orbit)], Theme::Muted));
        satTable->setItem(row, 2, textItem(QString::number(s.launchYear), Theme::Muted));
        satTable->setItem(row, 3, pillItem(statusName(s.status), Theme::statusColor(int(s.status))));
        satTable->setItem(row, 4, textItem(QString::number(fc.logCountFor(s.id)), Theme::Muted));
        if (qs(s.id) == selectedSat) selRow = row;
        ++row;
    });
    if (selRow >= 0) {
        satTable->selectRow(selRow);
        satTable->scrollToItem(satTable->item(selRow, 0));
    } else {
        satTable->clearSelection();
    }
    satTable->setVisible(row > 0);
    satEmpty->setVisible(row == 0);
    if (row == 0)
        satEmpty->setText(q.isEmpty() ? "No satellites yet.\nAdd one to start tracking it."
                                      : QString("No record found for “%1”.").arg(q));
    satCount->setText(q.isEmpty() ? plural(fc.satelliteCount(), "satellite")
                                  : QString("%1 of %2").arg(row).arg(fc.satelliteCount()));
    undoButton->setEnabled(fc.canUndo());
    undoButton->setToolTip(qs(fc.undoLabel()));
    refreshSatelliteDetail();
}

void MainWindow::refreshSatelliteDetail() {
    Satellite s;
    if (selectedSat.isEmpty() || !fc.getSatellite(ss(selectedSat), s)) {
        satPanel->setCurrentIndex(0);
        orbitChart->update();
        statusChart->update();
        return;
    }
    const char* orbitLong[] = {"Low Earth (LEO)", "Sun-synchronous (SSO)", "Medium Earth (MEO)", "Geostationary (GEO)", "Lunar"};
    satPanel->setCurrentIndex(1);
    dId->setText(qs(s.id));
    dName->setText(qs(s.name));
    dStatus->setText(statusName(s.status));
    dStatus->setStyleSheet(pillCss(Theme::statusColor(int(s.status))));
    dOrbit->setText(orbitLong[int(s.orbit)]);
    dYear->setText(QString::number(s.launchYear));
    dEvents->setText(QString::number(fc.logCountFor(s.id)));
    dCommands->setText(QString::number(fc.pendingCommandsFor(s.id)));
    dLinks->setText(QString::number(fc.linkCountFor(s.id)));
}

void MainWindow::refreshLog() {
    logTable->setRowCount(0);
    LogEntry cur;
    const bool hasCur = fc.currentLog(cur);
    int row = 0, curRow = -1;
    fc.forEachLog(logNewest->isChecked(), ss(logFilter->text()), [&](const LogEntry& e) {
        logTable->insertRow(row);
        auto* no = textItem(QString("#%1").arg(e.logNo), Theme::Faint, true);
        no->setData(Ui::KeyRole, e.logNo);
        logTable->setItem(row, 0, no);
        logTable->setItem(row, 1, textItem(qs(e.timestamp).left(16), Theme::Muted));
        logTable->setItem(row, 2, textItem(qs(e.satId), Theme::Ink, true));
        logTable->setItem(row, 3, pillItem(qs(e.type), Theme::eventColor(qs(e.type))));
        logTable->setItem(row, 4, textItem(qs(e.note), e.type == "Warning" ? Theme::Danger : Theme::Text));
        if (hasCur && e.logNo == cur.logNo) curRow = row;
        ++row;
    });
    if (curRow >= 0) {
        logTable->selectRow(curRow);
        logTable->scrollToItem(logTable->item(curRow, 0));
    } else {
        logTable->clearSelection();
    }
    logTable->setVisible(row > 0);
    logEmpty->setVisible(row == 0);
    logEmpty->setText(fc.logSize() == 0 ? "The mission log is empty." : "No record found for that satellite.");
    logCount->setText(plural(fc.logSize(), "entry").replace("entrys", "entries"));

    if (!hasCur) {
        logPanel->setCurrentIndex(0);
        return;
    }
    logPanel->setCurrentIndex(1);
    int pos = 0, i = 0;
    fc.forEachLog(false, "", [&](const LogEntry& e) {
        ++i;
        if (e.logNo == cur.logNo) pos = i;
    });
    eNo->setText(QString("Entry #%1").arg(cur.logNo));
    ePos->setText(QString("%1 of %2 in the log").arg(pos).arg(fc.logSize()));
    eType->setText(qs(cur.type));
    eType->setStyleSheet(pillCss(Theme::eventColor(qs(cur.type))));
    eSat->setText(qs(cur.satId));
    eTime->setText(qs(cur.timestamp).left(16));
    eNote->setText(qs(cur.note));
}

void MainWindow::refreshRoster() {
    Operator op;
    QString nx;
    int i = 0;
    fc.forEachOperatorFromDuty([&](const Operator& o) { if (i++ == 1) nx = qs(o.name); });
    if (fc.onDuty(op)) {
        heroAvatar->setName(qs(op.name));
        heroName->setText(qs(op.name));
        heroDetail->setText(QString("%1  ·  %2 shift").arg(qs(op.station), QString(shiftName(op.shift))));
        heroNext->setText(nx.isEmpty() ? qs(op.name) : nx);
    } else {
        heroAvatar->setName("");
        heroName->setText("Nobody on duty");
        heroDetail->setText("Add an operator to start the rotation.");
        heroNext->setText("—");
    }

    teamTable->setRowCount(0);
    if (!selectedOp.isEmpty() && !fc.getOperator(ss(selectedOp), op)) selectedOp.clear();
    int row = 0, selRow = -1;
    fc.forEachOperatorFromDuty([&](const Operator& o) {
        teamTable->insertRow(row);
        teamTable->setItem(row, 0, twoLineItem(qs(o.name), qs(o.station)));
        teamTable->setItem(row, 1, pillItem(shiftName(o.shift), Theme::shiftColor(int(o.shift))));
        teamTable->setItem(row, 2, row == 0 ? textItem("On duty now", Theme::Blue, true)
                                            : textItem(row == 1 ? QString("Next") : QString("In %1 hand-overs").arg(row),
                                                       Theme::Muted));
        if (row == 0) teamTable->item(row, 0)->setData(Ui::AccentRole, true);
        if (qs(o.name).compare(selectedOp, Qt::CaseInsensitive) == 0) selRow = row;
        ++row;
    });
    if (selRow >= 0) teamTable->selectRow(selRow);
    else teamTable->clearSelection();
    teamTable->setVisible(row > 0);
    teamEmpty->setVisible(row == 0);
    ringView->update();
}

void MainWindow::refreshCommands() {
    Command next;
    if (fc.peekCommand(next)) {
        nextTitle->setText(qs(next.satId));
        nextText->setText(qs(next.text));
        std::string station, route;
        int ms = -1;
        Operator op;
        if (!fc.onDuty(op)) {
            nextRoute->setText("No operator is on duty to send it.");
            nextBy->clear();
        } else if (fc.planUplink(station, route, ms)) {
            nextRoute->setText(QString("Route  %1  ·  %2 ms").arg(qs(route)).arg(ms));
            nextBy->setText(QString("Sent by %1 from %2").arg(qs(op.name), qs(op.station)));
        } else {
            nextRoute->setText(QString("No route from %1 right now").arg(qs(op.station)));
            nextBy->setText(QString("Operator on duty: %1").arg(qs(op.name)));
        }
    } else {
        nextTitle->setText("All clear");
        nextText->setText("Nothing is waiting to be sent.");
        nextRoute->setText("Schedule a command and it will appear here.");
        nextBy->clear();
    }

    cmdTable->setRowCount(0);
    int row = 0;
    fc.forEachCommand([&](const Command& c) {
        cmdTable->insertRow(row);
        auto* pos = row == 0 ? pillItem("Up next", Theme::Blue) : textItem(QString("%1").arg(row + 1), Theme::Muted, true);
        cmdTable->setItem(row, 0, pos);
        cmdTable->setItem(row, 1, twoLineItem(qs(c.text), QString("Command #%1").arg(c.cmdNo)));
        cmdTable->setItem(row, 2, textItem(qs(c.satId), Theme::Ink, true));
        cmdTable->setItem(row, 3, textItem(qs(c.queuedAt).mid(11, 5) + " UTC", Theme::Muted));
        ++row;
    });
    cmdTable->setVisible(row > 0);
    cmdEmpty->setVisible(row == 0);
    cmdCount->setText(plural(fc.pendingCommands(), "command") + " waiting");
    sentFeed->update();
}

void MainWindow::refreshNetwork() {
    Walker nodes = [this](const std::function<void(const QString&)>& add) {
        fc.forEachNode([&](const std::string& n, bool, int, bool) { add(qs(n)); });
    };
    refill(routeFrom, nodes);
    refill(routeTo, nodes);
    if (routeTo->count() > 1 && routeTo->currentText() == routeFrom->currentText())
        routeTo->setCurrentIndex(routeFrom->currentIndex() == 0 ? 1 : 0);

    connTable->setRowCount(0);
    int row = 0, selRow = -1;
    fc.forEachNode([&](const std::string& name, bool station, int degree, bool blocked) {
        connTable->insertRow(row);
        QString type = station ? "Ground station" : (blocked ? "Satellite · retired" : "Satellite");
        connTable->setItem(row, 0, twoLineItem(qs(name), type));
        connTable->setItem(row, 1, textItem(QString::number(degree), Theme::Muted, true));
        QString edges;
        fc.forEachNeighbour(name, [&](const std::string& other, int ms) {
            edges += (edges.isEmpty() ? "" : ",   ") + QString("%1  %2 ms").arg(qs(other)).arg(ms);
        });
        connTable->setItem(row, 2, textItem(edges.isEmpty() ? QString("Not connected") : edges,
                                            edges.isEmpty() ? Theme::Faint : Theme::Text));
        if (qs(name) == selectedNode) selRow = row;
        ++row;
    });
    if (selRow >= 0) connTable->selectRow(selRow);
    netCount->setText(QString("%1 · %2").arg(plural(fc.vertexCount(), "node"), plural(fc.linkCount(), "link")));

    const int mode = fc.highlightMode();
    int count = 0, last = 0, maxHop = 0;
    QString first, end;
    fc.forEachHighlight([&](const std::string& n, int v) {
        if (count == 0) first = qs(n);
        end = qs(n);
        last = v;
        maxHop = qMax(maxHop, v);
        ++count;
    });
    const QString big = "<span style='font-size:20pt; font-weight:800; color:#0f172a;'>%1</span><br>"
                        "<span style='color:#64748b;'>%2</span>";
    if (mode == 1)
        routeSummary->setText(big.arg(QString("%1 ms").arg(last), QString("%1 · %2 to %3")
                                                                      .arg(plural(count - 1, "hop"), first, end)));
    else if (mode == 2)
        routeSummary->setText(big.arg(QString("%1 of %2").arg(count).arg(fc.vertexCount()),
                                      QString("nodes reachable from %1, up to %2 away").arg(first, plural(maxHop, "hop"))));
    else if (mode == 3)
        routeSummary->setText(big.arg(plural(count, "node"), QString("traced link by link from %1").arg(first)));
    else
        routeSummary->setText("<span style='color:#94a3b8;'>Choose two points and press Find route. "
                              "The last command sent is shown here until you run a new search.</span>");
    routeSteps->update();
    netView->update();
}

void MainWindow::refreshInspector() {
    int n = fc.indexSize(), minH = 0;
    for (int k = n; k > 0; k /= 2) ++minH;
    inspStats->setText(QString("<b>%1</b> IDs indexed<br>Height <b>%2</b> (the minimum possible is %3)<br>"
                               "<b>%4</b> rebalancing rotations so far")
                           .arg(n).arg(fc.indexHeight()).arg(minH).arg(fc.indexRotations()));
    QString order;
    fc.forEachIndexInOrder([&](const std::string& k) { order += (order.isEmpty() ? "" : "  ·  ") + qs(k); });
    inspOrder->setText(order.isEmpty() ? QString("(empty)") : order);
    const QString key = inspSearch->text().trimmed().toUpper();
    treeView->setHighlight(key, !key.isEmpty() && fc.satelliteExists(ss(key)));
}
