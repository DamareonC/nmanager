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
    const QAction* addNewFileAction;
    const QAction* addNewFolderAction;
    const QAction* moveToTrashAction;
    const QAction* deleteFileOrFolderAction;
    QAction* showHiddenFilesAction;

    bool loadDirectory();
    bool showWarningMessage(const char* title, const char* message);
    void checkButtonsEnabled() const;
    void connectActions();
    void connectWidgets() const;
    void setCurrentDir(QString&& path);
    void showErrorMessage(const char* message, std::string&& entry, std::string&& what);
    void showErrorMessage(const char* message, QString&& input);
    void stripSlashes() const;
private slots:
    void onEntryActivate(const QListWidgetItem* item);
    void onHomeButtonClick();
    void onLineEditReturned();
    void onNextButtonClick();
    void onPrevButtonClick();
    void onReloadButtonClick();
    void onUpButtonClick();
    void onAddNewFileAction();
    void onAddNewFolderAction();
    void onDeleteFileOrFolderAction();
};