#include <sailfishapp.h>
#include <QGuiApplication>
#include <QQuickView>
#include <QQmlContext>
#include <memory>
#include "translator.h"
int main(int argc, char **argv) {
    std::unique_ptr<QGuiApplication> app(SailfishApp::application(argc, argv));
    Translator translator;
    std::unique_ptr<QQuickView> view(SailfishApp::createView());
    view->rootContext()->setContextProperty("translator", &translator);
    view->setSource(SailfishApp::pathTo("qml/harbour-lingua.qml"));
    view->show();
    return app->exec();
}
