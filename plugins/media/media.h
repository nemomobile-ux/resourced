/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef MEDIAPLUGIN_H
#define MEDIAPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QObject>
#include <QString>

class MediaPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.maemo.media")
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    void muteRequest(bool muted);
    void privacyRequest(bool privacy);
    void bluetoothRequest(int value);

signals:
    void muteChanged(bool muted);
    void privacyChanged(bool privacy);
    void bluetoothChanged(int value);

private:
    bool m_muted = false;
    bool m_privacy = false;
    int m_bluetooth = 0;
};

#endif // MEDIAPLUGIN_H