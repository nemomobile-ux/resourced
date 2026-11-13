/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of OHM dspep plugin.
 * - Reads DSP sysfs configuration from resourced config ([Dspep]).
 * - Tracks com.nokia.policy.dsp_user facts in FactStore and writes PID list to sysfs.
 */

#include "dspep.h"

#include "factstore/factstore.h"

#include <QDebug>
#include <QFileInfo>
#include <QSet>
#include <QSettings>

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

namespace {
const char* kFactDspUser = "com.nokia.policy.dsp_user";
const char* kFieldPid = "pid";
}

QString DspepPlugin::name() const
{
    return QStringLiteral("dspep");
}

void DspepPlugin::init(QObject* context)
{
    if (context)
        m_factStore = qobject_cast<FactStore*>(context->property("factStore").value<QObject*>());
    if (!m_factStore)
        m_factStore = FactStore::instance();

    loadConfig(context);
    initDsp();

    if (m_factStore) {
        connect(m_factStore, &FactStore::factInserted, this, [this](FactEntry* e) {
            if (e && e->name() == QLatin1String(kFactDspUser))
                onFactsChanged();
        });
        connect(m_factStore, &FactStore::factRemoved, this, [this](const QString& name, FactEntry*) {
            if (name == QLatin1String(kFactDspUser))
                onFactsChanged();
        });
        connect(m_factStore, &FactStore::factUpdated, this, [this](FactEntry* e, const QString& field, const QVariant&) {
            if (e && e->name() == QLatin1String(kFactDspUser) && (field.isEmpty() || field == QLatin1String(kFieldPid)))
                onFactsChanged();
        });
    }

    syncUsersFromFacts();
    qDebug() << "dspep plugin initialized";
}

void DspepPlugin::destroy()
{
    shutdownDsp();
    qDebug() << "dspep plugin destroyed";
}

void DspepPlugin::loadConfig(QObject* context)
{
    QString configFile;
    if (context)
        configFile = context->property("configFile").toString();

    if (!configFile.isEmpty()) {
        QSettings s(configFile, QSettings::IniFormat);
        s.beginGroup(QStringLiteral("Dspep"));
        m_pidPath = s.value(QStringLiteral("pidpath")).toString();
        m_enablePath = s.value(QStringLiteral("enablepath")).toString();
        m_unauthPath = s.value(QStringLiteral("unauthpath")).toString();
        m_allowUnauthorized = s.value(QStringLiteral("allow-unauthorized")).toString();
        s.endGroup();
    }

    const QString v = m_allowUnauthorized.trimmed().toLower();
    m_allowUnauthorizedEnabled = (v == QLatin1String("yes") || v == QLatin1String("true") || v == QLatin1String("1"));
}

void DspepPlugin::initDsp()
{
    if (m_pidPath.isEmpty())
        m_pidPath = QStringLiteral("<undefined>");

    if (m_pidPath != QLatin1String("<undefined>")) {
        m_dspFd = ::open(m_pidPath.toLocal8Bit().constData(), O_WRONLY);
        if (m_dspFd < 0) {
            qInfo() << "dspep: failed to open" << m_pidPath << "for write:" << strerror(errno);
        } else {
            qInfo() << "dspep: sysfs entry" << m_pidPath << "found";
        }
    } else {
        qInfo() << "dspep: no sysfs path to DSP";
    }

    if (!m_enablePath.isEmpty()) {
        int fd = ::open(m_enablePath.toLocal8Bit().constData(), O_WRONLY);
        if (fd < 0) {
            qInfo() << "dspep: failed to enable dsp enforcement: can't open" << m_enablePath << "for write:" << strerror(errno);
        } else {
            if (::write(fd, "1", 1) == 1)
                qInfo() << "dspep: dsp enforcement enabled";
            else
                qInfo() << "dspep: failed to enable dsp enforcement: can't write \"1\" to" << m_enablePath << ":" << strerror(errno);
            ::close(fd);
        }
    }

    applyUnauthorizedPolicy();
}

void DspepPlugin::applyUnauthorizedPolicy()
{
    if (m_unauthPath.isEmpty() || m_allowUnauthorized.isEmpty()) {
        if (!m_allowUnauthorized.isEmpty() && m_unauthPath.isEmpty())
            qInfo() << "dspep: missing configuration for unauthorized access to DSP";
        else
            qInfo() << "dspep: not touching configuration for unauthorized access to DSP";
        return;
    }

    int fd = ::open(m_unauthPath.toLocal8Bit().constData(), O_WRONLY);
    if (fd < 0) {
        qInfo() << "dspep: failed to" << (m_allowUnauthorizedEnabled ? "enable" : "disable")
                << "unauthorized access to idle DSP: can't open" << m_unauthPath << "for writing:" << strerror(errno);
        return;
    }

    const char* val = m_allowUnauthorizedEnabled ? "1" : "0";
    if (::write(fd, val, 1) == 1) {
        qInfo() << "dspep:" << (m_allowUnauthorizedEnabled ? "enabled" : "disabled")
                << "unauthorized access to idle dsp";
    } else {
        qInfo() << "dspep: failed to" << (m_allowUnauthorizedEnabled ? "grant" : "block")
                << "unauthorized access to idle DSP: can't write" << val << "to" << m_unauthPath << ":" << strerror(errno);
    }
    ::close(fd);
}

void DspepPlugin::shutdownDsp()
{
    if (m_dspFd >= 0) {
        ::close(m_dspFd);
        m_dspFd = -1;
    }
}

void DspepPlugin::onFactsChanged()
{
    syncUsersFromFacts();
}

bool DspepPlugin::setDspUsers(const QVector<uint32_t>& users)
{
    if (users.isEmpty())
        return false;
    if (m_dspFd < 0) {
        qDebug() << "dspep: failed to write user list:" << strerror(ENOENT);
        return false;
    }

    QByteArray list;
    for (int i = 0; i < users.size(); ++i) {
        if (i > 0)
            list.append(' ');
        list.append(QByteArray::number(static_cast<qulonglong>(users[i])));
    }
    qDebug() << "dspep: writing user list" << list << "to dsp entry" << m_pidPath;
    list.append('\n');

    const ssize_t written = ::write(m_dspFd, list.constData(), static_cast<size_t>(list.size()));
    if (written != list.size()) {
        qDebug() << "dspep: failed to write user list:" << strerror(errno);
        return false;
    }
    return true;
}

void DspepPlugin::syncUsersFromFacts()
{
    if (!m_factStore)
        return;

    const QList<FactEntry*> entries = m_factStore->getEntriesByName(QString::fromLatin1(kFactDspUser));
    QVector<uint32_t> users;
    users.reserve(entries.size());
    QSet<uint32_t> seen;

    for (FactEntry* e : entries) {
        if (!e)
            continue;
        const QVariant v = e->field(QString::fromLatin1(kFieldPid));
        bool ok = false;
        const qulonglong pid = v.toULongLong(&ok);
        if (!ok)
            continue;
        const uint32_t upid = static_cast<uint32_t>(pid);
        if (upid == 0 || seen.contains(upid))
            continue;
        seen.insert(upid);
        users.append(upid);
        if (users.size() >= 64)
            break;
    }

    if (users.isEmpty()) {
        // No active DSP users; OHM only wrote on action with users present.
        // Keep current sysfs state unchanged for compatibility/safety.
        return;
    }

    setDspUsers(users);
}
