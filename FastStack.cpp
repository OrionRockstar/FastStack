#include "pch.h"
#include "FastStack.h"

FastStack::FastStack(int argc, char** argv) : QApplication(argc, argv) {

    setPalette(DarkPalette());
    QFont font = this->font();
    font.setPixelSize(15);
    setFont(font);

    m_mainwindow = std::make_unique<MainWindow>();
    m_mainwindow->show();

    if (argc > 1) {
        QMetaObject::invokeMethod(this, [this]() {
            QTimer::singleShot(1'000, [this]() {
                auto args = arguments();
                for (int i = 1; i < args.size(); ++i) {
                    Status status = ImageFileReader(m_mainwindow->workspace()).read(args[i].toStdString());
                    if (!status)
                        QMessageBox().information(m_mainwindow->workspace(), "", status.message);
                }
                });
            }, Qt::QueuedConnection);
    }
}

