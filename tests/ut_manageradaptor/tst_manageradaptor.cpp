#include "tst_manageradaptor.h"
#include "core/resourceclient.h"
#include "core/resourcemanager.h"
#include "dbus/manageradaptor.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QSignalSpy>
#include <QTest>

void tst_ManagerAdaptor::init()
{
    m_mgr = new ResourceManager();
    m_adaptor = new ManagerAdaptor(m_mgr);
}

void tst_ManagerAdaptor::cleanup()
{
    delete m_adaptor;
    delete m_mgr;
}

void tst_ManagerAdaptor::testRegisterMessage()
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        "org.nemomobile.test", "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "register");
    // type, id, reqno, mandatory, optional, share, mask, class, mode, priority
    msg << 1 << 1u << 1u << 4u << 2u << 0u << 0u << "call" << "auto-release" << 50u;

    bool handled = m_adaptor->handleMessage(msg, QDBusConnection::sessionBus());
    QVERIFY(handled);
    QCOMPARE(m_mgr->clients().size(), 1);

    ResourceClient *client = m_mgr->clients().first();
    QCOMPARE(client->priority(), 50);
    QCOMPARE(client->serviceName(), QString("org.nemomobile.test"));
    QCOMPARE(client->mandatory(), 4u);
    QCOMPARE(client->optional(), 2u);
}

