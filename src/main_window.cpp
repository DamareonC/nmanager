// Giomm header file is put first due to confilcts with Qt

#include <giomm.h>

#include "./ui_main_window.h"
#include "main_window.h"

#include <filesystem>
#include <fstream>

#include <QDesktopServices>
#include <QErrorMessage>
#include <QFile>
#include <QInputDialog>
#include <QMessageBox>
#include <QResizeEvent>
#include <QUrl>

namespace fs = std::filesystem;

MainWindow::MainWindow(QWidget* const parent) : QMainWindow(parent), ui{new Ui::MainWindow}, menu{std::make_unique<QMenu>()}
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

    if (QString oldDir{std::move(this->currentDir)}; this->loadDirectory() && oldDir != this->currentDir)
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
            newPath.append(newPath == "trash:///" ? "" : "/").append(token);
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

            while ((fileInfo = iterator->next_file()).get() != nullptr)
            {
                if (const std::string filename{fileInfo->get_display_name()}; !filename.empty() && !this->showHiddenFilesAction->isChecked() && filename.front() == '.') continue;
                this->ui->listWidget->addItem(fileInfo->get_display_name().c_str());
            }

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

        if (std::error_code code{}; fs::is_directory(path, code))
        {
            this->ui->listWidget->clear();

            try
            {
                for (const fs::directory_entry& entry : fs::directory_iterator{path})
                {
                    if (const std::string filename{entry.path().filename().string()}; !filename.empty() && !this->showHiddenFilesAction->isChecked() && filename.front() == '.') continue;
                    this->ui->listWidget->addItem(entry.path().filename().c_str());
                }
            }
            catch (const std::exception& e)
            {
                this->showErrorMessage("Error reading directory ", path, e.what());
                return false;
            }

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

void MainWindow::onEntryActivate(const QListWidgetItem* const item)
{
    if (this->ui->lineEdit->text().startsWith("trash:///"))
    {
        const QString path{this->currentDir + (this->currentDir == "trash:///" ? "" : "/") + item->text()};
        const Glib::RefPtr<const Gio::File> file{Gio::File::create_for_uri(path.toStdString())};
        const Glib::RefPtr<const Gio::FileInfo> fileInfo{file->query_info()};

        if (file && fileInfo)
        {
            if (fileInfo->get_file_type() == Gio::FILE_TYPE_DIRECTORY)
            {
                this->setCurrentDir(file->get_uri().c_str());
            }
            else if (fileInfo->get_file_type() == Gio::FILE_TYPE_REGULAR)
            {
                // QDesktopServices::openUrl(QUrl::fromLocalFile(file->uri())); // Opening file in trash folder is apparently different, implementing later
            }
        }
        else
        {
            this->showErrorMessage("Error loading trash folder.");
        }
    }
    else
    {
        const std::string path{this->currentDir.toStdString() + (this->currentDir == "/" ? "" : "/") + item->text().toStdString()};

        if (std::error_code code{}; fs::is_directory(path, code))
            this->setCurrentDir(QString::fromStdString(path));
        else if (code.value() == 0 && fs::is_regular_file(path, code))
            QDesktopServices::openUrl(QUrl::fromLocalFile(path.c_str()));
        else if (code.value() != 0)
            this->showErrorMessage("Error reading path ", path, code.message());
    }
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

    if (QString oldDir{std::move(this->currentDir)}; this->loadDirectory())
    {
        this->nextDirs.pop();
        this->prevDirs.emplace(std::move(oldDir));
        this->checkButtonsEnabled();
    }
}

void MainWindow::onPrevButtonClick()
{
    this->ui->lineEdit->setText(this->prevDirs.top());

    if (QString oldDir{std::move(this->currentDir)}; this->loadDirectory())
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

    if (QString oldDir{std::move(this->currentDir)}; this->loadDirectory())
    {
        this->prevDirs.emplace(std::move(oldDir));
        std::stack<QString>{}.swap(this->nextDirs);
        this->checkButtonsEnabled();
    }
}

void MainWindow::onTrashButtonClick()
{
    this->setCurrentDir("trash:///");
}

void MainWindow::onAddNewFileAction()
{
    bool ok{};

    if (const QString input{QInputDialog::getText(this, tr("Add New File"), tr("File name: "), QLineEdit::Normal, "", &ok)}; ok)
    {
        if (input.isEmpty())
        {
            this->showErrorMessage("File name cannot be empty.");
            return;
        }

        const fs::path path{this->currentDir.toStdString() + "/" + input.toStdString()};

        if (std::error_code code{}; fs::exists(path, code))
        {
            if (this->showWarningMessage("Overwrite Existing File?", "This will overwrite the file, and thus cannot be undone. Are you sure you want to continue?")) return;
        }
        else if (code.value() != 0)
        {
            this->showErrorMessage("Error reading path ", path.string(), code.message());
            return;
        }

        if (std::ofstream file{path}; file.is_open())
        {
            file.close();
            this->loadDirectory();
        }
        else
        {
            this->showErrorMessage("Error creating file.");
        }
    }
}

void MainWindow::onAddNewFolderAction()
{
    bool ok{};

    if (const QString input{QInputDialog::getText(this, tr("Add New Folder"), tr("Folder name: "), QLineEdit::Normal, "", &ok)}; ok)
    {
        if (input.isEmpty())
        {
            this->showErrorMessage("Folder name cannot be empty.");
            return;
        }

        if (std::error_code code{}; fs::create_directory(this->currentDir.toStdString() + "/" + input.toStdString(), code))
            this->loadDirectory();
        else
            this->showErrorMessage("Error creating folder ", input.toStdString(), code.message());
    }
}

void MainWindow::onMoveToTrashAction()
{
    if (!QFile::supportsMoveToTrash())
        this->showErrorMessage("Cannot use trash folder: Operating system not supported");

    const QList selectedItems{this->ui->listWidget->selectedItems()};
    QList<fs::path> paths{};
    std::error_code code{};

    paths.reserve(selectedItems.size());

    for (const QListWidgetItem* const item : selectedItems)
        paths.emplace_back((this->currentDir != "/" ? this->currentDir.toStdString() : "") + "/" + item->text().toStdString());

    for (const fs::path& path : paths)
    {
        if (fs::exists(path, code))
        {
            if (!QFile::moveToTrash(path.c_str()))
                this->showErrorMessage("Could not move to trash");
        }
        else if (code.value() != 0)
        {
            this->showErrorMessage("Error reading path ", path.string(), code.message());
        }
        else
        {
            this->showErrorMessage("Error reading path ", path.string(), "Path does not exist.");
        }
    }

    this->loadDirectory();
}

void MainWindow::onRestoreFromTrashAction()
{
    const QList selectedItems{this->ui->listWidget->selectedItems()};
    QList<fs::path> paths{};
    Glib::RefPtr<Gio::File> trashedFile{};
    Glib::RefPtr<Gio::File> restoredFile{};
    Glib::RefPtr<Gio::File> restoredParent{};
    Glib::RefPtr<const Gio::FileInfo> fileInfo{};
    std::string originalPath;

    paths.reserve(selectedItems.size());

    for (const QListWidgetItem* const item : selectedItems)
        paths.emplace_back(this->currentDir.toStdString() + (this->currentDir != "trash:///" ? "/" : "") + item->text().toStdString());

    for (const fs::path& path : paths)
    {
        try
        {
            trashedFile = Gio::File::create_for_uri(path);
            fileInfo = trashedFile->query_info("trash::orig-path");
            originalPath = fileInfo->get_attribute_as_string("trash::orig-path");
            restoredFile = Gio::File::create_for_path(originalPath);
            restoredParent = restoredFile->get_parent();

            if (restoredParent && !restoredParent->query_exists())
                restoredParent->make_directory_with_parents();

            if (!trashedFile->move(restoredFile))
            {
                this->showErrorMessage("The file/folder could not be restored.");
            }
        }
        catch (const Gio::Error& e)
        {
            if (e.code() == Gio::Error::Code::NOT_FOUND)
                this->showErrorMessage("Error restoring ", path, e.what());
        }
    }

    this->loadDirectory();
}

void MainWindow::onPermanentlyDeleteAction()
{
    if (this->ui->listWidget->currentItem() == nullptr || this->showWarningMessage("Permanently Delete File/Folder?", "This will permanently delete the file/folder, and thus cannot be undone. Are you sure you want to continue?")) return;

    const QList selectedItems{this->ui->listWidget->selectedItems()};
    QList<fs::path> paths{};

    paths.reserve(selectedItems.size());

    if (this->currentDir.startsWith("trash:///"))
    {
        for (const QListWidgetItem* const item : selectedItems)
            paths.emplace_back(this->currentDir.toStdString() + (this->currentDir != "trash:///" ? "/" : "") + item->text().toStdString());

        for (const fs::path& path : paths)
        {
            try
            {
                Glib::RefPtr<Gio::File> trashedFile{Gio::File::create_for_uri(path)};

                if (!trashedFile->remove())
                {
                    this->showErrorMessage("The file/folder could not be deleted.");
                }
            }
            catch (const Gio::Error& e)
            {
                if (e.code() == Gio::Error::Code::NOT_FOUND)
                    this->showErrorMessage("Error deleting ", path, e.what());
            }
        }
    }
    else
    {
        std::error_code code{};

        for (const QListWidgetItem* const item : selectedItems)
            paths.emplace_back((this->currentDir != "/" ? this->currentDir.toStdString() : "") + "/" + item->text().toStdString());

        for (const fs::path& path : paths)
        {
            if (fs::exists(path, code))
            {
                if (fs::is_directory(path, code))
                {
                    if (fs::remove_all(path, code) == static_cast<std::uintmax_t>(-1))
                        this->showErrorMessage("Error deleting folder ", path.string(), code.message());
                }
                else if (code.value() == 0 && fs::is_regular_file(path, code))
                {
                    if (!fs::remove(path, code))
                        this->showErrorMessage("Error deleting file ", path.string(), code.message());
                }
                else if (code.value() != 0)
                {
                    this->showErrorMessage("Error reading path ", path.string(), code.message());
                }
            }
            else if (code.value() != 0)
            {
                this->showErrorMessage("Error reading path ", path.string(), code.message());
            }
            else
            {
                this->showErrorMessage("Error reading path ", path.string(), "Path does not exist.");
            }
        }
    }

    this->loadDirectory();
}