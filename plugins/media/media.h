/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef MEDIAPLUGIN_H
#define MEDIAPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QDBusContext>
#include <QDBusInterface>
#include <QObject>
#include <QString>

class MediaPlugin : public ResourcePlugin, protected QDBusContext {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
    Q_CLASSINFO("D-Bus Interface", "org.maemo.Playback.Manager")

public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    // OHM-compatible methods
    void RequestPrivacyOverride(bool value);
    void RequestBluetoothOverride(bool value);
    void RequestMute(bool value);

    void GetPrivacyOverride();
    void GetBluetoothOverride();
    void GetMute();

    // Compatibility helpers for internal/plugin use
    void muteRequest(bool muted);
    void privacyRequest(bool privacy);
    void bluetoothRequest(int value);

    bool muteQuery() const;
    bool privacyQuery() const;
    int bluetoothQuery() const;

    void registerAudioStream(const QString& group, const QString& appId, const QString& property,
                             const QString& method, const QString& pattern);
    void unregisterAudioStream(const QString& group, const QString& appId);

signals:
    void PrivacyOverride(bool value);
    void BluetoothOverride(bool value);
    void Mute(bool value);

    // Internal compatibility signal
    void audioStreamChanged(const QString& oper, const QString& group, const QString& appId,
                            const QString& property, const QString& method, const QString& pattern);

private:
    void acquireResources();
    void releaseResources();
    void sendStreamInfo(const QString& oper, const QString& group, const QString& appId,
                        const QString& prop, const QString& method, const QString& arg);
    void applyStateSignals(bool sendNow);

    bool m_muted = false;
    bool m_privacy = false;
    bool m_bluetooth = false;

    QDBusInterface* m_resourceManager = nullptr;
    QList<uint> m_clientIds;
    uint m_reqno = 0;
};

#endif // MEDIAPLUGIN_H
