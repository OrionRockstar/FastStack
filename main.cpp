#include "pch.h"
#include "FastStack.h"
#include "windows.h"


int main(int argc, char *argv[])
{
    SetConsoleOutputCP(CP_UTF8);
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

    //std::cout << argc << "\n";

    qputenv("QT_SCALE_FACTOR", "1");
    //qputenv("QT_AUTO_SCREEN_SCALE_FACTOR", "1");
    //argv[1] = 'darkmode';
    FastStack a(argc, argv);
    //std::this_thread::sleep_for(std::chrono::milliseconds(5'000));
    //QFont font = a.font();
    //font.setPixelSize(15);
    //a.setFont(font);

    //std::cout << argv[1]<<"\n";

    //if (argc > 1)
        //QString initialFile = QString::fromLocal8Bit(argv[1]);
    //a.setStyle("darkmode");

    //MainWindow w;
    //w.show();
    //if (argc > 1)
        //w.openFile(argv[1]);
    //w.workspace()->drop
    return a.exec();
}
