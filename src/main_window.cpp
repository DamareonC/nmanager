#include "main_window.h"
#include "./ui_main_window.h"

#include <filesystem>

#include <QErrorMessage>
#include <QResizeEvent>

MainWindow::MainWindow(QWidget* const parent) : QMainWindow(parent), ui{new Ui::MainWindow}, currentDir{}
{
    this->ui->setupUi(this);
    this->ui->lineEdit->setText(std::getenv("HOME"));
    this->loadDirectory();

    connect(this->ui->lineEdit, &QLineEdit::returnPressed, this, &MainWindow::loadDirectory);
    connect(this->ui->listWidget, &QListWidget::itemActivated, this, &MainWindow::onEntryActivate);
    connect(this->ui->homeButton, &QPushButton::clicked, this, &MainWindow::onHomeButtonClick);
    connect(this->ui->reloadButton, &QPushButton::clicked, this, &MainWindow::onReloadButtonClick);
    connect(this->ui->upButton, &QPushButton::clicked, this, &MainWindow::onUpButtonClick);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::stripSlashes() const //Still need to fix issue with multiple non-trailing slashes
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

void MainWindow::loadDirectory()
{
    this->stripSlashes();

    const std::string path{std::move(this->ui->lineEdit->text().toStdString())};

    if (std::error_code code; std::filesystem::is_directory(path, code))
    {
        this->ui->listWidget->clear();

        for (const auto& entry : std::filesystem::directory_iterator(path))
        {
            this->ui->listWidget->addItem(entry.path().filename().c_str());
        }

        this->currentDir = std::move(this->ui->lineEdit->text());
    }
    else
    {
        QErrorMessage errorMessage{this};
        errorMessage.showMessage(QString::fromStdString(std::format("Error reading directory {}: {}", path, code.message())));
        errorMessage.exec();
    }
}

void MainWindow::onEntryActivate(const QListWidgetItem* const item)
{
    const std::string separator{this->currentDir == "/" ? "" : "/"};
    const std::string path{std::move(this->currentDir.toStdString() + separator + item->text().toStdString())};

    if (std::filesystem::is_directory(path))
    {
        this->ui->lineEdit->setText(QString::fromStdString(path));
        this->loadDirectory();
    }
}

void MainWindow::onHomeButtonClick()
{
    const char* const home{std::getenv("HOME")};

    this->ui->lineEdit->setText(home);
    this->loadDirectory();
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

    this->loadDirectory();
}