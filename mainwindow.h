// mainwindow.h - the GUI layer: pages, panels, dialogs.
// Every action calls the controller; afterwards refreshAll() clears the tables
// and refills them by walking the controller's data structures.
#pragma once
#include <QMainWindow>

#include "controller/FleetController.h"

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class AvatarWidget;
class AvlTreeView;
class BarChart;
class FeedView;
class NetworkView;
class OrbitView;
class RingView;
class StatCard;
class StepsView;
class Toast;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    void showPage(int index);
    int pageCount() const { return 6; }        // the index inspector (Ctrl+I) is not in the menu

protected:
    void resizeEvent(QResizeEvent* e) override;

private:
    FleetController fc;

    // shell
    QStackedWidget* pages = nullptr;
    QButtonGroup* navGroup = nullptr;
    QLabel* pageTitle = nullptr;
    QLabel* pageSubtitle = nullptr;
    QLabel* clockLabel = nullptr;
    QLineEdit* findBox = nullptr;
    Toast* toast = nullptr;
    AvatarWidget* sideAvatar = nullptr;
    QLabel* sideName = nullptr;
    QLabel* sideDetail = nullptr;

    // overview
    StatCard* kFleet = nullptr;
    StatCard* kHealth = nullptr;
    StatCard* kQueue = nullptr;
    StatCard* kEvents = nullptr;
    OrbitView* orbitView = nullptr;
    AvatarWidget* dutyAvatar = nullptr;
    QLabel* dutyName = nullptr;
    QLabel* dutyDetail = nullptr;
    QLabel* dutyNext = nullptr;
    FeedView* feed = nullptr;

    // satellites
    QLineEdit* satSearch = nullptr;
    QComboBox* satSort = nullptr;
    QPushButton* undoButton = nullptr;
    QTableWidget* satTable = nullptr;
    QLabel* satEmpty = nullptr;
    QLabel* satCount = nullptr;
    QStackedWidget* satPanel = nullptr;
    BarChart* orbitChart = nullptr;
    BarChart* statusChart = nullptr;
    QLabel* dId = nullptr;
    QLabel* dName = nullptr;
    QLabel* dStatus = nullptr;
    QLabel* dOrbit = nullptr;
    QLabel* dYear = nullptr;
    QLabel* dEvents = nullptr;
    QLabel* dCommands = nullptr;
    QLabel* dLinks = nullptr;
    QString selectedSat;

    // mission log
    QLineEdit* logFilter = nullptr;
    QCheckBox* logNewest = nullptr;
    QTableWidget* logTable = nullptr;
    QLabel* logEmpty = nullptr;
    QLabel* logCount = nullptr;
    QStackedWidget* logPanel = nullptr;
    QLabel* eNo = nullptr;
    QLabel* eType = nullptr;
    QLabel* eSat = nullptr;
    QLabel* eTime = nullptr;
    QLabel* eNote = nullptr;
    QLabel* ePos = nullptr;

    // duty roster
    AvatarWidget* heroAvatar = nullptr;
    QLabel* heroName = nullptr;
    QLabel* heroDetail = nullptr;
    QLabel* heroNext = nullptr;
    RingView* ringView = nullptr;
    QTableWidget* teamTable = nullptr;
    QLabel* teamEmpty = nullptr;
    QString selectedOp;

    // commands
    QLabel* nextTitle = nullptr;
    QLabel* nextText = nullptr;
    QLabel* nextRoute = nullptr;
    QLabel* nextBy = nullptr;
    QTableWidget* cmdTable = nullptr;
    QLabel* cmdEmpty = nullptr;
    QLabel* cmdCount = nullptr;
    FeedView* sentFeed = nullptr;

    // network
    NetworkView* netView = nullptr;
    QTableWidget* connTable = nullptr;
    QLabel* netCount = nullptr;
    QComboBox* routeFrom = nullptr;
    QComboBox* routeTo = nullptr;
    QComboBox* routeMode = nullptr;
    QLabel* routeSummary = nullptr;
    StepsView* routeSteps = nullptr;
    QString selectedNode;

    // index inspector
    AvlTreeView* treeView = nullptr;
    QLineEdit* inspSearch = nullptr;
    QLabel* inspResult = nullptr;
    QLabel* inspStats = nullptr;
    QLabel* inspOrder = nullptr;

    QWidget* buildSidebar();
    QWidget* buildHeader();
    QWidget* buildOverview();
    QWidget* buildSatellites();
    QWidget* buildLog();
    QWidget* buildRoster();
    QWidget* buildCommands();
    QWidget* buildNetwork();
    QWidget* buildInspector();

    void refreshAll();
    void refreshShell();
    void refreshOverview();
    void refreshSatellites();
    void refreshSatelliteDetail();
    void refreshLog();
    void refreshRoster();
    void refreshCommands();
    void refreshNetwork();
    void refreshInspector();

    void openSatelliteDialog(bool edit);
    void deleteSelectedSatellite();
    void doUndo();
    void openLogDialog(bool afterCurrent);
    void openEditNoteDialog();
    void deleteCurrentEntry();
    void stepLog(Result (FleetController::*move)());
    void openOperatorDialog(bool edit);
    void removeSelectedOperator();
    void openCommandDialog();
    void openStationDialog();
    void openLinkDialog(bool remove);
    void removeSelectedStation();
    void runRoute();
    void findSatellite();
    void runInspectorSearch();

    bool handle(const Result& r, bool offerUndo = false);   // success: toast, error: dialog
};
