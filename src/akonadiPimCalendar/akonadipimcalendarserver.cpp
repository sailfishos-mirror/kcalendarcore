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
    auto calendars = QList<KCalendarCore::Calendar::Ptr>();
    for (const auto &calendar : mCalendars) {
        calendars.append(calendar->calendar());
    }
    return calendars;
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
        const auto id = calendar.value(QStringLiteral("id")).toString();
        auto const calendarPtr = std::make_shared<AkonadiPimCalendarCalendar>(mService, id, calendar.value(QStringLiteral("path")).toString());
        if (calendar.contains(QStringLiteral("name"))) {
            calendarPtr->setName(calendar.value(QStringLiteral("name")).toString());
        }
        if (calendar.contains(QStringLiteral("color"))) {
            calendarPtr->setColor(calendar.value(QStringLiteral("color")).toString());
        }
        mCalendars.insert(id, calendarPtr);
    }
}

void AkonadiPimCalendarServer::slotCalendarCreated(const PimCalendarItem &item)
{
    if (mCalendars.contains(item.id) || !item.data.contains(QStringLiteral("path")) || !item.data.contains(QStringLiteral("id"))) {
        return;
    }

    const auto id = item.data.value(QStringLiteral("id")).toString();
    auto const calendarPtr = std::make_shared<AkonadiPimCalendarCalendar>(mService, id, item.data.value(QStringLiteral("path")).toString());
    if (item.data.contains(QStringLiteral("name"))) {
        calendarPtr->setName(item.data.value(QStringLiteral("name")).toString());
    }
    if (item.data.contains(QStringLiteral("color"))) {
        calendarPtr->setColor(item.data.value(QStringLiteral("color")).toString());
    }
    mCalendars.insert(id, calendarPtr);
}

void AkonadiPimCalendarServer::slotCalendarChanged(const PimCalendarItem &item)
{
    auto calendar = mCalendars.value(item.id);
    if (!calendar) {
        return;
    }

    if (item.data.contains(QStringLiteral("name"))) {
        calendar->setName(item.data.value(QStringLiteral("name")).toString());
    }
    if (item.data.contains(QStringLiteral("color"))) {
        calendar->setColor(item.data.value(QStringLiteral("color")).toString());
    }
}

void AkonadiPimCalendarServer::slotCalendarDeleted([[maybe_unused]] const QString &serverId, const QString &calendarId)
{
    Q_UNUSED(serverId);
    mCalendars.remove(calendarId);
}
