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
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::loadDirectory()
{
    this->stripTrailingSlashes();

    const std::string data{this->ui->lineEdit->text().toUtf8().constData()};

    if (this->ui->lineEdit->text() == this->currentDir) return;

    if (std::error_code code; std::filesystem::is_directory(data, code))
    {
        this->ui->listWidget->clear();

        for (const auto& entry : std::filesystem::directory_iterator(data))
        {
            this->ui->listWidget->addItem(entry.path().filename().c_str());
        }

        this->currentDir = this->ui->lineEdit->text();
    }
    else
    {
        QErrorMessage errorMessage{this};
        errorMessage.showMessage(std::format("Error reading directory {}: {}", data, code.message()).data());
        errorMessage.exec();
    }
}

void MainWindow::stripTrailingSlashes() const
{
    const QStringView path{this->ui->lineEdit->text()};
    qint32 count = 0;

    for (QChar iter : std::views::reverse(path))
    {
        if (iter != '/') break;
        count++;
    }

    if (count == 0) return;
    this->ui->lineEdit->setText(this->ui->lineEdit->text().chopped(count));
}