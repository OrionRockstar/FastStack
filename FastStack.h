#pragma once
#include "MainWindow.h"

struct DarkPalette : public QPalette {
    DarkPalette() {
        this->setColor(QPalette::Window, QColor(39, 39, 39));
        //this->setColor(QPalette::Inactive, QPalette::Window, QColor(69, 69, 69));
        //this->setColor(QPalette::Disabled, QPalette::Window, QColor(69, 69, 69));

        this->setColor(QPalette::Text, Qt::black);

        this->setColor(QPalette::WindowText, Qt::white);
        this->setColor(QPalette::Button, QColor(128, 128, 128));
        this->setColor(QPalette::Disabled, QPalette::Button, QColor(89, 89, 89));
        this->setColor(QPalette::ButtonText, Qt::black);


        this->setColor(QPalette::Disabled, QPalette::Base, QColor(96, 96, 96));
        this->setColor(QPalette::Active, QPalette::Base, QColor(169, 169, 169));
        this->setColor(QPalette::Inactive, QPalette::Base, QColor(169, 169, 169));
        this->setColor(QPalette::Disabled, QPalette::Text, QColor(128, 128, 128));

        this->setColor(QPalette::Highlight, QColor(69, 69, 69));

        this->setColor(QPalette::ToolTipBase, QColor(126, 126, 126));
        this->setColor(QPalette::Light, QColor(169, 169, 169));
        //this->setColor(QPalette::ToolTipText, Qt::white);

        //this->setColor(QPalette::Disabled, QPalette::Text, Qt::black);
        //this->setColor(QPalette::Active, QPalette::Text, Qt::white);
        //this->setColor(QPalette::Inactive, QPalette::Text, Qt::white);
    }

};

class FastStack : public QApplication {

    std::unique_ptr<MainWindow> m_mainwindow;

public:
    FastStack(int argc, char** argv);

    //MainWindow* mainWindow()const { return m_main_window.get(); }
};
