#include "main_window.h"
#include "./ui_main_window.h"

#include <filesystem>

#include <QErrorMessage>

MainWindow::MainWindow(QWidget* const parent) : QMainWindow(parent), ui{new Ui::MainWindow}, currentDir{}
{
    this->ui->setupUi(this);
    this->ui->lineEdit->setText(std::getenv("HOME"));
    this->loadDirectory();

    connect(this->ui->lineEdit, &QLineEdit::returnPressed, this, &MainWindow::loadDirectory);
    connect(this->ui->listWidget, &QListWidget::itemDoubleClicked, this, &MainWindow::onEntryClick);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::loadDirectory()
{
    this->stripTrailingSlashes();

    const std::string data{std::move(this->ui->lineEdit->text().toStdString())};

    if (this->ui->lineEdit->text() == this->currentDir) return;

    if (std::error_code code; std::filesystem::is_directory(data, code))
    {
        this->ui->listWidget->clear();

        for (const auto& entry : std::filesystem::directory_iterator(data))
        {
            this->ui->listWidget->addItem(entry.path().filename().c_str());
        }

        this->currentDir = std::move(this->ui->lineEdit->text());
    }
    else
    {
        QErrorMessage errorMessage{this};
        errorMessage.showMessage(QString::fromStdString(std::format("Error reading directory {}: {}", data, code.message())));
        errorMessage.exec();
    }
}

void MainWindow::stripTrailingSlashes() const
{
    const QStringView path{this->ui->lineEdit->text()};
    qint32 count{0};

    for (QChar iter : std::views::reverse(path))
    {
        if (iter != '/') break;
        count++;
    }

    if (count == 0) return;
    this->ui->lineEdit->setText(this->ui->lineEdit->text().chopped(count));
}

void MainWindow::onEntryClick(QListWidgetItem* const item)
{
    std::string path{std::move(this->currentDir.toStdString() + "/" + item->text().toStdString())};

    if (std::filesystem::is_directory(path))
    {
        this->ui->lineEdit->setText(QString::fromStdString(path));
        this->loadDirectory();
    }
}