#pragma once

#include <stack>

#include <QListWidgetItem>
#include <QMainWindow>
#include <QMenu>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
protected:
    void resizeEvent(QResizeEvent* event) override;
private:
    Ui::MainWindow* const ui;
    QString currentDir;
    std::stack<QString> prevDirs, nextDirs;
    const std::unique_ptr<QMenu> menu;

    void checkButtonsEnabled() const;
    void setCurrentDir(const QString& path);
    void stripSlashes() const;
private slots:
    bool loadDirectory();
    void onEntryActivate(const QListWidgetItem* item);
    void onHomeButtonClick();
    void onLineEditReturned();
    void onNextButtonClick();
    void onPrevButtonClick();
    void onReloadButtonClick();
    void onUpButtonClick();
};