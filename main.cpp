#include <QApplication>
#include "MusicPlayerGUI.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    MusicPlayerGUI w;
    w.show();
    return app.exec();
}
