#pragma once

#include <qaction.h>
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
    QAction* addNewFileAction;
    QAction* addNewFolderAction;
    QAction* moveToTrashAction;
    QAction* restoreFromTrashAction;
    const QAction* permanentlyDeleteAction;
    QAction* showHiddenFilesAction;

    bool loadDirectory();
    bool showWarningMessage(const char* title, const char* message);
    void checkButtonsEnabled() const;
    void connectWidgets();
    void setCurrentDir(const QString& path);
    void showErrorMessage(const char* message, const std::string& entry, const std::string& what);
    void showErrorMessage(const char* message);
    void stripSlashes() const;
private slots:
    void onEntryActivate(const QListWidgetItem* item);
    void onHomeButtonClick();
    void onLineEditReturned();
    void onNextButtonClick();
    void onPrevButtonClick();
    void onReloadButtonClick();
    void onUpButtonClick();
    void onTrashButtonClick();
    void onAddNewFileAction();
    void onAddNewFolderAction();
    void onMoveToTrashAction();
    void onRestoreFromTrashAction();
    void onPermanentlyDeleteAction();
};