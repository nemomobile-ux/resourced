/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef MEDIAPLUGIN_H
#define MEDIAPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QObject>
#include <QString>

class FactStore;
class FactEntry;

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
    void BluetoothOverride(int value);
    void Mute(bool value);

    // Internal compatibility signal
    void audioStreamChanged(const QString& oper, const QString& group, const QString& appId,
                            const QString& property, const QString& method, const QString& pattern);

private slots:
    void onFactUpdated(FactEntry* entry, const QString& fieldName, const QVariant& value);
    void onPolicyInfo(const QString& type, const QString& media, const QString& group, const QString& state);
    void onNewSession(const QString& address);

private:
    void setupFactStore();
    void ensureFacts();
    void acquireResources();
    void releaseResources();
    void acquireGroup(const QString& group);
    void releaseGroup(const QString& group);
    void sendStreamInfo(const QString& oper, const QString& group, const QString& appId,
                        const QString& prop, const QString& method, const QString& arg);
    void emitPrivacy(bool sendNow);
    void emitBluetooth(bool sendNow);
    void emitMute(bool sendNow);
    int privacyValueFromFact() const;
    int bluetoothValueFromFact() const;
    int muteValueFromFact() const;
    bool registerPlaybackManager(QDBusConnection bus);
    void unregisterPlaybackManager(QDBusConnection bus);
    void connectToSessionBusAddress(const QString& address);
    void disconnectDynamicSessionBus();

    // dres/policy compatibility shim
    bool dresPrivacyOverrideRequest(bool value);
    bool dresMuteRequest(bool value);
    bool dresBluetoothOverrideRequest(bool value);
    QString bluetoothResetState() const;

    FactStore* m_factStore = nullptr;

    bool m_muted = false;
    bool m_privacy = false;
    int m_bluetooth = 0;

    QDBusInterface* m_resourceManager = nullptr;
    QHash<QString, uint> m_groupClients;
    uint m_reqno = 0;
    bool m_sessionRegistered = false;
    bool m_systemRegistered = false;
    bool m_dynamicSessionRegistered = false;
    QString m_dynamicSessionName;
};

#endif // MEDIAPLUGIN_H
