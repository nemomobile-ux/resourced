/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef MEDIAPLUGIN_H
#define MEDIAPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QObject>
#include <QString>
#include <QDBusInterface>

class MediaPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
    Q_CLASSINFO("D-Bus Interface", "org.maemo.media")
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    void muteRequest(bool muted);
    void privacyRequest(bool privacy);
    void bluetoothRequest(int value);

    bool muteQuery() const;
    bool privacyQuery() const;
    int bluetoothQuery() const;

    void registerAudioStream(const QString& group, const QString& appId, const QString& property,
                            const QString& method, const QString& pattern);
    void unregisterAudioStream(const QString& group, const QString& appId);

    void acquireResources();
    void releaseResources();

signals:
    void muteChanged(bool muted);
    void privacyChanged(bool privacy);
    void bluetoothChanged(int value);
    void audioStreamChanged(const QString& oper, const QString& group, const QString& appId,
                            const QString& property, const QString& method, const QString& pattern);

private:
    bool m_muted = false;
    bool m_privacy = false;
    int m_bluetooth = 0;

    QDBusInterface* m_resourceManager = nullptr;
    QList<uint> m_clientIds;
    uint m_reqno = 0;
};

#endif // MEDIAPLUGIN_H