void tst_ManagerAdaptor::testAcquireMessage()
{
    // Register first
    QDBusMessage regMsg = QDBusMessage::createMethodCall(
        "org.nemomobile.test", "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "register");
    regMsg << 1 << 1u << 1u << 4u << 2u << 0u << 0u << "call" << "auto-release" << 50u;
    m_adaptor->handleMessage(regMsg, QDBusConnection::sessionBus());

    ResourceClient *client = m_mgr->clients().first();
    uint clientId = client->clientID();

           // Acquire
    QDBusMessage acqMsg = QDBusMessage::createMethodCall(
        client->serviceName(), "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "acquire");
    acqMsg << 3 << clientId << 42u;

    bool handled = m_adaptor->handleMessage(acqMsg, QDBusConnection::sessionBus());
    QVERIFY(handled);
    QCOMPARE(client->pendingReqno(), 42u);
}

static QDBusMessage managerCall(const QString& service, const QString& member)
{
    return QDBusMessage::createMethodCall(service, "/org/maemo/resource/manager", "org.maemo.resource.manager", member);
}

void tst_ManagerAdaptor::testClientsWithSameId()
{
    // Every process numbers its resource sets from 1
    const uint scaleButton = 1024;
    const uint audioPlayback = 1;
    QDBusMessage homeMsg = managerCall("org.nemomobile.home", "register");
    homeMsg << 0 << 1u << 1u << scaleButton << 0u << 0u << 0u << "home" << "event" << 2u;
    QDBusMessage musicMsg = managerCall("org.nemomobile.music", "register");
    musicMsg << 0 << 1u << 1u << audioPlayback << 0u << 0u << 0u << "music" << "player" << 2u;
    m_adaptor->handleMessage(homeMsg, QDBusConnection::sessionBus());
    m_adaptor->handleMessage(musicMsg, QDBusConnection::sessionBus());

    QSignalSpy granted(m_mgr, &ResourceManager::grantResource);
    QDBusMessage homeAcquire = managerCall("org.nemomobile.home", "acquire");
    homeAcquire << 3 << 1u << 2u;
    m_adaptor->handleMessage(homeAcquire, QDBusConnection::sessionBus());
    QCOMPARE(granted.count(), 1);
    QCOMPARE(granted.last().at(2).toUInt(), scaleButton);

    QDBusMessage musicAcquire = managerCall("org.nemomobile.music", "acquire");
    musicAcquire << 3 << 1u << 2u;
    m_adaptor->handleMessage(musicAcquire, QDBusConnection::sessionBus());
    QCOMPARE(granted.count(), 2);
    QCOMPARE(granted.last().at(2).toUInt(), audioPlayback);

    QVERIFY(m_mgr->findClient("org.nemomobile.home", 1)->hasResource("ScaleButton"));
    QVERIFY(m_mgr->findClient("org.nemomobile.music", 1)->hasResource("AudioPlayback"));
}

void tst_ManagerAdaptor::testUnregisterMessage()
{
    // Register
    QDBusMessage regMsg = QDBusMessage::createMethodCall(
        "org.nemomobile.test", "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "register");
    regMsg << 1 << 1u << 1u << 4u << 2u << 0u << 0u << "call" << "auto-release" << 50u;
    m_adaptor->handleMessage(regMsg, QDBusConnection::sessionBus());

    ResourceClient *client = m_mgr->clients().first();
    uint clientId = client->clientID();

           // Unregister
    QDBusMessage unregMsg = QDBusMessage::createMethodCall(
        client->serviceName(), "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "unregister");
    unregMsg << 0 << clientId << 0u;

    bool handled = m_adaptor->handleMessage(unregMsg, QDBusConnection::sessionBus());
    QVERIFY(handled);
    QCOMPARE(m_mgr->clients().size(), 0);
}

void tst_ManagerAdaptor::testReleaseMessage()
{
    // Register
    QDBusMessage regMsg = QDBusMessage::createMethodCall(
        "org.nemomobile.test", "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "register");
    regMsg << 1 << 1u << 1u << 4u << 2u << 0u << 0u << "call" << "auto-release" << 50u;
    m_adaptor->handleMessage(regMsg, QDBusConnection::sessionBus());

    ResourceClient *client = m_mgr->clients().first();
    uint clientId = client->clientID();

           // Grant some resource via manager
    m_mgr->requestResources(client, QStringList() << "AudioPlayback");
    QVERIFY(client->hasResource("AudioPlayback"));

           // Release
    QDBusMessage relMsg = QDBusMessage::createMethodCall(
        client->serviceName(), "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "release");
    relMsg << 0 << clientId << 1u;

    bool handled = m_adaptor->handleMessage(relMsg, QDBusConnection::sessionBus());
    QVERIFY(handled);
    QVERIFY(!client->hasResource("AudioPlayback"));
}

void tst_ManagerAdaptor::testUpdateMessage()
{
    // Register
    QDBusMessage regMsg = QDBusMessage::createMethodCall(
        "org.nemomobile.test", "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "register");
    regMsg << 1 << 1u << 1u << 4u << 2u << 0u << 0u << "call" << "auto-release" << 50u;
    m_adaptor->handleMessage(regMsg, QDBusConnection::sessionBus());

    ResourceClient *client = m_mgr->clients().first();
    uint clientId = client->clientID();

           // Update
    QDBusMessage updMsg = QDBusMessage::createMethodCall(
        client->serviceName(), "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "update");
    updMsg << 0 << clientId << 10u << 8u << 4u << 1u << 0u << "call" << "auto-release" << 100u;

    bool handled = m_adaptor->handleMessage(updMsg, QDBusConnection::sessionBus());
    QVERIFY(handled);
    QCOMPARE(client->mandatory(), 8u);
    QCOMPARE(client->optional(), 4u);
    QCOMPARE(client->priority(), 100u);
}

void tst_ManagerAdaptor::testSecurityDenied()
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        "evil.service", "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "register");
    msg << 1 << 1u << 1u << 4u << 2u << 0u << 0u << "call" << "auto-release" << 50u;

    bool handled = m_adaptor->handleMessage(msg, QDBusConnection::sessionBus());
    QVERIFY(handled);
    QCOMPARE(m_mgr->clients().size(), 0);
}

void tst_ManagerAdaptor::testClientDisconnect()
{
    QDBusMessage regMsg = QDBusMessage::createMethodCall(
        "org.nemomobile.test", "/org/maemo/resource/manager",
        "org.maemo.resource.manager", "register");
    regMsg << 1 << 1u << 1u << 4u << 2u << 0u << 0u << "call" << "auto-release" << 50u;
    m_adaptor->handleMessage(regMsg, QDBusConnection::sessionBus());
    QCOMPARE(m_mgr->clients().size(), 1);

    QMetaObject::invokeMethod(m_adaptor, "nameOwnerChanged",
        Q_ARG(QString, "org.nemomobile.test"),
        Q_ARG(QString, ":1.1"),
        Q_ARG(QString, QString()));

    QCOMPARE(m_mgr->clients().size(), 0);
}

QTEST_APPLESS_MAIN(tst_ManagerAdaptor)
