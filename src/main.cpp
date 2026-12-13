// Entry point of the Qt GUI. TODO: replace the placeholder label with MainWindow.
#include <QApplication>
#include <QLabel>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QLabel label("Router Simulator - skeleton builds!");
    label.resize(400, 100);
    label.show();
    return app.exec();
}