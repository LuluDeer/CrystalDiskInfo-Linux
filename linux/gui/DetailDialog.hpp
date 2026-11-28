#pragma once

#include <QDialog>

#include <cdi/cdi.hpp>   // umbrella header: the only core include used by the GUI

class QTableWidget;

class DetailDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DetailDialog(const cdi::SmartData& data, QWidget* parent = nullptr);

private:
    void buildUi(const cdi::SmartData& data);
};
