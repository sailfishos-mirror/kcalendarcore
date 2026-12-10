/*
    SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "akonadipimcalendarprovider.h"
#include "akonadipimcalendar_debug.h"
#include "pimcalendar_management.h"

#include <QDBusConnection>
#include <QDBusPendingReply>

using namespace Qt::Literals::StringLiterals;

static const QString managementPath = u"/org/kde/pim/calendar1/Management"_s;

AkonadiPimCalendarProvider::AkonadiPimCalendarProvider(const QString &service, QObject *parent)
    : QObject(parent)
    , mService(service)
{
    registerPimCalendarDBusTypes();
    auto management = new PimCalendarManagementInterface(mService, managementPath, QDBusConnection::sessionBus(), this);
    connect(management, &PimCalendarManagementInterface::serverCreated, this, &AkonadiPimCalendarProvider::slotServerCreated);
    connect(management, &PimCalendarManagementInterface::serverDeleted, this, &AkonadiPimCalendarProvider::slotServerDeleted);
    auto watcher = new QDBusPendingCallWatcher(management->getServers(), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &AkonadiPimCalendarProvider::slotGetServers);
}

QList<KCalendarCore::Calendar::Ptr> AkonadiPimCalendarProvider::calendars() const
{
    QList<KCalendarCore::Calendar::Ptr> calendars;
    for (const auto &server : mServers) {
        calendars << server->calendars();
    }
    return calendars;
}

void AkonadiPimCalendarProvider::slotGetServers(QDBusPendingCallWatcher *call)
{
    QDBusPendingReply<QList<QVariantMap>> reply = *call;
    call->deleteLater();
    if (reply.isError()) {
        qCWarning(AKONADIPIMCALENDAR_LOG) << "Failed to load servers: " << reply.error();
        return;
    }
    for (const auto &server : reply.value()) {
        if (!server.contains(QStringLiteral("path")) || !server.contains(QStringLiteral("id"))) {
            qCWarning(AKONADIPIMCALENDAR_LOG) << "Incomplete servers provider : missing path or id";
            continue;
        }
        mServers.insert(server.value(QStringLiteral("id")).toString(),
                        std::make_shared<AkonadiPimCalendarServer>(mService,
                                                                   server.value(QStringLiteral("id")).toString(),
                                                                   server.value(QStringLiteral("path")).toString()));
    }
}

void AkonadiPimCalendarProvider::slotServerCreated(const PimCalendarItem &item)
{
    if (mServers.contains(item.id) || !item.data.contains(QStringLiteral("path")) || !item.data.contains(QStringLiteral("id"))) {
        return;
    }

    mServers.insert(item.id,
                    std::make_shared<AkonadiPimCalendarServer>(mService,
                                                               item.data.value(QStringLiteral("id")).toString(),
                                                               item.data.value(QStringLiteral("path")).toString()));
}

void AkonadiPimCalendarProvider::slotServerDeleted(const QString &itemId)
{
    mServers.remove(itemId);
}
