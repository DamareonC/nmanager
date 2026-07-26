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
    void resizeEvent(QResizeEvent* event) override;
private slots:
    void loadDirectory();
    void onEntryActivate(const QListWidgetItem* item);
    void onHomeButtonClick();
    void onUpButtonClick();
};