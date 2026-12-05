#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimeZone>
#include <QtTest>

#include "alarmmodel.h"
#include "backend.h"
#include "theme.h"
#include "translator.h"

namespace {

struct FakeClock {
    QDateTime wall;
    qint64 boot = 0;

    Clock clock() {
        return {
            [this] { return wall; },
            [this] { return boot; },
        };
    }

    void advanceMs(qint64 ms) {
        wall = wall.addMSecs(ms);
        boot += ms;
    }

    void advanceSecs(qint64 secs) {
        advanceMs(secs * 1000);
    }
};

} // namespace

class KlokTests : public QObject {
    Q_OBJECT

private slots:
    void formats24HourTimeLocalizedDatesAndMidnightRollover()
    {
        QTemporaryDir dir;
        FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(23, 59, 59)), 1000};
        Backend backend(dir.filePath("settings.ini"), nullptr, fc.clock(), false);

        QCOMPARE(backend.hours(), QString("23"));
        QCOMPARE(backend.minutes(), QString("59"));
        QCOMPARE(backend.seconds(), QString("59"));
        QCOMPARE(backend.currentDate(), QDate(2026, 12, 4));
        QCOMPARE(backend.formatShortDate("en"), QString("Dec 4"));
        QCOMPARE(backend.formatWeekday("en"), QString("Friday"));
        QCOMPARE(backend.formatShortDate("pt-BR"), QString("4 dez"));
        QCOMPARE(backend.formatWeekday("pt-BR"), QString("Sexta-feira"));

        // Non-PT/EN bundled languages must not fall back to English dates.
        QCOMPARE(backend.formatShortDate("ja"), QStringLiteral("12月4日"));
        QVERIFY(backend.formatWeekday("de") != QString("Friday"));
        QVERIFY(backend.formatWeekday("da") != QString("Friday"));
        QVERIFY(backend.formatWeekday("ar") != QString("Friday"));

        QSignalSpy dateSpy(&backend, &Backend::dateChanged);
        fc.advanceSecs(1);
        backend.tick();
        QCOMPARE(dateSpy.count(), 1);
        QCOMPARE(backend.currentDate(), QDate(2026, 12, 5));
        QCOMPARE(backend.formatShortDate("en"), QString("Dec 5"));
        QCOMPARE(backend.formatWeekday("en"), QString("Saturday"));
    }

    void darkModeAndZoomPersist()
    {
        QTemporaryDir dir;
        const QString settingsPath = dir.filePath("settings.ini");
        FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(10, 0, 0)), 0};
        {
            Backend first(settingsPath, nullptr, fc.clock(), false);
            QCOMPARE(first.darkMode(), true);
            first.toggleDarkMode();
            first.zoomIn();
            first.zoomIn();
            first.setTimerPreset(900);
        }

        Backend second(settingsPath, nullptr, fc.clock(), false);
        QCOMPARE(second.darkMode(), false);
        QCOMPARE(second.scaleFactor(), 1.10);
        QCOMPARE(second.timerConfiguredSeconds(), 900);
    }

    void clampsZoomScale()
    {
        QTemporaryDir dir;
        FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(10, 0, 0)), 0};
        Backend backend(dir.filePath("settings.ini"), nullptr, fc.clock(), false);

        for (int i = 0; i < 20; ++i)
            backend.zoomOut();
        QCOMPARE(backend.scaleFactor(), 0.60);

        for (int i = 0; i < 30; ++i)
            backend.zoomIn();
        QCOMPARE(backend.scaleFactor(), 1.25);

        backend.resetZoom();
        QCOMPARE(backend.scaleFactor(), 1.0);
    }

    void timerDeadlineMidSecondPauseAndSuspend()
    {
        QTemporaryDir dir;
        // Start near the end of a second (xx.950) to verify no early drop.
        FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(9, 0, 0, 950)), 950};
        Backend backend(dir.filePath("settings.ini"), nullptr, fc.clock(), false);

        backend.setTimerPreset(125);
        QCOMPARE(backend.timerHours(), QString("00"));
        QCOMPARE(backend.timerMinutes(), QString("02"));
        QCOMPARE(backend.timerSeconds(), QString("05"));
        QCOMPARE(backend.timerProgress(), 0.0);

        backend.adjustTimerPart(1, 1); // +1 min -> 03:05 (185s)
        QCOMPARE(backend.timerMinutes(), QString("03"));
        QCOMPARE(backend.timerConfiguredSeconds(), 185);

        backend.startPauseTimer();
        QVERIFY(backend.timerRunning());

        // 62ms later (crossing wall-clock second boundary): still 185s remaining.
        fc.advanceMs(62);
        backend.tick();
        QCOMPARE(backend.timerRemainingSeconds(), 185);

        // 85s total elapsed -> 100s remaining.
        fc.advanceMs(85000 - 62);
        backend.tick();
        QCOMPARE(backend.timerRemainingSeconds(), 100);
        QVERIFY(backend.timerProgress() > 0.4);

        // Pause mid-second (400ms into a second); steppers must not wipe paused time.
        fc.advanceMs(400);
        backend.startPauseTimer();
        QVERIFY(!backend.timerRunning());
        QVERIFY(backend.timerPaused());
        QCOMPARE(backend.timerRemainingSeconds(), 100);
        backend.adjustTimerPart(1, 5);
        QCOMPARE(backend.timerRemainingSeconds(), 100);
        QCOMPARE(backend.timerConfiguredSeconds(), 185);

        // Sleep while paused (60s): remaining time must not change.
        fc.advanceSecs(60);
        backend.tick();
        QCOMPARE(backend.timerRemainingSeconds(), 100);

        // Resume, then simulate a 120s system suspend (boot time advances past deadline).
        backend.startPauseTimer();
        fc.advanceSecs(120);
        backend.tick();
        QVERIFY(!backend.timerRunning());
        QCOMPARE(backend.timerRemainingSeconds(), 0);
        QVERIFY(backend.alertActive());
        QCOMPARE(backend.alertKind(), QString("timer"));

        backend.dismissAlert();
        QVERIFY(!backend.alertActive());

        backend.resetTimer();
        QCOMPARE(backend.timerRemainingSeconds(), 185);
    }

    void timerStepperEdgeCases()
    {
        QTemporaryDir dir;
        FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(10, 0, 0)), 0};
        Backend backend(dir.filePath("settings.ini"), nullptr, fc.clock(), false);

        backend.setTimerPreset(60); // 00:01:00
        backend.adjustTimerPart(1, -1); // Should wrap to 00:59:00, not 00:00:01
        QCOMPARE(backend.timerConfigHours(), 0);
        QCOMPARE(backend.timerConfigMinutes(), 59);
        QCOMPARE(backend.timerConfigSeconds(), 0);

        backend.adjustTimerPart(1, 1); // Reversible back to 00:01:00
        QCOMPARE(backend.timerConfigMinutes(), 1);
        QCOMPARE(backend.timerConfigSeconds(), 0);

        // Large negative delta must wrap safely without negative modulo.
        backend.adjustTimerPart(0, -250);
        QVERIFY(backend.timerConfigHours() >= 0 && backend.timerConfigHours() < 100);
        QCOMPARE(backend.timerConfigHours(), 50);
    }

    void alarmsPersistStableOrderToggleDataChangedAndSnooze()
    {
        QTemporaryDir dir;
        const QString settingsPath = dir.filePath("settings.ini");
        FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(15, 29, 0)), 0};
        QString firstId;
        {
            Backend b(settingsPath, nullptr, fc.clock(), false);
            b.addAlarm(15, 30, "Standup", 0);
            firstId = b.addAlarm(7, 15, "Wake up A", 0x3E); // Mon-Fri
            b.addAlarm(7, 15, "Wake up B", 0x3E);           // Same time: must stay after A

            AlarmModel *model = b.alarmModel();
            QCOMPARE(model->rowCount(), 3);
            QCOMPARE(model->data(model->index(0), AlarmModel::LabelRole).toString(), QString("Wake up A"));
            QCOMPARE(model->data(model->index(1), AlarmModel::LabelRole).toString(), QString("Wake up B"));
            QCOMPARE(model->data(model->index(2), AlarmModel::TimeTextRole).toString(), QString("15:30"));
        }

        {
            Backend reloaded(settingsPath, nullptr, fc.clock(), false);
            AlarmModel *model = reloaded.alarmModel();
            QCOMPARE(model->rowCount(), 3);
            QCOMPARE(reloaded.activeAlarmCount(), 3);

            // Toggling emits dataChanged without resetting the model (keeps delegate animations alive).
            QSignalSpy dataChangedSpy(model, &QAbstractItemModel::dataChanged);
            QSignalSpy resetSpy(model, &QAbstractItemModel::modelReset);
            reloaded.toggleAlarm(firstId);
            QCOMPARE(dataChangedSpy.count(), 1);
            QCOMPARE(resetSpy.count(), 0);
            QCOMPARE(reloaded.activeAlarmCount(), 2);

            // Fire the one-time 15:30 alarm via tick() -> triggers alert and auto-disables itself.
            fc.advanceSecs(60);
            reloaded.tick();
            QVERIFY(reloaded.alertActive());
            QCOMPARE(reloaded.alertKind(), QString("alarm"));
            QCOMPARE(reloaded.alertLabel(), QString("Standup"));
            QCOMPARE(reloaded.activeAlarmCount(), 1);

            // Snooze 5 minutes -> persisted in settings.
            reloaded.snoozeAlert(5);
            QVERIFY(!reloaded.alertActive());
            QVERIFY(reloaded.snoozeActive());
            QCOMPARE(reloaded.snoozeTimeText(), QString("15:35"));
        }

        // Reopen before snooze expires -> snooze is restored and fires at 15:35.
        Backend afterRestart(settingsPath, nullptr, fc.clock(), false);
        QVERIFY(afterRestart.snoozeActive());
        QCOMPARE(afterRestart.snoozeTimeText(), QString("15:35"));

        fc.advanceSecs(5 * 60);
        afterRestart.tick();
        QVERIFY(afterRestart.alertActive());
        QVERIFY(!afterRestart.snoozeActive());
        QCOMPARE(afterRestart.alertLabel(), QString("Standup"));
        afterRestart.dismissAlert();

        afterRestart.deleteAlarm(firstId);
        QCOMPARE(afterRestart.alarmModel()->rowCount(), 2);
    }

    void missedAlarmsAcrossSuspendMidnightDstAndGraceWindow()
    {
        // 1) Short suspend across 07:00
        {
            QTemporaryDir dir;
            FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(6, 58, 10)), 0};
            Backend b(dir.filePath("s1.ini"), nullptr, fc.clock(), false);
            b.addAlarm(7, 0, "Morning", 0);

            fc.advanceSecs(5 * 60); // 07:03:10
            b.tick();
            QVERIFY(b.alertActive());
            QCOMPARE(b.alertLabel(), QString("Morning"));
            QCOMPARE(b.alertTimeText(), QString("07:00"));
        }

        // 2) Midnight suspend crossing Fri -> Sat
        {
            QTemporaryDir dir;
            FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(23, 58, 0)), 0}; // Friday
            Backend b(dir.filePath("s2.ini"), nullptr, fc.clock(), false);
            b.addAlarm(23, 59, "Friday late", 1 << 5); // Fri
            b.addAlarm(0, 1, "Saturday early", 1 << 6); // Sat

            fc.advanceSecs(4 * 60); // Sat 00:02:00
            b.tick();
            QVERIFY(b.alertActive());
            QCOMPARE(b.alertLabel(), QString("Friday late"));
            QCOMPARE(b.pendingAlertCount(), 1);
            b.dismissAlert();
            QVERIFY(b.alertActive());
            QCOMPARE(b.alertLabel(), QString("Saturday early"));
        }

        // 3) DST spring-forward jump (01:59:59 -> 03:00:00, 1s elapsed) fires 02:30 alarm
        {
            QTemporaryDir dir;
            const QTimeZone tz("America/New_York");
            // 2026-03-08 01:59:59 EST -> +1s -> 03:00:00 EDT
            FakeClock fc{QDateTime(QDate(2026, 3, 8), QTime(1, 59, 59), tz), 0};
            Backend b(dir.filePath("s3.ini"), nullptr, fc.clock(), false);
            b.addAlarm(2, 30, "DST alarm", 0);

            fc.advanceSecs(1);
            QCOMPARE(fc.wall.time(), QTime(3, 0, 0));
            b.tick();
            QVERIFY(b.alertActive());
            QCOMPARE(b.alertLabel(), QString("DST alarm"));
        }

        // 4) Long suspend (5h) skips stale 07:00 alarm, fires recent 11:45 alarm
        {
            QTemporaryDir dir;
            FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(6, 58, 0)), 0};
            Backend b(dir.filePath("s4.ini"), nullptr, fc.clock(), false);
            b.addAlarm(7, 0, "Stale", 0);
            b.addAlarm(11, 45, "Recent", 0);

            fc.advanceSecs(5 * 3600 + 5 * 60); // 12:03:00
            b.tick();
            QVERIFY(b.alertActive());
            QCOMPARE(b.alertLabel(), QString("Recent"));
            QCOMPARE(b.pendingAlertCount(), 0);
        }
    }

    void alertQueueHandlesCollisionsWithoutOverwriting()
    {
        QTemporaryDir dir;
        FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(10, 0, 0)), 0};
        Backend b(dir.filePath("settings.ini"), nullptr, fc.clock(), false);

        // Two alarms at 10:01 + a 60s timer finishing at 10:01
        b.addAlarm(10, 1, "Pills", 0);
        b.addAlarm(10, 1, "Meeting", 0);
        b.setTimerPreset(60);
        b.startPauseTimer();

        fc.advanceSecs(60);
        b.tick();

        // Timer alert is active, both alarms queued behind it.
        QVERIFY(b.alertActive());
        QCOMPARE(b.alertKind(), QString("timer"));
        QCOMPARE(b.pendingAlertCount(), 2);

        b.dismissAlert();
        QVERIFY(b.alertActive());
        QCOMPARE(b.alertKind(), QString("alarm"));
        QCOMPARE(b.alertLabel(), QString("Pills"));
        QCOMPARE(b.pendingAlertCount(), 1);

        // Snooze "Pills" for 5 minutes (10:06) -> immediately shows "Meeting".
        b.snoozeAlert(5);
        QVERIFY(b.alertActive());
        QCOMPARE(b.alertLabel(), QString("Meeting"));
        QCOMPARE(b.pendingAlertCount(), 0);
        b.dismissAlert();
        QVERIFY(!b.alertActive());

        // Add another alarm at 10:06 so it collides with the snoozed "Pills" alarm.
        b.addAlarm(10, 6, "Call", 0);
        fc.advanceSecs(5 * 60); // 10:06:00
        b.tick();
        QVERIFY(b.alertActive());
        QCOMPARE(b.alertLabel(), QString("Pills"));
        QCOMPARE(b.pendingAlertCount(), 1);

        // 1 second later (10:06:01): must NOT overwrite active snooze alert.
        fc.advanceSecs(1);
        b.tick();
        QCOMPARE(b.alertLabel(), QString("Pills"));
        QCOMPARE(b.pendingAlertCount(), 1);

        b.dismissAlert();
        QCOMPARE(b.alertLabel(), QString("Call"));
    }

    void corruptedSettingsRecoverCleanly()
    {
        QTemporaryDir dir;
        const QString settingsPath = dir.filePath("corrupt.ini");
        write(settingsPath,
              "[General]\n"
              "scaleFactor=99.5\n"
              "timerConfiguredSeconds=-42\n"
              "alarmsJson={not valid json\n"
              "snoozeTarget=invalid-date\n");

        FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(10, 0, 0)), 0};
        Backend b(settingsPath, nullptr, fc.clock(), false);
        QCOMPARE(b.scaleFactor(), 1.25);
        QCOMPARE(b.timerConfiguredSeconds(), 1);
        QCOMPARE(b.alarmModel()->rowCount(), 0);
        QVERIFY(!b.snoozeActive());
    }

    void themeFallsBackAndReadsOmarchyAccent()
    {
        QTemporaryDir dir;
        Theme fallback(dir.path());
        QCOMPARE(fallback.accent(), QString("#FFD60A"));
        QCOMPARE(fallback.accentForeground(), QString("black"));
        QCOMPARE(fallback.radius(), 0);

        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml",
              "mode = \"dark\"\n"
              "accent = \"#112233\"\n"
              "background = \"#1a1b26\"\n");

        Theme loaded(dir.path());
        QCOMPARE(loaded.accent(), QString("#112233"));
        QCOMPARE(loaded.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandSocketsWithoutPolling()
    {
        QTemporaryDir dir;
        QLocalServer cmdServer;
        QLocalServer eventServer;
        const QString cmdPath = dir.filePath(".socket.sock");
        const QString eventPath = dir.filePath(".socket2.sock");
        QVERIFY(cmdServer.listen(cmdPath));
        QVERIFY(eventServer.listen(eventPath));

        QByteArray reply = "{\"int\":0}";
        QObject::connect(&cmdServer, &QLocalServer::newConnection, &cmdServer, [&] {
            while (QLocalSocket *client = cmdServer.nextPendingConnection()) {
                QObject::connect(client, &QLocalSocket::readyRead, client, [client, &reply] {
                    const QByteArray req = client->readAll();
                    if (req.contains("decoration:rounding")) {
                        client->write(reply);
                        client->flush();
                        client->disconnectFromServer();
                    }
                });
                QObject::connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
            }
        });

        QLocalSocket *eventClient = nullptr;
        QObject::connect(&eventServer, &QLocalServer::newConnection, &eventServer, [&] {
            eventClient = eventServer.nextPendingConnection();
        });

        Theme theme(dir.path(), nullptr, dir.path());
        QTRY_VERIFY(eventClient != nullptr);
        QCOMPARE(theme.radius(), 0);

        reply = "{\"int\":8}";
        eventClient->write("workspace>>2\nconfigreloaded>>\n");
        eventClient->flush();
        QTRY_COMPARE(theme.radius(), 8);
    }

    void translatorFollowsFileCyclesAndReturnsToSystem()
    {
        QTemporaryDir dir;
        const QString langFile = dir.filePath("language");
        const QString settingsFile = dir.filePath("settings.ini");

        {
            Translator t(langFile, ":/i18n", settingsFile);
            QCOMPARE(t.language(), QString("en"));
            QCOMPARE(t.shortCode(), QString("EN"));
            QVERIFY(!t.isPortuguese());
            QVERIFY(!t.hasOverride());

            t.toggleLanguage();
            QCOMPARE(t.language(), QString("pt-BR"));
            QCOMPARE(t.shortCode(), QString("PT"));
            QVERIFY(t.isPortuguese());
            QVERIFY(t.hasOverride());
            QCOMPARE(t.translate("Main", "Clock"), QString("Relógio"));
            QCOMPARE(t.translate("Main", "Alarm"), QString("Alarme"));
            const QString ptSysTip = t.translate("Main", "Language: %1 (system) — click to switch");
            const QString ptOvrTip = t.translate("Main", "Language: %1 — click to switch, right-click for system");
            QVERIFY(!ptSysTip.isEmpty() && ptSysTip.contains(QStringLiteral("%1")));
            QVERIFY(!ptOvrTip.isEmpty() && ptOvrTip.contains(QStringLiteral("%1")));
            QVERIFY(ptSysTip != QStringLiteral("Language: %1 (system) — click to switch"));
            QVERIFY(ptOvrTip != QStringLiteral("Language: %1 — click to switch, right-click for system"));
        }

        // Reloading restores the saved PT-BR override; toggling back clears the override.
        {
            Translator reloaded(langFile, ":/i18n", settingsFile);
            QCOMPARE(reloaded.language(), QString("pt-BR"));
            QVERIFY(reloaded.hasOverride());
            reloaded.toggleLanguage();
            QCOMPARE(reloaded.language(), QString("en"));
            QVERIFY(!reloaded.hasOverride());
        }

        // Non-PT/EN system language (da) cycles da -> pt-BR -> en -> da.
        write(langFile, "da\n");
        Translator da(langFile, ":/i18n", settingsFile);
        QCOMPARE(da.language(), QString("da"));
        QCOMPARE(da.shortCode(), QString("DA"));
        QVERIFY(!da.hasOverride());
        QCOMPARE(da.translate("Main", "Keyboard Shortcuts"), QString("Tastaturgenveje"));
        QCOMPARE(da.translate("Main", "Clock"), QString("Ur"));
        const QString daSysTip = da.translate("Main", "Language: %1 (system) — click to switch");
        const QString daOvrTip = da.translate("Main", "Language: %1 — click to switch, right-click for system");
        QVERIFY(!daSysTip.isEmpty() && daSysTip.contains(QStringLiteral("%1")));
        QVERIFY(!daOvrTip.isEmpty() && daOvrTip.contains(QStringLiteral("%1")));
        QVERIFY(daSysTip != QStringLiteral("Language: %1 (system) — click to switch"));
        QVERIFY(daOvrTip != QStringLiteral("Language: %1 — click to switch, right-click for system"));

        da.toggleLanguage();
        QCOMPARE(da.language(), QString("pt-BR"));
        QVERIFY(da.hasOverride());

        da.toggleLanguage();
        QCOMPARE(da.language(), QString("en"));
        QVERIFY(da.hasOverride());

        da.toggleLanguage();
        QCOMPARE(da.language(), QString("da"));
        QVERIFY(!da.hasOverride());

        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
    }

    void qmlLoadsAndBindsWithoutWarnings()
    {
        QTemporaryDir dir;
        FakeClock fc{QDateTime(QDate(2026, 12, 4), QTime(14, 30, 0)), 0};
        Translator translator(dir.filePath("language"), ":/i18n", dir.filePath("settings.ini"));
        Theme theme(dir.path());
        Backend backend(dir.filePath("settings.ini"), nullptr, fc.clock(), false);
        const QString alarmId = backend.addAlarm(14, 31, "Standup", 0);

        QQuickStyle::setStyle("Material");
        QQmlApplicationEngine engine;
        QList<QQmlError> warnings;
        QObject::connect(&engine, &QQmlApplicationEngine::warnings, &engine,
                         [&](const QList<QQmlError> &errs) { warnings.append(errs); });
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.load(QUrl("qrc:/Main.qml"));

        QVERIFY(!engine.rootObjects().isEmpty());
        backend.setMode(Backend::TimerMode);
        backend.setMode(Backend::AlarmMode);
        backend.toggleAlarm(alarmId);
        backend.toggleAlarm(alarmId);
        fc.advanceSecs(60);
        backend.tick(); // Fires alarm -> shows AlertOverlay
        QVERIFY(backend.alertActive());
        backend.dismissAlert();
        QCoreApplication::processEvents();
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.isEmpty() ? QString() : warnings.first().toString()));
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(contents), contents.size());
    }
};

QTEST_MAIN(KlokTests)
#include "klok_tests.moc"
