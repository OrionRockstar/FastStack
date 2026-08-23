#pragma once

#include "MenuBar.h"
#include "Workspace.h"
#include "ToolBar.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

private:
    //Ui::FastStackClass ui;
    Workspace* m_workspace;
    MenuBar* m_menubar;

    ToolBar* m_toolbar;

public:
    MainWindow(QWidget* parent = nullptr);

    Workspace* workspace()const { return m_workspace; }

    ToolBar* toolbar()const { return m_toolbar; }

    inline static MainWindow* recast(QWidget* ptr) {
        return dynamic_cast<MainWindow*>(ptr);
    }
};