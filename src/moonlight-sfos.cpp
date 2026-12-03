#include <QtQuick>
#include <appmodel.h>
#include <sailfishapp.h>

#include "computermanager.h"
#include "computermodel.h"
#include "gamepads.h"
#include "player.h"
#include "quickviewhelper.h"
#include "session.h"
#include "streamingpreferences.h"

int main(int argc, char *argv[])
{
    gst_init(&argc, &argv);
    qputenv("QT_QPA_GENERIC_PLUGINS", "evdevtablet");

    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    QSharedPointer<QQuickView> view(SailfishApp::createView());
    QuickViewHelper::setView(view.data());

    ComputerManager computerManager;
    ComputerModel computerModel(&computerManager);
    AppModel appModel(&computerManager);
    StreamingPreferences streamingPreferences;
    Session session(&computerManager, &streamingPreferences);
    view->installEventFilter(&session);

    view->rootContext()->setContextProperty("computerModel", &computerModel);
    view->rootContext()->setContextProperty("appModel", &appModel);
    view->rootContext()->setContextProperty("streamingPreferences", &streamingPreferences);
    view->rootContext()->setContextProperty("session", &session);

    qmlRegisterType<Player>("com.verdanditeam.moonlight", 1, 0, "Player");
    qmlRegisterType<Gamepads>("com.verdanditeam.moonlight", 1, 0, "Gamepads");
    qmlRegisterUncreatableType<ComputerModel>("com.verdanditeam.moonlight", 1, 0, "ComputerModel", QStringLiteral("Use the computerModel context property"));

    view->setSource(SailfishApp::pathTo("qml/moonlight-sfos.qml"));
    view->show();

    return app->exec();
}
