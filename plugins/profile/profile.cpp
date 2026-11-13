/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 profile plugin (OHM behavior-compatible shim).
 */

#include "profile.h"

#include "factstore/factstore.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QSettings>
#include <QTextStream>

namespace {
const char* kFactProfile = "com.nokia.policy.current_profile";
const char* kProfileNameKey = "value";
}

QString ProfilePlugin::name() const
{
    return QStringLiteral("profile");
}

QString ProfilePlugin::stateFilePath() const
{
    if (!m_statePath.isEmpty())
        return m_statePath;
    return QStringLiteral("/var/lib/resourced/profile");
}

void ProfilePlugin::init(QObject* context)
{
    if (context) {
        m_factStore = qobject_cast<FactStore*>(context->property("factStore").value<QObject*>());
        const QString configFile = context->property("configFile").toString();
        if (!configFile.isEmpty()) {
            QSettings settings(configFile, QSettings::IniFormat);
            settings.beginGroup(QStringLiteral("Profile"));
            m_statePath = settings.value(QStringLiteral("StatePath"), QStringLiteral("/var/lib/resourced/profile")).toString();
            m_currentProfile = settings.value(QStringLiteral("Current"), QStringLiteral("general")).toString();
            settings.endGroup();
        }
    }
    if (!m_factStore)
        m_factStore = FactStore::instance();

    if (m_currentProfile.isEmpty())
        m_currentProfile = QStringLiteral("general");

    setupFactStore();
    loadState();
    ensureFact();

    if (FactEntry* e = m_factStore ? m_factStore->getEntry(kFactProfile) : nullptr) {
        if (!e->hasField(kProfileNameKey))
            e->setField(kProfileNameKey, m_currentProfile);
        m_currentProfile = e->field(kProfileNameKey).toString();
    }

    qDebug() << "profile plugin initialized, current profile:" << m_currentProfile;
}

void ProfilePlugin::destroy()
{
    saveState();
    qDebug() << "profile plugin destroyed";
}

void ProfilePlugin::setupFactStore()
{
    // Fact store is provided by fsif/core context.
}

void ProfilePlugin::ensureFact()
{
    if (!m_factStore)
        return;
    if (!m_factStore->getEntry(kFactProfile)) {
        m_factStore->addFact(kFactProfile, {{QString::fromLatin1(kProfileNameKey), m_currentProfile}});
    }
}

void ProfilePlugin::loadState()
{
    if (!m_factStore)
        return;

    QFile f(stateFilePath());
    if (!f.exists())
        return;
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "profile: could not load state from" << stateFilePath();
        return;
    }

    QVariantMap values;
    QString currentKey;
    QTextStream in(&f);
    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (line.isEmpty())
            continue;
        // Simple format compatible in spirit with OHM: alternating key/value lines
        // where value lines are prefixed with type tag (s:/i:/f:). For robustness
        // also accept "key=value".
        if (line.contains(QLatin1Char('=')) && currentKey.isEmpty()) {
            const int eq = line.indexOf('=');
            values.insert(line.left(eq), line.mid(eq + 1));
            continue;
        }
        if (currentKey.isEmpty()) {
            currentKey = line;
            continue;
        }
        const QString valLine = line;
        QVariant v;
        if (valLine.startsWith(QLatin1String("s:"))) v = valLine.mid(2);
        else if (valLine.startsWith(QLatin1String("i:"))) v = valLine.mid(2).toInt();
        else if (valLine.startsWith(QLatin1String("f:"))) v = valLine.mid(2).toDouble();
        else v = valLine;
        values.insert(currentKey, v);
        currentKey.clear();
    }
    f.close();

    if (values.isEmpty())
        return;

    ensureFact();
    FactEntry* e = m_factStore->getEntry(kFactProfile);
    if (!e)
        return;
    for (auto it = values.constBegin(); it != values.constEnd(); ++it)
        e->setField(it.key(), it.value());
    if (values.contains(kProfileNameKey))
        m_currentProfile = values.value(kProfileNameKey).toString();
}

void ProfilePlugin::saveState()
{
    if (!m_factStore)
        return;
    FactEntry* e = m_factStore->getEntry(kFactProfile);
    if (!e)
        return;

    QDir().mkpath(QFileInfo(stateFilePath()).absolutePath());
    QSaveFile f(stateFilePath());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "profile: could not save state to" << stateFilePath();
        return;
    }

    QTextStream out(&f);
    const QVariantMap fields = e->fields();
    for (auto it = fields.constBegin(); it != fields.constEnd(); ++it) {
        out << it.key() << "\n";
        const QVariant v = it.value();
        switch (v.typeId()) {
        case QMetaType::Int:
        case QMetaType::UInt:
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            out << "i:" << v.toString() << "\n";
            break;
        case QMetaType::Double:
            out << "f:" << v.toString() << "\n";
            break;
        default:
            out << "s:" << v.toString() << "\n";
            break;
        }
    }
    f.commit();
}

QString ProfilePlugin::currentProfile() const
{
    if (m_factStore) {
        if (FactEntry* e = m_factStore->getEntry(kFactProfile))
            return e->field(kProfileNameKey).toString();
    }
    return m_currentProfile;
}

bool ProfilePlugin::setProfile(const QString& profile, const QVariantMap& values)
{
    if (!m_factStore)
        return false;
    ensureFact();
    FactEntry* e = m_factStore->getEntry(kFactProfile);
    if (!e)
        return false;

    // Replace fact contents similar to OHM behavior, then set profile name.
    const QVariantMap old = e->fields();
    for (auto it = old.constBegin(); it != old.constEnd(); ++it)
        e->setField(it.key(), QVariant());
    // Recreate by setting provided values
    QVariantMap merged = values;
    merged.insert(QString::fromLatin1(kProfileNameKey), profile);
    // Simpler: set all merged fields (overwrites)
    for (auto it = merged.constBegin(); it != merged.constEnd(); ++it)
        e->setField(it.key(), it.value());

    m_currentProfile = profile;
    saveState();
    qDebug() << "profile: active profile changed to" << profile;
    return true;
}

bool ProfilePlugin::setProfileValue(const QString& key, const QVariant& value)
{
    if (!m_factStore || key.isEmpty())
        return false;
    ensureFact();
    FactEntry* e = m_factStore->getEntry(kFactProfile);
    if (!e)
        return false;
    e->setField(key, value);
    if (key == QLatin1String(kProfileNameKey))
        m_currentProfile = value.toString();
    saveState();
    return true;
}

QVariant ProfilePlugin::profileValue(const QString& key) const
{
    if (!m_factStore)
        return QVariant();
    FactEntry* e = m_factStore->getEntry(kFactProfile);
    if (!e)
        return QVariant();
    return e->field(key);
}
