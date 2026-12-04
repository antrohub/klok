#pragma once

#include <QDateTime>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <memory>

class QSoundEffect;

struct AlarmEntry {
    QString id;
    int hour = 7;
    int minute = 0;
    QString label;
    // Bitmask: bit 0 = Sun, 1 = Mon, ..., 6 = Sat. Zero means one-time alarm.
    int daysMask = 0;
    bool enabled = true;
};

class Backend : public QObject {
    Q_OBJECT

    // Clock (always 24-hour with discreet seconds & in-card date)
    Q_PROPERTY(QString hours READ hours NOTIFY timeChanged)
    Q_PROPERTY(QString minutes READ minutes NOTIFY timeChanged)
    Q_PROPERTY(QString seconds READ seconds NOTIFY timeChanged)
    Q_PROPERTY(QDateTime currentTime READ currentTime NOTIFY timeChanged)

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
    Q_PROPERTY(QVariantList alarms READ alarms NOTIFY alarmsChanged)
    Q_PROPERTY(int activeAlarmCount READ activeAlarmCount NOTIFY alarmsChanged)

    // Active alert & snooze
    Q_PROPERTY(bool alertActive READ alertActive NOTIFY alertChanged)
    Q_PROPERTY(QString alertKind READ alertKind NOTIFY alertChanged)
    Q_PROPERTY(QString alertLabel READ alertLabel NOTIFY alertChanged)
    Q_PROPERTY(QString alertTimeText READ alertTimeText NOTIFY alertChanged)
    Q_PROPERTY(bool snoozeActive READ snoozeActive NOTIFY alertChanged)
    Q_PROPERTY(QString snoozeTimeText READ snoozeTimeText NOTIFY alertChanged)

public:
    enum Mode {
        ClockMode = 0,
        TimerMode = 1,
        AlarmMode = 2
    };
    Q_ENUM(Mode)

    explicit Backend(const QString &settingsFile = {}, QObject *parent = nullptr);
    ~Backend() override;

    QString hours() const { return m_hours; }
    QString minutes() const { return m_minutes; }
    QString seconds() const { return m_seconds; }
    QDateTime currentTime() const { return m_currentTime; }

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
    bool timerPaused() const { return !m_timerRunning && m_timerRemainingSeconds > 0 && m_timerRemainingSeconds < m_timerConfiguredSeconds; }

    QVariantList alarms() const;
    int activeAlarmCount() const;

    bool alertActive() const { return m_alertActive; }
    QString alertKind() const { return m_alertKind; }
    QString alertLabel() const { return m_alertLabel; }
    QString alertTimeText() const { return m_alertTimeText; }
    bool snoozeActive() const { return m_snoozeTarget.isValid(); }
    QString snoozeTimeText() const { return m_snoozeTarget.isValid() ? m_snoozeTarget.toString("HH:mm") : QString(); }

    Q_INVOKABLE void setMode(int mode);
    Q_INVOKABLE void toggleDarkMode();
    Q_INVOKABLE void zoomIn();
    Q_INVOKABLE void zoomOut();
    Q_INVOKABLE void resetZoom();

    // Locale-aware in-card date helpers ("Dec 4" / "4 dez" and "Friday" / "Sexta-feira").
    Q_INVOKABLE QString formatShortDate(const QString &language) const;
    Q_INVOKABLE QString formatWeekday(const QString &language) const;

    // Timer actions
    Q_INVOKABLE void setTimerPreset(int totalSeconds);
    Q_INVOKABLE void adjustTimerPart(int part, int delta);
    Q_INVOKABLE void startPauseTimer();
    Q_INVOKABLE void resetTimer();

    // Alarm actions
    Q_INVOKABLE void addAlarm(int hour, int minute, const QString &label, int daysMask);
    Q_INVOKABLE void toggleAlarm(const QString &id);
    Q_INVOKABLE void deleteAlarm(const QString &id);
    Q_INVOKABLE void cancelSnooze();

    // Alert actions
    Q_INVOKABLE void dismissAlert();
    Q_INVOKABLE void snoozeAlert(int minutes = 5);

    // Testing & offscreen visual verification helpers
    void setSilentForTesting(bool silent) { m_silentForTesting = silent; }
    void setTimeForTesting(const QDateTime &dateTime);
    void advanceTimerSecondsForTesting(int seconds);
    void triggerAlertForTesting(const QString &kind, const QString &label, const QString &timeText);

    static QString resolveClockFont();

signals:
    void timeChanged();
    void modeChanged();
    void preferencesChanged();
    void timerChanged();
    void alarmsChanged();
    void alertChanged();

private:
    void tick();
    void applyTime(const QDateTime &dateTime);
    void checkAlarms(const QDateTime &dateTime);
    void fireAlert(const QString &kind, const QString &label, const QString &timeText);
    void startAlertSound();
    void stopAlertSound();
    void sendDesktopNotification(const QString &title, const QString &body) const;
    void loadSettings();
    void saveSettings() const;
    void saveAlarms() const;

    QString m_settingsFile;
    QString m_clockFontFamily;
    QTimer m_timer;
    QDateTime m_currentTime;

    QString m_hours = "00";
    QString m_minutes = "00";
    QString m_seconds = "00";

    int m_mode = ClockMode;
    bool m_darkMode = true;
    double m_scaleFactor = 1.0;

    int m_timerConfiguredSeconds = 300;
    int m_timerRemainingSeconds = 300;
    bool m_timerRunning = false;

    QVector<AlarmEntry> m_alarms;
    QString m_lastAlarmMinuteKey;
    QDateTime m_snoozeTarget;
    QString m_snoozeLabel;

    bool m_alertActive = false;
    QString m_alertKind;
    QString m_alertLabel;
    QString m_alertTimeText;

    std::unique_ptr<QSoundEffect> m_sound;
    bool m_frozen = false;
    bool m_silentForTesting = false;
};
