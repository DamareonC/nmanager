#include <giomm.h>

#include "./ui_main_window.h"
#include "main_window.hpp"

#include <filesystem>
#include <fstream>

#include <QDesktopServices>
#include <QFile>
#include <QInputDialog>

namespace fs = std::filesystem;

constexpr int ERROR_CODE_OK{};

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
                this->showErrorMessage("You must restore the file before opening it.");
            }
        }
        else
        {
            this->showErrorMessage("Error loading trash folder.");
        }
    }
    else
    {
        const std::string path{
            this->currentDir.toStdString() + (this->currentDir == "/" ? "" : "/") + item->text().toStdString()
        };
        std::error_code code{};

        if (fs::is_directory(path, code))
        {
            this->setCurrentDir(QString::fromStdString(path));
        }
        else if (code.value() == ERROR_CODE_OK && fs::is_regular_file(path, code))
        {
            QDesktopServices::openUrl(QUrl::fromLocalFile(path.c_str()));
        }
        else if (code.value() != ERROR_CODE_OK)
        {
            this->showErrorMessage("Error reading path ", path, code.message());
        }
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

    QString oldDir{std::move(this->currentDir)};

    if (this->loadDirectory())
    {
        this->nextDirs.pop();
        this->prevDirs.emplace(std::move(oldDir));
        this->checkButtonsEnabled();
    }
}

void MainWindow::onPrevButtonClick()
{
    this->ui->lineEdit->setText(this->prevDirs.top());

    QString oldDir{std::move(this->currentDir)};

    if (this->loadDirectory())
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
    if (this->currentDir == "/")
    {
        return;
    }

    if (this->currentDir.count("/") == 1)
    {
        this->ui->lineEdit->setText("/");
    }
    else
    {
        const qsizetype lastSlashIndex{this->currentDir.lastIndexOf('/')};
        this->ui->lineEdit->setText(this->currentDir.sliced(0, lastSlashIndex));
    }

    QString oldDir{std::move(this->currentDir)};

    if (this->loadDirectory())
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
    const QString input{QInputDialog::getText(this, tr("Add New File"), tr("File name: "), QLineEdit::Normal, "", &ok)};

    if (ok)
    {
        if (input.isEmpty())
        {
            this->showErrorMessage("File name cannot be empty.");
            return;
        }

        const fs::path path{this->currentDir.toStdString() + "/" + input.toStdString()};
        std::error_code code{};

        if (fs::exists(path, code))
        {
            if (this->showWarningMessage(
                    "Overwrite Existing File?",
                    "This will overwrite the file, and thus cannot be undone. Are you sure you want to continue?"))
            {
                return;
            }
        }
        else if (code.value() != ERROR_CODE_OK)
        {
            this->showErrorMessage("Error reading path ", path.string(), code.message());
            return;
        }

        std::ofstream file{path};

        if (file.is_open())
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
    const QString input{QInputDialog::getText(this, tr("Add New Folder"), tr("Folder name: "), QLineEdit::Normal, "",
                                              &ok)};

    if (ok)
    {
        if (input.isEmpty())
        {
            this->showErrorMessage("Folder name cannot be empty.");
            return;
        }

        std::error_code code{};

        if (fs::create_directory(this->currentDir.toStdString() + "/" + input.toStdString(), code))
        {
            this->loadDirectory();
        }
        else
        {
            this->showErrorMessage("Error creating folder ", input.toStdString(), code.message());
        }
    }
}

void MainWindow::onMoveToTrashAction()
{
    if (!QFile::supportsMoveToTrash())
    {
        this->showErrorMessage("Cannot use trash folder: Operating system not supported");
    }

    const QList selectedItems{this->ui->listWidget->selectedItems()};
    QList<fs::path> paths{};
    std::error_code code{};

    paths.reserve(selectedItems.size());

    for (const QListWidgetItem* const item : selectedItems)
    {
        paths.emplace_back((this->currentDir != "/" ? this->currentDir.toStdString() : "") + "/" +
                           item->text().toStdString());
    }

    for (const fs::path& path : paths)
    {
        if (fs::exists(path, code))
        {
            if (!QFile::moveToTrash(path.c_str()))
            {
                this->showErrorMessage("Could not move to trash");
            }
        }
        else if (code.value() != ERROR_CODE_OK)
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
    {
        paths.emplace_back(this->currentDir.toStdString() + (this->currentDir != "trash:///" ? "/" : "") +
                           item->text().toStdString());
    }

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
            {
                restoredParent->make_directory_with_parents();
            }

            if (!trashedFile->move(restoredFile))
            {
                this->showErrorMessage("The file/folder could not be restored.");
            }
        }
        catch (const Gio::Error& e)
        {
            if (e.code() == Gio::Error::Code::NOT_FOUND)
            {
                this->showErrorMessage("Error restoring ", path, e.what());
            }
        }
    }

    this->loadDirectory();
}

void MainWindow::onPermanentlyDeleteAction()
{
    if (this->ui->listWidget->currentItem() == nullptr ||
        this->showWarningMessage("Permanently Delete File/Folder?",
                                 "This will permanently delete the file/folder, and thus cannot be undone. Are you "
                                 "sure you want to continue?"))
    {
        return;
    }

    const QList<QListWidgetItem*> selectedItems{this->ui->listWidget->selectedItems()};
    QList<fs::path> paths{};

    paths.reserve(selectedItems.size());

    if (this->currentDir.startsWith("trash:///"))
    {
        for (const QListWidgetItem* const item : selectedItems)
        {
            paths.emplace_back(this->currentDir.toStdString() + (this->currentDir != "trash:///" ? "/" : "") +
                               item->text().toStdString());
        }

        for (const fs::path& path : paths)
        {
            try
            {
                const Glib::RefPtr<Gio::File> trashedFile{Gio::File::create_for_uri(path)};

                if (!trashedFile->remove())
                {
                    this->showErrorMessage("The file/folder could not be deleted.");
                }
            }
            catch (const Gio::Error& e)
            {
                if (e.code() == Gio::Error::Code::NOT_FOUND)
                {
                    this->showErrorMessage("Error deleting ", path, e.what());
                }
            }
        }
    }
    else
    {
        std::error_code code{};

        for (const QListWidgetItem* const item : selectedItems)
        {
            paths.emplace_back((this->currentDir != "/" ? this->currentDir.toStdString() : "") + "/" +
                               item->text().toStdString());
        }

        for (const fs::path& path : paths)
        {
            if (fs::exists(path, code))
            {
                if (fs::is_directory(path, code))
                {
                    if (fs::remove_all(path, code) == static_cast<std::uintmax_t>(-1))
                    {
                        this->showErrorMessage("Error deleting folder ", path.string(), code.message());
                    }
                }
                else if (code.value() == ERROR_CODE_OK && fs::is_regular_file(path, code))
                {
                    if (!fs::remove(path, code))
                    {
                        this->showErrorMessage("Error deleting file ", path.string(), code.message());
                    }
                }
                else if (code.value() != ERROR_CODE_OK)
                {
                    this->showErrorMessage("Error reading path ", path.string(), code.message());
                }
            }
            else if (code.value() != ERROR_CODE_OK)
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
