/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port/shim of OHM telephony plugin for resourced (incremental deepening).
 */

#ifndef TELEPHONY_PLUGIN_H
#define TELEPHONY_PLUGIN_H

#include "plugin/resourceplugin.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

class FactStore;
class FactEntry;
class QDBusVirtualObject;

class TelephonyPlugin : public ResourcePlugin, protected QDBusContext {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
    Q_CLASSINFO("D-Bus Interface", "com.nokia.policy.telephony")

public:
    enum CallState {
        StateUnknown = 0,
        StatePeerHungup,
        StateLocalHungup,
        StateDisconnected,
        StateCreated,
        StateCallout,
        StateActive,
        StateOnHold,
        StateAutohold,
        StateConference,
        StatePostConference
    };
    Q_ENUM(CallState)

    enum CallDir {
        DirUnknown = 0,
        DirIncoming,
        DirOutgoing
    };
    Q_ENUM(CallDir)

    struct CallInfo {
        int id = 0;
        QString path;
        QString name;
        QString peer;
        CallDir dir = DirUnknown;
        CallState state = StateUnknown;
        CallState confState = StateUnknown;
        bool emergency = false;
        bool connected = false;
        bool holdable = true;
        bool video = false;
        int order = 0;
        int parentId = 0; // 0 = none/self handled separately
        bool isConferenceParent = false;
        FactEntry* fact = nullptr;
    };

    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    // OHM-compatible telephony control API (subset, D-Bus exposed)
    // call_request: (path, incoming, n) -> allow
    bool call_request(const QString& path, bool incoming, int n);
    // Accept/hold compat forms
    bool RequestAccept(const QString& path);
    bool RequestAccept(const QString& manager, const QString& path);
    bool RequestHold(const QString& path, bool hold);
    bool RequestHold(const QString& owner, const QString& path, bool hold);

    // Policy/emergency method (compat on com.nokia.policy)
    bool emergency_call_active(bool active);

    // Internal/resourced helpers
    int registerCall(const QString& path, const QString& name, const QString& peer,
                     bool incoming, bool emergency, bool conference = false, bool holdable = true);
    bool updateCallState(const QString& path, const QString& state);
    bool endCall(const QString& path, const QString& reason = QString());
    QVariantMap getCall(const QString& path) const;

signals:
    void callStateChanged(const QString& path, const QString& state);

private slots:
    void onTpNewChannel(const QDBusMessage& message);
    void onTpNewChannels(const QDBusMessage& message);
    void onTpChannelClosed(const QDBusMessage& message);
    void onTpMembersChanged(const QDBusMessage& message);
    void onTpHoldStateChanged(const QDBusMessage& message);
    void onTpCallStateChanged(const QDBusMessage& message);
    void onTpPropertiesChanged(const QDBusMessage& message);
    void onChannelPropertiesFetched();

private:
    void handleTelepathyChannel(const QString& channelPath, const QString& service, const QVariantMap& properties);
    void ensureCallKnown(const QString& path, const QString& service = QString());
    void requestChannelProperties(const QString& service, const QString& path);
    static QString stateName(CallState state);
    static CallState stateFromName(const QString& name);
    static QString dirName(CallDir dir);

    void loadConfig(QObject* context);
    void setupDbus();
    void teardownDbus();
    void setupTelepathyWatchers();
    void teardownTelepathyWatchers();
    void ensureEmergencyFact();
    void exportCallFact(CallInfo& call);
    void updateCallFact(CallInfo& call, bool updateState = true, bool updateDir = false,
                        bool updateOrder = false, bool updateEmerg = false,
                        bool updateConnected = false, bool updateParent = false,
                        bool updateVideo = false);
    void removeCallFact(CallInfo& call);
    CallInfo* findCallByPath(const QString& path);
    CallInfo* findCallById(int id);
    const CallInfo* findCallByPath(const QString& path) const;
    bool hasCallInState(CallState state) const;
    bool hasAlertingCall() const;
    bool hasActiveCall() const;
    int callCount() const;
    void applyPolicy(const QString& path, CallState requestedState);
    void publishCallAction(int callId, const QString& action);

    bool needsAudioResources() const;
    bool needsVideoResources() const;
    void updateResourceControl();
    void acquireCallResources(bool withVideo);
    void releaseCallResources();
    void updateCallResourceSet(bool withVideo);

    FactStore* m_factStore = nullptr;
    bool m_btUiKludge = false;

    QHash<QString, CallInfo> m_calls; // by path
    FactEntry* m_emergencyFact = nullptr;
    bool m_emergencyOn = false;
    int m_nextCallId = 1;
    int m_holdOrder = 1;

    bool m_policyObjectRegistered = false;
    bool m_telephonyObjectRegistered = false;
    QDBusVirtualObject* m_telephonyAdaptor = nullptr;
    bool m_tpWatchersConnected = false;

    QDBusInterface* m_resourceManager = nullptr;
    uint m_resReqno = 0;
    uint m_callClientId = 0;
    bool m_callResourcesAcquired = false;
    bool m_callResourcesVideo = false;
};

#endif // TELEPHONY_PLUGIN_H
