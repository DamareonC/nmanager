#include "main_window.h"
#include "./ui_main_window.h"

#include <filesystem>

#include <QErrorMessage>

MainWindow::MainWindow(QWidget* const parent) : QMainWindow(parent), ui{new Ui::MainWindow}
{
    this->ui->setupUi(this);

    const std::string path{std::getenv("HOME")};

    if (std::error_code code; std::filesystem::is_directory(path, code))
    {
        this->ui->lineEdit->setText(path.c_str());

        for (const auto& entry : std::filesystem::directory_iterator(path))
        {
            this->ui->listWidget->addItem(entry.path().filename().c_str());
        }
    }
    else
    {
        QErrorMessage errorMessage{this};
        errorMessage.showMessage(std::format("Error reading directory {}: {}", path, code.message()).data());
        errorMessage.exec();
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}