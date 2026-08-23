#include "pch.h"
#include "FastStack.h"

FastStack::FastStack(int& argc, char** argv) : QApplication(argc, argv) {

    setPalette(DarkPalette());
    QFont font = this->font();
    font.setPixelSize(15);
    setFont(font);

    m_main_window = std::make_unique<MainWindow>();
    m_main_window->show();

    if (argc > 1) {
        Status status = ImageFileReader(m_main_window->workspace()).read(argv[1]);
        if (!status)
            QMessageBox().information(m_main_window->workspace(), "", status.m_message);
    }
}

