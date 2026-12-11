/*
 * SPDX-FileCopyrightText: 2026 Noham Devillers <noham.devillers@enioka.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 */

#ifndef KCALENDARCORE_LATEST_KF6_TESTAKONADIPIMCALENDAR_H
#define KCALENDARCORE_LATEST_KF6_TESTAKONADIPIMCALENDAR_H
#include "akonadiPimCalendar/interfaces/pimcalendar_types.h"

#include <QObject>

// Mock for the dbus calendar management interface
class Management : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.pim.calendar1.Management")
public Q_SLOTS:
    QList<QVariantMap> getServers()
    {
        return servers;
    }
Q_SIGNALS:
    void serverCreated(const PimCalendarItem &item);
    void serverDeleted(const QString &id);

public:
    QList<QVariantMap> servers;
};

// Mock for the dbus calendar server interface
class Server : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.pim.calendar1.Server")
public Q_SLOTS:
    QList<QVariantMap> getCalendars() const
    {
        return calendars;
    }
Q_SIGNALS:
    void calendarCreated(const PimCalendarItem &item);
    void calendarChanged(const PimCalendarItem &item);
    void calendarDeleted(const QString &serverId, const QString &calendarId);

public:
    QList<QVariantMap> calendars;
};

// Mock for the dbus calendar interface
class Calendar : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.pim.calendar1.Calendar")
public Q_SLOTS:
    QStringList getEvents() const
    {
        return events;
    }
Q_SIGNALS:
    void eventAdded(const QString &event);
    void eventChanged(const QString &event);
    void eventDeleted(const QString &event);

public:
    QStringList events;
};

class TestAkonadiPimCalendar : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanupTestCase();
    void testLoadPlugin();
    void testInitialData();
    void testAddProvider();
    void testDeleteProvider();
    void testAddServer();
    void testDeleteServer();
    void testAddCalendar();
    void testUpdateCalendar();
    void testDeleteCalendar();
    void testAddEvent();
    void testUpdateEvent();
    void testDeleteEvent();

private:
    bool registerSecondProvider();

    Management management;
    Server server;
    Calendar calendar;
    Calendar secondCalendar;
    Management secondManagement;
    Server secondServiceServer;
    Calendar secondServiceCalendar;
};

#endif // KCALENDARCORE_LATEST_KF6_TESTAKONADIPIMCALENDAR_H
