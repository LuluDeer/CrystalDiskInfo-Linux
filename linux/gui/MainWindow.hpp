#pragma once

#include <QEvent>
#include <QMainWindow>
#include <QString>
#include <QTimer>

#include <cdi/cdi.hpp>   // umbrella header: the only core include used by the GUI

#include <vector>

class QAction;
class QMenu;
class QTableWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void changeEvent(QEvent* event) override;

private slots:
    void refreshDevices();
    void openSettings();
    void showAbout();
    void showPermissionHelp();
    void runAsRoot();
    void openDetails();
    void selectPreviousDevice();
    void selectNextDevice();
    void openGitHub();
    void openProjectDocs();

private:
    enum class StatusKind { Ready, DisksFound, ReadFailed, Selected };

    void loadSettings();
    void saveSettings();
    void buildMenus();
    void retranslateUi();
    void retranslateMenus();
    void rebuildCentralWidget();

    QWidget* createDeviceStrip();
    QWidget* createSummaryPanel();
    QTableWidget* createSmartTable();

    void fillSummary(QWidget* panel, const cdi::SmartData* data);
    void fillSmartTable(QTableWidget* table, const cdi::SmartData* data);
    void showStatus(StatusKind kind, const QString& detail = QString());
    void setLanguage(const QString& code);
    void openHelpUrl(const QString& url);
    void selectDevice(int index);
    int currentIndex();

    QMenu* m_fileMenu = nullptr;
    QMenu* m_diskMenu = nullptr;
    QMenu* m_helpMenu = nullptr;
    QMenu* m_languageMenu = nullptr;

    QAction* m_refreshAction = nullptr;
    QAction* m_settingsAction = nullptr;
    QAction* m_exitAction = nullptr;
    QAction* m_detailsAction = nullptr;
    QAction* m_diskRefreshAction = nullptr;
    QAction* m_previousAction = nullptr;
    QAction* m_nextAction = nullptr;
    QAction* m_permissionAction = nullptr;
    QAction* m_rootAction = nullptr;
    QAction* m_aboutAction = nullptr;
    QAction* m_githubAction = nullptr;
    QAction* m_docsAction = nullptr;
    std::vector<QAction*> m_languageActions;

    QTableWidget* m_table = nullptr;
    QTimer* m_timer = nullptr;

    int m_intervalSeconds = 5;
    QString m_theme;
    QString m_language;

    std::vector<cdi::SmartData> m_devices;
    int m_currentIndex = 0;

    StatusKind m_statusKind = StatusKind::Ready;
    int m_lastDiskCount = 0;
    QString m_lastError;
    QString m_statusDetail;
};
