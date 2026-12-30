// Giomm header file is put first due to confilcts with Qt

#include <giomm.h>

#include "./ui_main_window.h"
#include "main_window.hpp"

#include <filesystem>

#include <QErrorMessage>
#include <QMessageBox>
#include <QResizeEvent>

namespace fs = std::filesystem;

constexpr int DEFAULT_LIST_CAPACITY{100};

MainWindow::MainWindow(QWidget* const parent)
    : QMainWindow(parent), ui{new Ui::MainWindow}, menu{std::make_unique<QMenu>()}
{
    this->ui->setupUi(this);
    this->ui->lineEdit->setText(std::getenv("HOME"));
    this->ui->menuButton->setMenu(this->menu.get());

    this->addNewFileAction = this->menu->addAction(tr("Add New File"));
    this->addNewFolderAction = this->menu->addAction(tr("Add New Folder"));
    this->moveToTrashAction = this->menu->addAction(tr("Move to Trash"));
    this->restoreFromTrashAction = this->menu->addAction(tr("Restore From Trash"));
    this->permanentlyDeleteAction = this->menu->addAction(tr("Permanently Delete"));
    this->menu->addSeparator();
    this->showHiddenFilesAction = this->menu->addAction(tr("Show Hidden Files"));
    this->showHiddenFilesAction->setCheckable(true);
    this->showHiddenFilesAction->setChecked(true);

    Gio::init();
    this->loadDirectory();
    this->checkButtonsEnabled();
    this->connectWidgets();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::checkButtonsEnabled() const
{
    this->ui->prevButton->setEnabled(!this->prevDirs.empty());
    this->ui->nextButton->setEnabled(!this->nextDirs.empty());
    this->ui->upButton->setEnabled(this->currentDir != "/");
    this->ui->homeButton->setEnabled(this->currentDir != std::getenv("HOME"));
    this->ui->trashButton->setEnabled(this->currentDir != "trash:///");
    this->addNewFileAction->setEnabled(this->currentDir != "trash:///");
    this->addNewFolderAction->setEnabled(this->currentDir != "trash:///");
    this->moveToTrashAction->setEnabled(this->currentDir != "trash:///");
    this->restoreFromTrashAction->setEnabled(this->currentDir == "trash:///");
    this->addNewFileAction->setVisible(this->currentDir != "trash:///");
    this->addNewFolderAction->setVisible(this->currentDir != "trash:///");
    this->moveToTrashAction->setVisible(this->currentDir != "trash:///");
    this->restoreFromTrashAction->setVisible(this->currentDir == "trash:///");
}

void MainWindow::connectWidgets()
{
    connect(this->ui->homeButton, &QPushButton::clicked, this, &MainWindow::onHomeButtonClick);
    connect(this->ui->lineEdit, &QLineEdit::returnPressed, this, &MainWindow::onLineEditReturned);
    connect(this->ui->listWidget, &QListWidget::itemActivated, this, &MainWindow::onEntryActivate);
    connect(this->ui->nextButton, &QPushButton::clicked, this, &MainWindow::onNextButtonClick);
    connect(this->ui->prevButton, &QPushButton::clicked, this, &MainWindow::onPrevButtonClick);
    connect(this->ui->reloadButton, &QPushButton::clicked, this, &MainWindow::onReloadButtonClick);
    connect(this->ui->upButton, &QPushButton::clicked, this, &MainWindow::onUpButtonClick);
    connect(this->ui->trashButton, &QPushButton::clicked, this, &MainWindow::onTrashButtonClick);
    connect(this->addNewFileAction, &QAction::triggered, this, &MainWindow::onAddNewFileAction);
    connect(this->addNewFolderAction, &QAction::triggered, this, &MainWindow::onAddNewFolderAction);
    connect(this->moveToTrashAction, &QAction::triggered, this, &MainWindow::onMoveToTrashAction);
    connect(this->restoreFromTrashAction, &QAction::triggered, this, &MainWindow::onRestoreFromTrashAction);
    connect(this->permanentlyDeleteAction, &QAction::triggered, this, &MainWindow::onPermanentlyDeleteAction);
    connect(this->showHiddenFilesAction, &QAction::triggered, this, [this] { this->loadDirectory(); });
}

void MainWindow::setCurrentDir(const QString& path)
{
    this->ui->lineEdit->setText(path);

    QString oldDir{std::move(this->currentDir)};

    if (this->loadDirectory() && oldDir != this->currentDir)
    {
        this->prevDirs.emplace(std::move(oldDir));
        std::stack<QString>{}.swap(this->nextDirs);
        this->checkButtonsEnabled();
    }
}

void MainWindow::stripSlashes() const
{
    const QString path{this->ui->lineEdit->text()};
    QList tokens{path.split('/')};
    QString newPath{};

    tokens.removeAll("");

    if (tokens.empty())
    {
        newPath = '/';
    }
    else
    {
        if (tokens.first() == "trash:")
        {
            newPath.append("trash:///");
            tokens.removeFirst();
        }

        for (const QString& token : tokens)
        {
            newPath.append(newPath == "trash:///" ? "" : "/").append(token);
        }
    }

    this->ui->lineEdit->setText(newPath);
}

void MainWindow::resizeEvent(QResizeEvent* const event)
{
    this->ui->layoutWidget->resize(event->size());
}

void MainWindow::showErrorMessage(const char* message, const std::string& entry, const std::string& what)
{
    QErrorMessage errorMessage{this};
    errorMessage.showMessage(tr(message) + entry.c_str() + ": " + tr(what.c_str()));
    errorMessage.exec();
}

void MainWindow::showErrorMessage(const char* message)
{
    QErrorMessage errorMessage{this};
    errorMessage.showMessage(tr(message));
    errorMessage.exec();
}

bool MainWindow::loadDirectory()
{
    this->stripSlashes();

    if (this->ui->lineEdit->text().startsWith("trash:///"))
    {
        const Glib::RefPtr<Gio::File> file{Gio::File::create_for_uri(this->ui->lineEdit->text().toStdString())};
        const Glib::RefPtr<Gio::FileEnumerator> iterator{file->enumerate_children("standard::*")};
        Glib::RefPtr<const Gio::FileInfo> fileInfo{};

        if (file && iterator)
        {
            this->ui->listWidget->clear();

            QStringList dirs{};
            QStringList files{};

            dirs.reserve(DEFAULT_LIST_CAPACITY);
            files.reserve(DEFAULT_LIST_CAPACITY);

            while ((fileInfo = iterator->next_file()).get() != nullptr)
            {
                const std::string filename{fileInfo->get_display_name()};

                if (!filename.empty() && !this->showHiddenFilesAction->isChecked() && filename.front() == '.')
                {
                    continue;
                }

                if (fileInfo->get_file_type() == Gio::FILE_TYPE_DIRECTORY)
                {
                    dirs.emplace_back(fileInfo->get_display_name().c_str());
                }
                else
                {
                    files.emplace_back(fileInfo->get_display_name().c_str());
                }
            }

            dirs.sort();
            files.sort();
            this->ui->listWidget->addItems(dirs);
            this->ui->listWidget->addItems(files);

            this->currentDir = file->get_uri().c_str();
            return true;
        }
        else
        {
            return false;
        }
    }
    else
    {
        const std::string path{this->ui->lineEdit->text().toStdString()};
        std::error_code code{};

        if (fs::is_directory(path, code))
        {
            this->ui->listWidget->clear();

            QStringList dirs{};
            QStringList files{};

            dirs.reserve(DEFAULT_LIST_CAPACITY);
            files.reserve(DEFAULT_LIST_CAPACITY);

            try
            {
                for (const fs::directory_entry& entry : fs::directory_iterator{path})
                {
                    const std::string filename{entry.path().filename().string()};

                    if (!filename.empty() && !this->showHiddenFilesAction->isChecked() && filename.front() == '.')
                    {
                        continue;
                    }

                    if (entry.is_directory())
                    {
                        dirs.emplace_back(entry.path().filename().c_str());
                    }
                    else
                    {
                        files.emplace_back(entry.path().filename().c_str());
                    }
                }
            }
            catch (const std::exception& e)
            {
                this->showErrorMessage("Error reading directory ", path, e.what());
                return false;
            }

            dirs.sort();
            files.sort();
            this->ui->listWidget->addItems(dirs);
            this->ui->listWidget->addItems(files);

            this->currentDir = this->ui->lineEdit->text();
            return true;
        }
        else
        {
            this->showErrorMessage("Error reading directory ", path, code.message());
            return false;
        }
    }
}

bool MainWindow::showWarningMessage(const char* title, const char* message)
{
    QMessageBox messageBox{this};
    messageBox.setText(tr(title));
    messageBox.setInformativeText(tr(message));
    messageBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);

    return messageBox.exec() == QMessageBox::No;
}
