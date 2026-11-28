#pragma once

#include <QMainWindow>
#include <QString>
#include <QTableWidget>
#include <QTimer>

#include <cdi/cdi.hpp>   // umbrella header: the only core include used by the GUI

#include <vector>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void refreshDevices();
    void onDeviceDoubleClicked(int row, int column);
    void openSettings();
    void showAbout();

private:
    void buildUi();
    void loadSettings();
    void saveSettings();
    void populateTable(const std::vector<cdi::SmartData>& devices);

    QTableWidget* m_table = nullptr;
    QTimer* m_timer = nullptr;

    int m_intervalSeconds = 5;
    QString m_theme;
    QString m_language;

    std::vector<cdi::SmartData> m_devices;
};
