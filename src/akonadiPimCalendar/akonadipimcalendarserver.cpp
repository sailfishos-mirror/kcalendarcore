/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "akonadipimcalendarserver.h"
#include "akonadipimcalendar_debug.h"
#include "pimcalendar_server.h"

#include <QDBusConnection>
#include <QDBusPendingReply>

AkonadiPimCalendarServer::AkonadiPimCalendarServer(const QString &service, const QString &serverId, const QString &serverPath, QObject *parent)
    : QObject(parent)
    , mService(service)
    , mserverId(serverId)
    , mPath(serverPath)
{
    registerPimCalendarDBusTypes();
    auto server = new PimCalendarServerInterface(mService, mPath, QDBusConnection::sessionBus(), this);
    connect(server, &PimCalendarServerInterface::calendarCreated, this, &AkonadiPimCalendarServer::slotCalendarCreated);
    connect(server, &PimCalendarServerInterface::calendarChanged, this, &AkonadiPimCalendarServer::slotCalendarChanged);
    connect(server, &PimCalendarServerInterface::calendarDeleted, this, &AkonadiPimCalendarServer::slotCalendarDeleted);
    auto watcher = new QDBusPendingCallWatcher(server->getCalendars(), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &AkonadiPimCalendarServer::slotGetCalendars);
}

QList<KCalendarCore::Calendar::Ptr> AkonadiPimCalendarServer::calendars() const
{
    return {};
}

void AkonadiPimCalendarServer::slotGetCalendars(QDBusPendingCallWatcher *call)
{
    QDBusPendingReply<QList<QVariantMap>> reply = *call;
    call->deleteLater();
    if (reply.isError()) {
        qCWarning(AKONADIPIMCALENDAR_LOG) << "Failed to load calendars for service: " << mserverId << reply.error();
        return;
    }
    for (const auto &calendar : reply.value()) {
        if (!calendar.contains(QStringLiteral("path")) || !calendar.contains(QStringLiteral("id"))) {
            qCWarning(AKONADIPIMCALENDAR_LOG) << "Incomplete calendar : missing path or id";
            continue;
        }
        mCalendars.insert(calendar.value(QStringLiteral("id")).toString(), std::make_shared<AkonadiPimCalendarCalendar>());
    }
}

void AkonadiPimCalendarServer::slotCalendarCreated(const PimCalendarItem &item)
{
    if (mCalendars.contains(item.id) || !item.data.contains(QStringLiteral("path")) || !item.data.contains(QStringLiteral("id"))) {
        return;
    }

    const auto id = item.data.value(QStringLiteral("id")).toString();
    auto const calendarPtr = std::make_shared<AkonadiPimCalendarCalendar>();
    mCalendars.insert(id, calendarPtr);
}

void AkonadiPimCalendarServer::slotCalendarChanged(const PimCalendarItem &item)
{
    auto calendar = mCalendars.value(item.id);
    if (!calendar) {
        return;
    }
}

void AkonadiPimCalendarServer::slotCalendarDeleted([[maybe_unused]] const QString &serverId, const QString &calendarId)
{
    Q_UNUSED(serverId);
    mCalendars.remove(calendarId);
}
