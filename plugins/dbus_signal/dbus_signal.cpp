/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of OHM dbus-signal plugin (config-driven D-Bus signal -> policy hook).
 */

#include "dbus_signal.h"

#include "factstore/factstore.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDebug>
#include <QFileInfo>
#include <QSettings>

QString DbusSignalPlugin::name() const
{
    return QStringLiteral("dbus_signal");
}

void DbusSignalPlugin::init(QObject* context)
{
    m_context = context;
    if (context)
        m_factStore = qobject_cast<FactStore*>(context->property("factStore").value<QObject*>());
    if (!m_factStore)
        m_factStore = FactStore::instance();

    loadConfig(context);
    registerRules();

    qDebug() << "dbus_signal plugin initialized with" << m_rules.size() << "rules";
}

void DbusSignalPlugin::destroy()
{
    // QtDBus connections are disconnected on object destruction; explicit disconnects not tracked per rule.
    m_rules.clear();
    qDebug() << "dbus_signal plugin destroyed";
}

void DbusSignalPlugin::loadConfig(QObject* context)
{
    QString mainConfig;
    if (context)
        mainConfig = context->property("configFile").toString();

    QString filename;
    if (!mainConfig.isEmpty()) {
        QSettings s(mainConfig, QSettings::IniFormat);
        s.beginGroup(QStringLiteral("DbusSignal"));
        filename = s.value(QStringLiteral("Config")).toString();
        s.endGroup();
    }
    if (filename.isEmpty())
        filename = QStringLiteral("/etc/resourced/dbus-signal.ini");
    if (!QFileInfo::exists(filename))
        return;

    QSettings ini(filename, QSettings::IniFormat);
    const QStringList groups = ini.childGroups();
    for (const QString& g : groups) {
        ini.beginGroup(g);
        SignalRule r;
        r.id = g;
        r.name = ini.value(QStringLiteral("name")).toString();
        r.path = ini.value(QStringLiteral("path")).toString();
        r.interface = ini.value(QStringLiteral("interface")).toString();
        r.signature = ini.value(QStringLiteral("signature")).toString();
        r.sender = ini.value(QStringLiteral("sender")).toString();
        r.target = ini.value(QStringLiteral("target")).toString();
        const QString args = ini.value(QStringLiteral("arguments")).toString();
        if (!args.isEmpty())
            r.arguments = args.split(';', Qt::SkipEmptyParts);
        ini.endGroup();

        if (r.name.isEmpty() || r.interface.isEmpty() || r.target.isEmpty()) {
            qWarning() << "dbus_signal: skipping incomplete rule" << g;
            continue;
        }
        m_rules.append(r);
    }
}

void DbusSignalPlugin::registerRules()
{
    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.isConnected())
        return;

    for (const SignalRule& r : m_rules) {
        // Connect to matching signals; use generic receiver slot and filter in handler.
        // QDBusConnection::connect requires specific signature if provided; easier to connect broadly
        // by interface+member and filter path/sender/signature in slot.
        bool ok = bus.connect(r.sender.isEmpty() ? QString() : r.sender,
                              r.path,
                              r.interface,
                              r.name,
                              this,
                              SLOT(onDbusSignal(QDBusMessage)));
        if (!ok) {
            qWarning() << "dbus_signal: failed to connect rule" << r.id << r.interface << r.name;
        } else {
            qDebug() << "dbus_signal: registered rule" << r.id << r.interface << r.name << "->" << r.target;
        }
    }
}

static QVariant dbusArgToVariant(const QVariant& arg)
{
    // QDBusMessage::arguments() returns basic types as QVariant directly in most cases.
    return arg;
}

void DbusSignalPlugin::applyRule(const SignalRule& rule, const QDBusMessage& message)
{
    // Policy hook replacement: update fact store with target and extracted arguments.
    if (!m_factStore)
        return;

    QVariantMap fields;
    fields.insert(QStringLiteral("target"), rule.target);
    fields.insert(QStringLiteral("signal"), rule.name);
    fields.insert(QStringLiteral("interface"), rule.interface);
    if (!rule.path.isEmpty()) fields.insert(QStringLiteral("path"), rule.path);
    if (!message.service().isEmpty()) fields.insert(QStringLiteral("sender"), message.service());

    const QVariantList args = message.arguments();
    for (int i = 0; i < rule.arguments.size() && i < args.size(); ++i) {
        fields.insert(rule.arguments[i], dbusArgToVariant(args[i]));
    }

    // Store/update a fact representing this policy hook invocation.
    const QString factName = QStringLiteral("com.nokia.policy.dbus_signal.%1").arg(rule.target);
    if (FactEntry* e = m_factStore->getEntry(factName)) {
        for (auto it = fields.constBegin(); it != fields.constEnd(); ++it)
            e->setField(it.key(), it.value());
    } else {
        m_factStore->addFact(factName, fields);
    }

    qDebug() << "dbus_signal: handled" << rule.id << "target" << rule.target;
}

void DbusSignalPlugin::onDbusSignal(const QDBusMessage& message)
{
    const QString sig = message.signature();
    for (const SignalRule& r : m_rules) {
        if (!r.path.isEmpty() && r.path != message.path())
            continue;
        if (!r.sender.isEmpty() && r.sender != message.service())
            continue;
        if (r.interface != message.interface() || r.name != message.member())
            continue;
        if (!r.signature.isEmpty() && r.signature != sig)
            continue;
        applyRule(r, message);
        // Do not return; multiple rules could match same signal.
    }
}
