#include "pch.h"
#include "FastStack.h"

class DarkPalette : public QPalette {
public:
    DarkPalette() {
        this->setColor(QPalette::Window, QColor(39, 39, 39));
        //this->setColor(QPalette::Inactive, QPalette::Window, QColor(69, 69, 69));
        //this->setColor(QPalette::Disabled, QPalette::Window, QColor(69, 69, 69));

        this->setColor(QPalette::Text, Qt::black);

        this->setColor(QPalette::WindowText, Qt::white);
        this->setColor(QPalette::Button, QColor(128, 128, 128));
        this->setColor(QPalette::ButtonText, Qt::black);


        this->setColor(QPalette::Disabled, QPalette::Base, QColor(96, 96, 96));
        this->setColor(QPalette::Active, QPalette::Base, QColor(169, 169, 169));
        this->setColor(QPalette::Inactive, QPalette::Base, QColor(169, 169, 169));
        this->setColor(QPalette::Disabled, QPalette::Text, QColor(128, 128, 128));

        this->setColor(QPalette::Highlight, QColor(69, 69, 69));

        this->setColor(QPalette::ToolTipBase, QColor(126, 126, 126));
        this->setColor(QPalette::Light, QColor(169,169,169));
        //this->setColor(QPalette::ToolTipText, Qt::white);

        //this->setColor(QPalette::Disabled, QPalette::Text, Qt::black);
        //this->setColor(QPalette::Active, QPalette::Text, Qt::white);
        //this->setColor(QPalette::Inactive, QPalette::Text, Qt::white);
    }

};

int main(int argc, char *argv[])
{
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::Round);
    //QGuiApplication::setAttribute(Qt::AA_DisableHighDpiScaling);

    QApplication::setStyle(QStyleFactory::create("Fusion"));

    //work to remove
    //QGuiApplication::setHighDpiScaleFactorRoundingPolicy( Qt::HighDpiScaleFactorRoundingPolicy::Floor);
    //qputenv("QT_USE_PHYSICAL_DPI","1");
    //qputenv("QT_SCREEN_SCALE_FACTOR", "1.25");
    //QApplication::sca
    //std::cout<<QApplication::primaryScreen() << "\n";

    //std::regex reg("[-]?([0-9]*[.])?[0-9]+");
    //std::string test = "LocEST.: 0.2588, 0.7822";

    //for (auto it = std::sregex_iterator(test.begin(), test.end(), reg); it != std::sregex_iterator(); ++it)
        //std::cout << std::smatch(*it).str() << "\n";

    qputenv("QT_SCALE_FACTOR", "1");
    //qputenv("QT_AUTO_SCREEN_SCALE_FACTOR", "1");
    //argv[1] = 'darkmode';
    QApplication a(argc, argv);
    QFont font = a.font();
    font.setPixelSize(15);
    a.setFont(font);
    //a.setStyle("darkmode");
    //QPalette dp;

    //DarkPalette dp;

    a.setPalette(DarkPalette());
    FastStack w;
    w.show();
    return a.exec();
}
