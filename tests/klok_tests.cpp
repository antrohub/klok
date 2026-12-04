#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "theme.h"
#include "translator.h"

class KlokTests : public QObject {
    Q_OBJECT

private slots:
    void formats24HourTimeAndInCardDates()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("settings.ini"));
        backend.setSilentForTesting(true);

        backend.setTimeForTesting(QDateTime(QDate(2026, 12, 4), QTime(9, 5, 7)));
        QCOMPARE(backend.hours(), QString("09"));
        QCOMPARE(backend.minutes(), QString("05"));
        QCOMPARE(backend.seconds(), QString("07"));
        QCOMPARE(backend.formatShortDate("en"), QString("Dec 4"));
        QCOMPARE(backend.formatWeekday("en"), QString("Friday"));
        QCOMPARE(backend.formatShortDate("pt-BR"), QString("4 dez"));
        QCOMPARE(backend.formatWeekday("pt-BR"), QString("Sexta-feira"));
    }

    void darkModeAndZoomPersist()
    {
        QTemporaryDir dir;
        const QString settingsPath = dir.filePath("settings.ini");
        {
            Backend first(settingsPath);
            first.setSilentForTesting(true);
            QCOMPARE(first.darkMode(), true);
            first.toggleDarkMode();
            first.zoomIn();
            first.zoomIn();
            first.setTimerPreset(900);
        }

        Backend second(settingsPath);
        second.setSilentForTesting(true);
        QCOMPARE(second.darkMode(), false);
        QCOMPARE(second.scaleFactor(), 1.10);
        QCOMPARE(second.timerConfiguredSeconds(), 900);
    }

    void clampsZoomScale()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("settings.ini"));
        backend.setSilentForTesting(true);

        for (int i = 0; i < 20; ++i)
            backend.zoomOut();
        QCOMPARE(backend.scaleFactor(), 0.60);

        for (int i = 0; i < 30; ++i)
            backend.zoomIn();
        QCOMPARE(backend.scaleFactor(), 1.25);

        backend.resetZoom();
        QCOMPARE(backend.scaleFactor(), 1.0);
    }

    void timerPresetStepCountdownAndAlert()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("settings.ini"));
        backend.setSilentForTesting(true);

        backend.setTimerPreset(125);
        QCOMPARE(backend.timerHours(), QString("00"));
        QCOMPARE(backend.timerMinutes(), QString("02"));
        QCOMPARE(backend.timerSeconds(), QString("05"));
        QCOMPARE(backend.timerProgress(), 0.0);

        backend.adjustTimerPart(1, 1); // +1 min -> 03:05
        QCOMPARE(backend.timerMinutes(), QString("03"));
        QCOMPARE(backend.timerConfiguredSeconds(), 185);

        backend.startPauseTimer();
        QVERIFY(backend.timerRunning());
        backend.advanceTimerSecondsForTesting(85);
        QCOMPARE(backend.timerRemainingSeconds(), 100);
        QVERIFY(backend.timerProgress() > 0.4);

        backend.startPauseTimer(); // Pause
        QVERIFY(!backend.timerRunning());
        QVERIFY(backend.timerPaused());

        backend.startPauseTimer(); // Resume
        backend.advanceTimerSecondsForTesting(100);
        QVERIFY(!backend.timerRunning());
        QCOMPARE(backend.timerRemainingSeconds(), 0);
        QVERIFY(backend.alertActive());
        QCOMPARE(backend.alertKind(), QString("timer"));

        backend.dismissAlert();
        QVERIFY(!backend.alertActive());

        backend.resetTimer();
        QCOMPARE(backend.timerRemainingSeconds(), 185);
    }

    void alarmsPersistFireOnceAndSnooze()
    {
        QTemporaryDir dir;
        const QString settingsPath = dir.filePath("settings.ini");
        QString firstId;
        {
            Backend b(settingsPath);
            b.setSilentForTesting(true);
            b.addAlarm(15, 30, "Standup", 0);
            b.addAlarm(7, 15, "Wake up", 0x3E); // Mon-Fri
            QCOMPARE(b.alarms().size(), 2);
            // Sorted chronologically: 07:15 first, 15:30 second.
            QCOMPARE(b.alarms().at(0).toMap().value("timeText").toString(), QString("07:15"));
            QCOMPARE(b.alarms().at(1).toMap().value("timeText").toString(), QString("15:30"));
            firstId = b.alarms().at(0).toMap().value("id").toString();
        }

        Backend reloaded(settingsPath);
        reloaded.setSilentForTesting(true);
        QCOMPARE(reloaded.alarms().size(), 2);
        QCOMPARE(reloaded.activeAlarmCount(), 2);

        // Disable the 07:15 alarm, verify count drops.
        reloaded.toggleAlarm(firstId);
        QCOMPARE(reloaded.activeAlarmCount(), 1);

        // Fire the one-time 15:30 alarm -> triggers alert and auto-disables itself.
        reloaded.setTimeForTesting(QDateTime(QDate(2026, 12, 4), QTime(15, 30, 0)));
        QVERIFY(reloaded.alertActive());
        QCOMPARE(reloaded.alertKind(), QString("alarm"));
        QCOMPARE(reloaded.alertLabel(), QString("Standup"));
        QCOMPARE(reloaded.activeAlarmCount(), 0);

        // Snooze 5 minutes -> fires again at 15:35.
        reloaded.snoozeAlert(5);
        QVERIFY(!reloaded.alertActive());
        QVERIFY(reloaded.snoozeActive());
        QCOMPARE(reloaded.snoozeTimeText(), QString("15:35"));

        reloaded.setTimeForTesting(QDateTime(QDate(2026, 12, 4), QTime(15, 35, 0)));
        QVERIFY(reloaded.alertActive());
        QVERIFY(!reloaded.snoozeActive());
        reloaded.dismissAlert();

        // Delete alarm
        reloaded.deleteAlarm(firstId);
        QCOMPARE(reloaded.alarms().size(), 1);
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsOmarchyPalette()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml",
              "mode = \"dark\"\n"
              "accent = \"#112233\"\n"
              "darker_background = \"#0e0e14\"\n"
              "background = \"#1a1b26\"\n"
              "lighter_background = \"#24283b\"\n"
              "bright_foreground = \"#c0caf5\"\n"
              "dark_foreground = \"#565f89\"\n");

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json");
        const QString command = dir.filePath("hyprctl");
        write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n");
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        write(response, "{\"int\":0}");

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        write(response, "{\"int\":6}");
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFollowsFileAndTogglePersists()
    {
        QTemporaryDir dir;
        const QString langFile = dir.filePath("language");
        const QString settingsFile = dir.filePath("settings.ini");

        {
            Translator t(langFile, ":/i18n", settingsFile);
            QCOMPARE(t.language(), QString("en"));
            QVERIFY(!t.isPortuguese());

            t.toggleLanguage();
            QCOMPARE(t.language(), QString("pt-BR"));
            QVERIFY(t.isPortuguese());
            QCOMPARE(t.translate("Main", "Clock"), QString("Relógio"));
            QCOMPARE(t.translate("Main", "Alarm"), QString("Alarme"));
        }

        // Reloading restores the saved PT-BR override.
        Translator reloaded(langFile, ":/i18n", settingsFile);
        QCOMPARE(reloaded.language(), QString("pt-BR"));
        reloaded.toggleLanguage();
        QCOMPARE(reloaded.language(), QString("en"));
    }

    void translatorLoadsDanishAndPlurals()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "da\n");
        Translator translator(dir.path() + "/language", ":/i18n");
        QCOMPARE(translator.language(), QString("da"));
        QCOMPARE(translator.translate("Main", "Keyboard Shortcuts"), QString("Tastaturgenveje"));
        QCOMPARE(translator.translate("Main", "Clock"), QString("Ur"));
        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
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
