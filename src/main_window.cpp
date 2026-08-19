#include "main_window.h"
#include "./ui_main_window.h"

#include <filesystem>

#include <QErrorMessage>
#include <QResizeEvent>

MainWindow::MainWindow(QWidget* const parent) : QMainWindow(parent), ui{new Ui::MainWindow}, menu{std::make_unique<QMenu>()}
{
    this->ui->setupUi(this);
    this->ui->lineEdit->setText(std::getenv("HOME"));
    this->addNewFileAction = this->menu->addAction("Add New File");
    this->addNewFolderAction = this->menu->addAction("Add New Folder");
    this->moveToTrashAction = this->menu->addAction("Move to Trash");
    this->deleteFileOrFolderAction = this->menu->addAction("Delete File or Folder");
    this->menu->addSeparator();
    this->showHiddenFilesAction = this->menu->addAction("Show Hidden Files");
    this->showHiddenFilesAction->setCheckable(true);
    this->showHiddenFilesAction->setChecked(true);
    this->ui->menuButton->setMenu(this->menu.get());

    this->checkButtonsEnabled();
    this->connectWidgets();
    this->connectActions();
    this->loadDirectory();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::checkButtonsEnabled() const
{
    this->ui->homeButton->setEnabled(this->currentDir != std::getenv("HOME"));
    this->ui->prevButton->setEnabled(!this->prevDirs.empty());
    this->ui->nextButton->setEnabled(!this->nextDirs.empty());
    this->ui->upButton->setEnabled(this->currentDir != "/");
}

void MainWindow::connectActions()
{
    connect(this->showHiddenFilesAction, &QAction::triggered, this, [this] { this->loadDirectory(); });
}

void MainWindow::connectWidgets() const
{
    connect(this->ui->lineEdit, &QLineEdit::returnPressed, this, &MainWindow::onLineEditReturned);
    connect(this->ui->listWidget, &QListWidget::itemActivated, this, &MainWindow::onEntryActivate);
    connect(this->ui->homeButton, &QPushButton::clicked, this, &MainWindow::onHomeButtonClick);
    connect(this->ui->nextButton, &QPushButton::clicked, this, &MainWindow::onNextButtonClick);
    connect(this->ui->prevButton, &QPushButton::clicked, this, &MainWindow::onPrevButtonClick);
    connect(this->ui->reloadButton, &QPushButton::clicked, this, &MainWindow::onReloadButtonClick);
    connect(this->ui->upButton, &QPushButton::clicked, this, &MainWindow::onUpButtonClick);
}

void MainWindow::setCurrentDir(const QString& path)
{
    this->ui->lineEdit->setText(path);

    if (QString oldDir{this->currentDir}; this->loadDirectory())
    {
        this->prevDirs.emplace(std::move(oldDir));
        std::stack<QString>{}.swap(this->nextDirs);
        this->checkButtonsEnabled();
    }
}

void MainWindow::stripSlashes() const // Still need to fix issue with multiple non-trailing slashes
{
    const QStringView path{this->ui->lineEdit->text()};
    qsizetype count{0};

    if (path.count('/') == path.length())
    {
        this->ui->lineEdit->setText("/");
        return;
    }

    for (QChar iter : std::views::reverse(path))
    {
        if (iter != '/') break;
        count++;
    }

    if (count == 0) return;
    this->ui->lineEdit->setText(this->ui->lineEdit->text().chopped(count));
}

void MainWindow::resizeEvent(QResizeEvent* const event)
{
    this->ui->layoutWidget->resize(event->size());
}

bool MainWindow::loadDirectory()
{
    this->stripSlashes();

    const std::string path{std::move(this->ui->lineEdit->text().toStdString())};

    if (std::error_code code; std::filesystem::is_directory(path, code))
    {
        this->ui->listWidget->clear();

        for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(path))
        {
            if (const std::string filename{entry.path().filename().string()}; !filename.empty() && !this->showHiddenFilesAction->isChecked() && filename.front() == '.') continue;

            this->ui->listWidget->addItem(entry.path().filename().c_str());
        }

        this->currentDir = this->ui->lineEdit->text();

        return true;
    }
    else
    {
        QErrorMessage errorMessage{this};
        errorMessage.showMessage(QString::fromStdString(std::format("Error reading directory {}: {}", path, code.message())));
        errorMessage.exec();

        return false;
    }
}

void MainWindow::onEntryActivate(const QListWidgetItem* const item)
{
    if (const std::string path{std::move(this->currentDir.toStdString() + (this->currentDir == "/" ? "" : "/") + item->text().toStdString())}; std::filesystem::is_directory(path))
        this->setCurrentDir(QString::fromStdString(path));
}

void MainWindow::onHomeButtonClick()
{
    this->setCurrentDir(std::getenv("HOME"));
}

void MainWindow::onLineEditReturned()
{
    this->setCurrentDir(this->ui->lineEdit->text());
}

void MainWindow::onNextButtonClick()
{
    this->ui->lineEdit->setText(this->nextDirs.top());

    if (QString oldDir{this->currentDir}; this->loadDirectory())
    {
        this->nextDirs.pop();
        this->prevDirs.emplace(std::move(oldDir));
        this->checkButtonsEnabled();
    }
}

void MainWindow::onPrevButtonClick()
{
    this->ui->lineEdit->setText(this->prevDirs.top());

    if (QString oldDir{this->currentDir}; this->loadDirectory())
    {
        this->prevDirs.pop();
        this->nextDirs.emplace(std::move(oldDir));
        this->checkButtonsEnabled();
    }
}

void MainWindow::onReloadButtonClick()
{
    this->ui->lineEdit->setText(this->currentDir);
    this->loadDirectory();
}

void MainWindow::onUpButtonClick()
{
    if (this->currentDir == "/") return;

    if (this->currentDir.count("/") == 1)
    {
        this->ui->lineEdit->setText("/");
    }
    else
    {
        const qsizetype lastSlashIndex{this->currentDir.lastIndexOf('/')};
        this->ui->lineEdit->setText(this->currentDir.sliced(0, lastSlashIndex));
    }

    if (QString oldDir{this->currentDir}; this->loadDirectory())
    {
        this->prevDirs.emplace(std::move(oldDir));
        std::stack<QString>{}.swap(this->nextDirs);
        this->checkButtonsEnabled();
    }
}