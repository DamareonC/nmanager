#pragma once

#include <QListWidgetItem>
#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
private:
    Ui::MainWindow* const ui;
    QString currentDir;

    void stripSlashes() const;
private slots:
    void loadDirectory();
    void onEntryReturn(const QListWidgetItem* item);
    void onUpButtonClick();
};