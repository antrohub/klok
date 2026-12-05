#pragma once

#include <QAbstractListModel>
#include <QDate>
#include <QDateTime>
#include <QObject>
#include <QSettings>
#include <QTimer>
#include <QVector>
#include <functional>
#include <memory>

#include "alarmmodel.h"

class QSoundEffect;

struct Clock {
    std::function<QDateTime()> now;
    std::function<qint64()> bootMs;

    static Clock system();
};

class Backend : public QObject {
    Q_OBJECT

    // Clock (always 24-hour with discreet seconds & in-card date)
    Q_PROPERTY(QString hours READ hours NOTIFY timeChanged)
    Q_PROPERTY(QString minutes READ minutes NOTIFY timeChanged)
    Q_PROPERTY(QString seconds READ seconds NOTIFY timeChanged)
    Q_PROPERTY(QDateTime currentTime READ currentTime NOTIFY timeChanged)
    Q_PROPERTY(QDate currentDate READ currentDate NOTIFY dateChanged)

    // Mode & preferences
    Q_PROPERTY(int mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(bool darkMode READ darkMode NOTIFY preferencesChanged)
    Q_PROPERTY(double scaleFactor READ scaleFactor NOTIFY preferencesChanged)
    Q_PROPERTY(QString clockFontFamily READ clockFontFamily CONSTANT)

    // Timer state
    Q_PROPERTY(QString timerHours READ timerHours NOTIFY timerChanged)
    Q_PROPERTY(QString timerMinutes READ timerMinutes NOTIFY timerChanged)
    Q_PROPERTY(QString timerSeconds READ timerSeconds NOTIFY timerChanged)
    Q_PROPERTY(int timerConfiguredSeconds READ timerConfiguredSeconds NOTIFY timerChanged)
    Q_PROPERTY(int timerRemainingSeconds READ timerRemainingSeconds NOTIFY timerChanged)
    Q_PROPERTY(int timerConfigHours READ timerConfigHours NOTIFY timerChanged)
    Q_PROPERTY(int timerConfigMinutes READ timerConfigMinutes NOTIFY timerChanged)
    Q_PROPERTY(int timerConfigSeconds READ timerConfigSeconds NOTIFY timerChanged)
    Q_PROPERTY(double timerProgress READ timerProgress NOTIFY timerChanged)
    Q_PROPERTY(bool timerRunning READ timerRunning NOTIFY timerChanged)
    Q_PROPERTY(bool timerPaused READ timerPaused NOTIFY timerChanged)

    // Alarms
    Q_PROPERTY(QAbstractListModel *alarmModel READ alarmModel CONSTANT)
    Q_PROPERTY(int activeAlarmCount READ activeAlarmCount NOTIFY alarmsChanged)

    // Active alert & snooze
    Q_PROPERTY(bool alertActive READ alertActive NOTIFY alertChanged)
    Q_PROPERTY(QString alertKind READ alertKind NOTIFY alertChanged)
    Q_PROPERTY(QString alertLabel READ alertLabel NOTIFY alertChanged)
    Q_PROPERTY(QString alertTimeText READ alertTimeText NOTIFY alertChanged)
    Q_PROPERTY(int pendingAlertCount READ pendingAlertCount NOTIFY alertChanged)
    Q_PROPERTY(bool snoozeActive READ snoozeActive NOTIFY alertChanged)
    Q_PROPERTY(QString snoozeTimeText READ snoozeTimeText NOTIFY alertChanged)

public:
    enum Mode {
        ClockMode = 0,
        TimerMode = 1,
        AlarmMode = 2
    };
    Q_ENUM(Mode)

    explicit Backend(const QString &settingsFile = {}, QObject *parent = nullptr,
                     Clock clock = Clock::system(), bool interactive = true);
    ~Backend() override;

    QString hours() const { return m_hours; }
    QString minutes() const { return m_minutes; }
    QString seconds() const { return m_seconds; }
    QDateTime currentTime() const { return m_currentTime; }
    QDate currentDate() const { return m_currentTime.date(); }

    int mode() const { return m_mode; }
    bool darkMode() const { return m_darkMode; }
    double scaleFactor() const { return m_scaleFactor; }
    QString clockFontFamily() const { return m_clockFontFamily; }

    QString timerHours() const;
    QString timerMinutes() const;
    QString timerSeconds() const;
    int timerConfiguredSeconds() const { return m_timerConfiguredSeconds; }
    int timerRemainingSeconds() const { return m_timerRemainingSeconds; }
    int timerConfigHours() const { return m_timerConfiguredSeconds / 3600; }
    int timerConfigMinutes() const { return (m_timerConfiguredSeconds % 3600) / 60; }
    int timerConfigSeconds() const { return m_timerConfiguredSeconds % 60; }
    double timerProgress() const;
    bool timerRunning() const { return m_timerRunning; }
    bool timerPaused() const;

    AlarmModel *alarmModel() { return &m_alarmModel; }
    int activeAlarmCount() const { return m_alarmModel.activeCount(); }

    bool alertActive() const { return m_alertActive; }
    QString alertKind() const { return m_alertKind; }
    QString alertLabel() const { return m_alertLabel; }
    QString alertTimeText() const { return m_alertTimeText; }
    int pendingAlertCount() const { return m_alertQueue.size(); }
    bool snoozeActive() const { return m_snoozeTarget.isValid(); }
    QString snoozeTimeText() const { return m_snoozeTarget.isValid() ? m_snoozeTarget.toString("HH:mm") : QString(); }

    Q_INVOKABLE void setMode(int mode);
    Q_INVOKABLE void toggleDarkMode();
    Q_INVOKABLE void zoomIn();
    Q_INVOKABLE void zoomOut();
    Q_INVOKABLE void resetZoom();

    // Locale-aware in-card date helpers using Translator::formatLocale().
    Q_INVOKABLE QString formatShortDate(const QString &language) const;
    Q_INVOKABLE QString formatWeekday(const QString &language) const;

    // Timer actions
    Q_INVOKABLE void setTimerPreset(int totalSeconds);
    Q_INVOKABLE void adjustTimerPart(int part, int delta);
    Q_INVOKABLE void startPauseTimer();
    Q_INVOKABLE void resetTimer();

    // Alarm actions
    Q_INVOKABLE QString addAlarm(int hour, int minute, const QString &label, int daysMask);
    Q_INVOKABLE void toggleAlarm(const QString &id);
    Q_INVOKABLE void deleteAlarm(const QString &id);
    Q_INVOKABLE void cancelSnooze();

    // Alert actions
    Q_INVOKABLE void dismissAlert();
    Q_INVOKABLE void snoozeAlert(int minutes = 5);

    // Drives one clock/timer/alarm evaluation cycle using the injected Clock.
    void tick();

    static QString resolveClockFont();

signals:
    void timeChanged();
    void dateChanged();
    void modeChanged();
    void preferencesChanged();
    void timerChanged();
    void alarmsChanged();
    void alertChanged();

private:
    struct AlertItem {
        QString kind;
        QString label;
        QString timeText;
    };

    struct WallMinute {
        QDate date;
        int minuteOfDay = -1;

        bool isValid() const { return date.isValid() && minuteOfDay >= 0; }
        bool operator==(const WallMinute &o) const { return date == o.date && minuteOfDay == o.minuteOfDay; }
        bool operator!=(const WallMinute &o) const { return !(*this == o); }
        bool operator<(const WallMinute &o) const {
            return date != o.date ? date < o.date : minuteOfDay < o.minuteOfDay;
        }
        bool operator<=(const WallMinute &o) const { return !(o < *this); }
    };

    void scheduleNextTick(const QDateTime &now, qint64 bootMs);
    void applyTime(const QDateTime &dateTime);
    void updateTimer(qint64 bootMs);
    void checkAlarms(const QDateTime &dateTime);
    void enqueueAlert(const QString &kind, const QString &label, const QString &timeText);
    void activateNextAlert();
    void startAlertSound();
    void stopAlertSound();
    void sendDesktopNotification(const QString &title, const QString &body) const;

    QSettings makeSettings() const;
    void loadSettings();
    void scheduleSaveSettings();
    void saveSettingsNow();
    void saveAlarms() const;
    void saveSnooze() const;

    QString m_settingsFile;
    Clock m_clock;
    bool m_interactive = true;

    QString m_clockFontFamily;
    QTimer m_timer;
    QTimer m_saveSettingsTimer;
    QTimer m_soundAutoStopTimer;
    bool m_settingsDirty = false;

    QDateTime m_currentTime;
    QString m_hours = QStringLiteral("00");
    QString m_minutes = QStringLiteral("00");
    QString m_seconds = QStringLiteral("00");

    int m_mode = ClockMode;
    bool m_darkMode = true;
    double m_scaleFactor = 1.0;

    int m_timerConfiguredSeconds = 300;
    int m_timerRemainingSeconds = 300;
    qint64 m_timerRemainingMs = 300000;
    qint64 m_timerDeadlineBootMs = 0;
    bool m_timerRunning = false;

    AlarmModel m_alarmModel;
    QDateTime m_lastAlarmCheck;
    WallMinute m_lastCheckedMinute;
    QDateTime m_snoozeTarget;
    QString m_snoozeLabel;

    bool m_alertActive = false;
    QString m_alertKind;
    QString m_alertLabel;
    QString m_alertTimeText;
    QVector<AlertItem> m_alertQueue;

    std::unique_ptr<QSoundEffect> m_sound;
};
