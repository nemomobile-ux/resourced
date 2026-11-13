/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of OHM dbus-method plugin (config-driven D-Bus method -> policy hook).
 */

#include "dbus_method.h"

#include "factstore/factstore.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDebug>
#include <QFileInfo>
#include <QSettings>

DbusMethodPathObject::DbusMethodPathObject(DbusMethodPlugin* plugin, const QString& path, QObject* parent)
    : QDBusVirtualObject(parent)
    , m_plugin(plugin)
    , m_path(path)
{
}

QString DbusMethodPathObject::introspect(const QString& path) const
{
    Q_UNUSED(path);
    // Minimal introspection; specific methods are config-driven.
    return QStringLiteral(
        "<node>"
        "  <interface name=\"org.freedesktop.DBus.Introspectable\">"
        "    <method name=\"Introspect\"><arg name=\"xml_data\" type=\"s\" direction=\"out\"/></method>"
        "  </interface>"
        "</node>");
}

bool DbusMethodPathObject::handleMessage(const QDBusMessage& message, const QDBusConnection& connection)
{
    if (!m_plugin)
        return false;
    if (message.path() != m_path)
        return false;
    return m_plugin->handleMethodCall(message, connection);
}

QString DbusMethodPlugin::name() const
{
    return QStringLiteral("dbus_method");
}

void DbusMethodPlugin::init(QObject* context)
{
    m_context = context;
    if (context)
        m_factStore = qobject_cast<FactStore*>(context->property("factStore").value<QObject*>());
    if (!m_factStore)
        m_factStore = FactStore::instance();

    loadConfig(context);
    registerRules();

    qDebug() << "dbus_method plugin initialized with" << m_rules.size() << "rules";
}

void DbusMethodPlugin::destroy()
{
    QDBusConnection bus = QDBusConnection::systemBus();
    for (DbusMethodPathObject* obj : m_objects) {
        if (obj) {
            bus.unregisterObject(obj->objectName().isEmpty() ? QString() : obj->objectName());
            // unregister by path: QDBusVirtualObject is unregistered when object removed; track paths?
        }
        delete obj;
    }
    m_objects.clear();
    m_rules.clear();
    qDebug() << "dbus_method plugin destroyed";
}

void DbusMethodPlugin::loadConfig(QObject* context)
{
    QString mainConfig;
    if (context)
        mainConfig = context->property("configFile").toString();

    QString filename;
    if (!mainConfig.isEmpty()) {
        QSettings s(mainConfig, QSettings::IniFormat);
        s.beginGroup(QStringLiteral("DbusMethod"));
        filename = s.value(QStringLiteral("Config")).toString();
        s.endGroup();
    }
    if (filename.isEmpty())
        filename = QStringLiteral("/etc/resourced/dbus-method.ini");
    if (!QFileInfo::exists(filename))
        return;

    QSettings ini(filename, QSettings::IniFormat);
    const QStringList groups = ini.childGroups();
    for (const QString& g : groups) {
        ini.beginGroup(g);
        MethodRule r;
        r.id = g;
        r.name = ini.value(QStringLiteral("name")).toString();
        r.path = ini.value(QStringLiteral("path")).toString();
        r.interface = ini.value(QStringLiteral("interface")).toString();
        r.signature = ini.value(QStringLiteral("signature")).toString();
        r.target = ini.value(QStringLiteral("target")).toString();
        const QString args = ini.value(QStringLiteral("arguments")).toString();
        if (!args.isEmpty()) {
            // OHM dbus-method used ',' delimiter; accept both ',' and ';'
            if (args.contains(','))
                r.arguments = args.split(',', Qt::SkipEmptyParts);
            else
                r.arguments = args.split(';', Qt::SkipEmptyParts);
            for (QString& a : r.arguments) a = a.trimmed();
        }
        ini.endGroup();

        if (r.name.isEmpty() || r.path.isEmpty() || r.interface.isEmpty() || r.target.isEmpty()) {
            qWarning() << "dbus_method: skipping incomplete rule" << g;
            continue;
        }
        m_rules.append(r);
    }
}

void DbusMethodPlugin::registerRules()
{
    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.isConnected())
        return;

    QSet<QString> paths;
    for (const MethodRule& r : m_rules)
        paths.insert(r.path);

    for (const QString& path : paths) {
        DbusMethodPathObject* obj = new DbusMethodPathObject(this, path, this);
        if (bus.registerVirtualObject(path, obj)) {
            m_objects.append(obj);
            qDebug() << "dbus_method: registered virtual object for" << path;
        } else {
            qWarning() << "dbus_method: failed to register virtual object for" << path << bus.lastError().message();
            delete obj;
        }
    }
}

bool DbusMethodPlugin::applyRule(const MethodRule& rule, const QDBusMessage& message, QVariantList& dresArgsOut)
{
    Q_UNUSED(dresArgsOut);
    if (!m_factStore)
        return true; // no-op success without fact store

    QVariantMap fields;
    fields.insert(QStringLiteral("target"), rule.target);
    fields.insert(QStringLiteral("method"), rule.name);
    fields.insert(QStringLiteral("interface"), rule.interface);
    fields.insert(QStringLiteral("path"), rule.path);
    if (!message.service().isEmpty()) fields.insert(QStringLiteral("sender"), message.service());

    const QVariantList args = message.arguments();
    // For simplicity, map positional args to configured argument names in order.
    // OHM supported arrays and basic types (i,s,d); QtDBus delivers QVariant values.
    int argIndex = 0;
    if (!args.isEmpty() && args.first().canConvert<QDBusArgument>()) {
        // Could be array/struct; basic mapping: flatten not fully implemented, store as-is if named.
    }
    for (int i = 0; i < rule.arguments.size() && i < args.size(); ++i) {
        fields.insert(rule.arguments[i], args[i]);
        argIndex = i + 1;
    }
    Q_UNUSED(argIndex);

    const QString factName = QStringLiteral("com.nokia.policy.dbus_method.%1").arg(rule.target);
    if (FactEntry* e = m_factStore->getEntry(factName)) {
        for (auto it = fields.constBegin(); it != fields.constEnd(); ++it)
            e->setField(it.key(), it.value());
    } else {
        m_factStore->addFact(factName, fields);
    }

    qDebug() << "dbus_method: handled" << rule.id << "target" << rule.target;
    return true;
}

bool DbusMethodPlugin::handleMethodCall(const QDBusMessage& message, const QDBusConnection& connection)
{
    if (message.type() != QDBusMessage::MethodCallMessage)
        return false;

    const QString sig = message.signature();
    for (const MethodRule& r : m_rules) {
        if (r.path != message.path()) continue;
        if (r.interface != message.interface()) continue;
        if (r.name != message.member()) continue;
        if (!r.signature.isEmpty() && r.signature != sig) continue;

        QVariantList out;
        const bool ok = applyRule(r, message, out);
        if (ok) {
            QDBusMessage reply = message.createReply();
            connection.send(reply);
        } else {
            QDBusMessage err = message.createErrorReply(QStringLiteral("org.freedesktop.DBus.Error.Failed"),
                                                        QStringLiteral("Policy error"));
            connection.send(err);
        }
        return true;
    }
    return false;
}
