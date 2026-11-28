#pragma once

#include <QDialog>
#include <QEvent>

#include <cdi/cdi.hpp>   // umbrella header: the only core include used by the GUI

class QVBoxLayout;

class DetailDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DetailDialog(const cdi::SmartData& data, QWidget* parent = nullptr);

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslateUi();
    void rebuildUi();

    cdi::SmartData m_data;
    QVBoxLayout* m_root = nullptr;
};
