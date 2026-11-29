#include "pch.h"
#include "MainWindow.h"
#include "CustomWidgets.h"
#include "ImageCaptureDialog.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {

    //this->setAcceptDrops(true);

    QApplication::setWindowIcon(QIcon("./Icons\\fast_stack_icon.png"));
    //QApplication::setDoubleClickInterval(250);


    this->setWindowTitle("FastStack");
    this->resize(this->screen()->availableSize());
    this->setWindowState(Qt::WindowState::WindowMaximized);

    m_workspace = new Workspace(this);
    this->setCentralWidget(m_workspace);

    m_menubar = new MenuBar(this);
    this->setMenuBar(m_menubar);

    connect(m_workspace, &Workspace::imageWindowCreated, m_menubar, &MenuBar::onWindowOpen);
    connect(m_workspace, &Workspace::imageWindowClosed, m_menubar, &MenuBar::onWindowClose);

    m_toolbar = new ToolBar(this);
    this->addToolBar(Qt::ToolBarArea::BottomToolBarArea, m_toolbar);

    //ImageCaptureDialog* icd = new ImageCaptureDialog(m_workspace);
    //icd->show();

    //SequenceItemWidget* siw = new SequenceItemWidget(SequenceItem(), m_workspace);
    connect(m_workspace, &Workspace::imageActivated, m_toolbar->imageInformationLabel(), &ImageInformationLabel::displayText);
}