#include "main_window.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    const QApplication app{argc, argv};
    MainWindow window{};

    window.resize(640, 480);
    window.show();
    window.setWindowTitle("NManager");

    return QApplication::exec();
}