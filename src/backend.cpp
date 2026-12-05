#include "backend.h"
#include "translator.h"

#include <QFontDatabase>
#include <QLocale>
#include <QProcess>
#include <QSoundEffect>
#include <QStandardPaths>
#include <QUrl>
#include <algorithm>
#include <cmath>
#include <time.h>

namespace {

constexpr double kMinScale = 0.60;
constexpr double kMaxScale = 1.25;
constexpr double kScaleStep = 0.05;
constexpr int kMaxTimerSeconds = 99 * 3600 + 59 * 60 + 59;
constexpr qint64 kMissedAlarmGraceSeconds = 60 * 60; // 60 minutes (covers short suspends and 1h DST jump)
constexpr int kSettingsDebounceMs = 250;
constexpr int kSoundAutoStopMs = 5 * 60 * 1000; // 5-minute safety cap for unattended alerts

double clampScale(double value) {
    const double clamped = std::clamp(value, kMinScale, kMaxScale);
    return std::round(clamped * 100.0) / 100.0;
}

QString pad2(int value) {
    return QStringLiteral("%1").arg(value, 2, 10, QChar('0'));
}

QString formatDuration(int totalSeconds) {
    return pad2(totalSeconds / 3600) + QLatin1Char(':') +
           pad2((totalSeconds % 3600) / 60) + QLatin1Char(':') +
           pad2(totalSeconds % 60);
}

int remainingSecondsFromMs(qint64 ms) {
    return ms <= 0 ? 0 : static_cast<int>((ms + 999) / 1000);
}

int wrapModulo(int value, int delta, int modulus) {
    return ((value + delta) % modulus + modulus) % modulus;
}

// Maps Qt's dayOfWeek (Mon=1..Sun=7) to our Sun=0..Sat=6 bitmask index.
int weekdayBit(int qtDayOfWeek) {
    return qtDayOfWeek == 7 ? 0 : qtDayOfWeek;
}

QString capitalizeFirst(const QString &text) {
    if (text.isEmpty())
        return text;
    return text.left(1).toUpper() + text.mid(1);
}

qint64 systemBootTimeMs() {
#if defined(CLOCK_BOOTTIME)
    struct timespec ts {};
    if (clock_gettime(CLOCK_BOOTTIME, &ts) == 0)
        return static_cast<qint64>(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000;
#endif
    return QDateTime::currentMSecsSinceEpoch();
}

} // namespace

Clock Clock::system() {
    return {
        [] { return QDateTime::currentDateTime(); },
        [] { return systemBootTimeMs(); },
    };
}

Backend::Backend(const QString &settingsFile, QObject *parent, Clock clock, bool interactive)
    : QObject(parent),
      m_settingsFile(settingsFile),
      m_clock(std::move(clock)),
      m_interactive(interactive),
      m_clockFontFamily(resolveClockFont()) {
    if (!m_clock.now)
        m_clock.now = [] { return QDateTime::currentDateTime(); };
    if (!m_clock.bootMs)
        m_clock.bootMs = [] { return systemBootTimeMs(); };

    connect(&m_alarmModel, &AlarmModel::activeCountChanged, this, &Backend::alarmsChanged);
    connect(&m_alarmModel, &AlarmModel::alarmsMutated, this, &Backend::saveAlarms);

    m_saveSettingsTimer.setSingleShot(true);
    m_saveSettingsTimer.setInterval(kSettingsDebounceMs);
    connect(&m_saveSettingsTimer, &QTimer::timeout, this, &Backend::saveSettingsNow);

    m_soundAutoStopTimer.setSingleShot(true);
    m_soundAutoStopTimer.setInterval(kSoundAutoStopMs);
    connect(&m_soundAutoStopTimer, &QTimer::timeout, this, &Backend::stopAlertSound);

    loadSettings();

    // Seed initial clock state without firing alarms synchronously before UI loads.
    const QDateTime initialNow = m_clock.now();
    applyTime(initialNow);
    m_lastAlarmCheck = initialNow;
    m_lastCheckedMinute = {initialNow.date(), initialNow.time().hour() * 60 + initialNow.time().minute()};

    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &Backend::tick);
    scheduleNextTick(initialNow, m_clock.bootMs());
}

Backend::~Backend() {
    if (m_settingsDirty)
        saveSettingsNow();
    stopAlertSound();
}

QString Backend::resolveClockFont() {
    const QStringList families = QFontDatabase::families();
    // Nimbus Sans Narrow Bold is the free metric clone of Helvetica Condensed
    // Bold, matching the classic split-flap clock proportions without bundling
    // proprietary assets.
    const QStringList preferred{
        "Nimbus Sans Narrow",
        "Helvetica Neue Condensed Bold",
        "Roboto Condensed",
        "Barlow Condensed",
        "Oswald",
        "Liberation Sans Narrow",
        "Liberation Sans",
        "Adwaita Sans"
    };
    for (const auto &candidate : preferred) {
        if (families.contains(candidate, Qt::CaseInsensitive))
            return candidate;
    }
    return QStringLiteral("sans-serif");
}

QString Backend::timerHours() const {
    return pad2(m_timerRemainingSeconds / 3600);
}

QString Backend::timerMinutes() const {
    return pad2((m_timerRemainingSeconds % 3600) / 60);
}

QString Backend::timerSeconds() const {
    return pad2(m_timerRemainingSeconds % 60);
}

double Backend::timerProgress() const {
    if (m_timerConfiguredSeconds <= 0)
        return 0.0;
    const double totalMs = static_cast<double>(m_timerConfiguredSeconds) * 1000.0;
    const double elapsedMs = std::clamp(totalMs - static_cast<double>(m_timerRemainingMs), 0.0, totalMs);
    return elapsedMs / totalMs;
}

bool Backend::timerPaused() const {
    return !m_timerRunning && m_timerRemainingMs > 0 &&
           m_timerRemainingMs < static_cast<qint64>(m_timerConfiguredSeconds) * 1000;
}

void Backend::setMode(int mode) {
    const int clamped = std::clamp(mode, static_cast<int>(ClockMode), static_cast<int>(AlarmMode));
    if (clamped == m_mode)
        return;
    m_mode = clamped;
    emit modeChanged();
}

void Backend::toggleDarkMode() {
    m_darkMode = !m_darkMode;
    saveSettingsNow();
    emit preferencesChanged();
}

void Backend::zoomIn() {
    const double next = clampScale(m_scaleFactor + kScaleStep);
    if (qFuzzyCompare(next, m_scaleFactor))
        return;
    m_scaleFactor = next;
    scheduleSaveSettings();
    emit preferencesChanged();
}

void Backend::zoomOut() {
    const double next = clampScale(m_scaleFactor - kScaleStep);
    if (qFuzzyCompare(next, m_scaleFactor))
        return;
    m_scaleFactor = next;
    scheduleSaveSettings();
    emit preferencesChanged();
}

void Backend::resetZoom() {
    if (qFuzzyCompare(m_scaleFactor, 1.0))
        return;
    m_scaleFactor = 1.0;
    scheduleSaveSettings();
    emit preferencesChanged();
}

QString Backend::formatShortDate(const QString &language) const {
    const QDate d = m_currentTime.date();
    if (!d.isValid())
        return {};
    const QLocale locale = Translator::formatLocale(language);
    if (language.startsWith(QLatin1String("en")))
        return locale.toString(d, QStringLiteral("MMM d"));
    if (language == QLatin1String("ja"))
        return QStringLiteral("%1月%2日").arg(d.month()).arg(d.day());
    QString month = locale.toString(d, QStringLiteral("MMM"));
    month.remove(QLatin1Char('.'));
    if (language.startsWith(QLatin1String("pt")))
        month = month.toLower();
    return QStringLiteral("%1 %2").arg(d.day()).arg(month);
}

QString Backend::formatWeekday(const QString &language) const {
    const QDate d = m_currentTime.date();
    if (!d.isValid())
        return {};
    const QLocale locale = Translator::formatLocale(language);
    return capitalizeFirst(locale.toString(d, QStringLiteral("dddd")));
}

void Backend::setTimerPreset(int totalSeconds) {
    const int clamped = std::clamp(totalSeconds, 1, kMaxTimerSeconds);
    m_timerRunning = false;
    m_timerConfiguredSeconds = clamped;
    m_timerRemainingSeconds = clamped;
    m_timerRemainingMs = static_cast<qint64>(clamped) * 1000;
    saveSettingsNow();
    emit timerChanged();
    scheduleNextTick(m_clock.now(), m_clock.bootMs());
}

void Backend::adjustTimerPart(int part, int delta) {
    if (m_timerRunning || timerPaused())
        return;
    int h = m_timerConfiguredSeconds / 3600;
    int m = (m_timerConfiguredSeconds % 3600) / 60;
    int s = m_timerConfiguredSeconds % 60;

    if (part == 0)
        h = wrapModulo(h, delta, 100);
    else if (part == 1)
        m = wrapModulo(m, delta, 60);
    else if (part == 2)
        s = wrapModulo(s, delta, 60);

    // Skip 00:00:00 cleanly in the direction of the step without introducing a stray second.
    if (h == 0 && m == 0 && s == 0) {
        if (part == 0)
            h = delta < 0 ? 99 : 1;
        else if (part == 1)
            m = delta < 0 ? 59 : 1;
        else
            s = delta < 0 ? 59 : 1;
    }

    const int next = std::clamp(h * 3600 + m * 60 + s, 1, kMaxTimerSeconds);
    m_timerConfiguredSeconds = next;
    m_timerRemainingSeconds = next;
    m_timerRemainingMs = static_cast<qint64>(next) * 1000;
    scheduleSaveSettings();
    emit timerChanged();
}

void Backend::startPauseTimer() {
    const qint64 bootMs = m_clock.bootMs();
    if (m_timerRunning) {
        m_timerRemainingMs = std::max<qint64>(0, m_timerDeadlineBootMs - bootMs);
        m_timerRemainingSeconds = remainingSecondsFromMs(m_timerRemainingMs);
        m_timerRunning = false;
        emit timerChanged();
        if (m_timerRemainingMs == 0)
            enqueueAlert(QStringLiteral("timer"), tr("Timer finished"), formatDuration(m_timerConfiguredSeconds));
        scheduleNextTick(m_clock.now(), bootMs);
        return;
    }

    if (m_timerRemainingMs <= 0) {
        m_timerRemainingSeconds = m_timerConfiguredSeconds;
        m_timerRemainingMs = static_cast<qint64>(m_timerConfiguredSeconds) * 1000;
    }
    if (m_timerRemainingMs <= 0)
        return;

    m_timerDeadlineBootMs = bootMs + m_timerRemainingMs;
    m_timerRemainingSeconds = remainingSecondsFromMs(m_timerRemainingMs);
    m_timerRunning = true;
    emit timerChanged();
    scheduleNextTick(m_clock.now(), bootMs);
}

void Backend::resetTimer() {
    m_timerRunning = false;
    m_timerRemainingSeconds = m_timerConfiguredSeconds;
    m_timerRemainingMs = static_cast<qint64>(m_timerConfiguredSeconds) * 1000;
    emit timerChanged();
    scheduleNextTick(m_clock.now(), m_clock.bootMs());
}

QString Backend::addAlarm(int hour, int minute, const QString &label, int daysMask) {
    return m_alarmModel.addAlarm(hour, minute, label, daysMask);
}

void Backend::toggleAlarm(const QString &id) {
    m_alarmModel.toggleAlarm(id);
}

void Backend::deleteAlarm(const QString &id) {
    m_alarmModel.deleteAlarm(id);
}

void Backend::cancelSnooze() {
    if (!m_snoozeTarget.isValid())
        return;
    m_snoozeTarget = {};
    m_snoozeLabel.clear();
    saveSnooze();
    emit alertChanged();
}

void Backend::dismissAlert() {
    if (!m_alertActive) {
        stopAlertSound();
        return;
    }
    if (!m_alertQueue.isEmpty()) {
        activateNextAlert();
        return;
    }
    stopAlertSound();
    m_alertActive = false;
    m_alertKind.clear();
    m_alertLabel.clear();
    m_alertTimeText.clear();
    emit alertChanged();
}

void Backend::snoozeAlert(int minutes) {
    if (!m_alertActive)
        return;
    const int mins = std::clamp(minutes, 1, 60);
    m_snoozeTarget = m_clock.now().addSecs(mins * 60);
    m_snoozeLabel = m_alertLabel;
    saveSnooze();

    if (!m_alertQueue.isEmpty()) {
        activateNextAlert();
        return;
    }

    stopAlertSound();
    m_alertActive = false;
    m_alertKind.clear();
    m_alertLabel.clear();
    m_alertTimeText.clear();
    emit alertChanged();
}

void Backend::tick() {
    const QDateTime now = m_clock.now();
    const qint64 bootMs = m_clock.bootMs();

    applyTime(now);
    updateTimer(bootMs);
    checkAlarms(now);
    scheduleNextTick(now, bootMs);
}

void Backend::scheduleNextTick(const QDateTime &now, qint64 bootMs) {
    if (!m_interactive)
        return;

    // Align wall-clock wakeups to the next whole second so flips land right on
    // the mark without polling multiple times per second.
    int delayMs = std::clamp(1000 - now.time().msec() + 12, 25, 1050);

    // While a timer is running, also wake right after its own 1-second boundary
    // so starting mid-second neither drops a second early nor delays expiry.
    if (m_timerRunning) {
        const qint64 remMs = std::max<qint64>(0, m_timerDeadlineBootMs - bootMs);
        const qint64 mod = remMs % 1000;
        const int nextTimerStepMs = static_cast<int>((mod == 0 ? 1000 : mod) + 10);
        delayMs = std::min(delayMs, std::clamp(nextTimerStepMs, 15, 1050));
    }

    m_timer.start(delayMs);
}

void Backend::applyTime(const QDateTime &dateTime) {
    const QTime t = dateTime.time();
    const QString hours = pad2(t.hour());
    const QString minutes = pad2(t.minute());
    const QString seconds = pad2(t.second());
    const bool dayChanged = m_currentTime.date() != dateTime.date();

    m_currentTime = dateTime;
    if (hours != m_hours || minutes != m_minutes || seconds != m_seconds || dayChanged) {
        m_hours = hours;
        m_minutes = minutes;
        m_seconds = seconds;
        emit timeChanged();
    }
    if (dayChanged)
        emit dateChanged();
}

void Backend::updateTimer(qint64 bootMs) {
    if (!m_timerRunning)
        return;

    const qint64 remMs = m_timerDeadlineBootMs - bootMs;
    if (remMs <= 0) {
        m_timerRemainingMs = 0;
        m_timerRemainingSeconds = 0;
        m_timerRunning = false;
        emit timerChanged();
        enqueueAlert(QStringLiteral("timer"), tr("Timer finished"), formatDuration(m_timerConfiguredSeconds));
        return;
    }

    m_timerRemainingMs = remMs;
    const int nextSec = remainingSecondsFromMs(remMs);
    if (nextSec != m_timerRemainingSeconds) {
        m_timerRemainingSeconds = nextSec;
        emit timerChanged();
    }
}

void Backend::checkAlarms(const QDateTime &dateTime) {
    // Check pending snooze without early-returning so a regular alarm in the
    // same minute is also evaluated and queued rather than clobbering snooze.
    if (m_snoozeTarget.isValid() && dateTime >= m_snoozeTarget) {
        const QString label = m_snoozeLabel;
        const QString timeStr = m_snoozeTarget.toString(QStringLiteral("HH:mm"));
        m_snoozeTarget = {};
        m_snoozeLabel.clear();
        saveSnooze();
        enqueueAlert(QStringLiteral("alarm"), label.isEmpty() ? tr("Alarm") : label, timeStr);
    }

    const WallMinute nowMin{dateTime.date(), dateTime.time().hour() * 60 + dateTime.time().minute()};
    if (!m_lastAlarmCheck.isValid() || !m_lastCheckedMinute.isValid()) {
        m_lastAlarmCheck = dateTime;
        m_lastCheckedMinute = nowMin;
        return;
    }

    // If the wall clock jumped backwards (NTP adjustment or DST fall-back),
    // re-anchor without re-firing alarms that already passed.
    if (dateTime < m_lastAlarmCheck) {
        m_lastAlarmCheck = dateTime;
        m_lastCheckedMinute = nowMin;
        return;
    }

    if (nowMin <= m_lastCheckedMinute) {
        m_lastAlarmCheck = dateTime;
        return;
    }

    // Evaluate (windowStart, nowMin], capping lookback so a long sleep does
    // not unleash hours-old alarms while still catching short suspends and 1h
    // DST spring-forward transitions.
    WallMinute windowStart = m_lastCheckedMinute;
    if (m_lastAlarmCheck.secsTo(dateTime) > kMissedAlarmGraceSeconds) {
        const QDateTime capped = dateTime.addSecs(-kMissedAlarmGraceSeconds);
        const WallMinute cappedMin{capped.date(), capped.time().hour() * 60 + capped.time().minute()};
        if (windowStart < cappedMin)
            windowStart = cappedMin;
    }

    QVector<QDate> dates{windowStart.date};
    if (nowMin.date != windowStart.date)
        dates.append(nowMin.date);

    QVector<AlertItem> firedAlerts;
    bool alarmsChangedFlag = false;

    const auto &entries = m_alarmModel.entries();
    for (const QDate &d : dates) {
        const int dayBit = 1 << weekdayBit(d.dayOfWeek());
        for (int row = 0; row < entries.size(); ++row) {
            const AlarmEntry &a = entries.at(row);
            if (!a.enabled)
                continue;
            if (a.daysMask != 0 && (a.daysMask & dayBit) == 0)
                continue;

            const WallMinute candidate{d, a.hour * 60 + a.minute};
            if (windowStart < candidate && candidate <= nowMin) {
                firedAlerts.append({
                    QStringLiteral("alarm"),
                    a.label.isEmpty() ? tr("Alarm") : a.label,
                    pad2(a.hour) + QLatin1Char(':') + pad2(a.minute)
                });
                if (a.daysMask == 0) {
                    if (m_alarmModel.disableAlarmAt(row))
                        alarmsChangedFlag = true;
                }
            }
        }
    }

    m_lastAlarmCheck = dateTime;
    m_lastCheckedMinute = nowMin;

    if (alarmsChangedFlag)
        saveAlarms();

    for (const auto &item : firedAlerts)
        enqueueAlert(item.kind, item.label, item.timeText);
}

void Backend::enqueueAlert(const QString &kind, const QString &label, const QString &timeText) {
    const QString notifTitle = kind == QLatin1String("timer") ? tr("Timer finished") : tr("Alarm");
    const QString notifBody = label.isEmpty() ? timeText : QStringLiteral("%1 — %2").arg(timeText, label);
    sendDesktopNotification(notifTitle, notifBody);

    if (m_alertActive) {
        m_alertQueue.append({kind, label, timeText});
        emit alertChanged();
        return;
    }

    m_alertActive = true;
    m_alertKind = kind;
    m_alertLabel = label;
    m_alertTimeText = timeText;
    emit alertChanged();
    startAlertSound();
}

void Backend::activateNextAlert() {
    if (m_alertQueue.isEmpty())
        return;
    const AlertItem next = m_alertQueue.takeFirst();
    m_alertActive = true;
    m_alertKind = next.kind;
    m_alertLabel = next.label;
    m_alertTimeText = next.timeText;
    emit alertChanged();
    startAlertSound();
}

void Backend::startAlertSound() {
    if (!m_interactive)
        return;
    if (!m_sound) {
        m_sound = std::make_unique<QSoundEffect>();
        m_sound->setSource(QUrl(QStringLiteral("qrc:/sounds/chime.wav")));
        m_sound->setLoopCount(QSoundEffect::Infinite);
        m_sound->setVolume(0.75);
    }
    if (!m_sound->isPlaying())
        m_sound->play();
    m_soundAutoStopTimer.start();
}

void Backend::stopAlertSound() {
    m_soundAutoStopTimer.stop();
    if (m_sound)
        m_sound->stop();
}

void Backend::sendDesktopNotification(const QString &title, const QString &body) const {
    if (!m_interactive)
        return;
    const QString notify = QStandardPaths::findExecutable(QStringLiteral("notify-send"));
    if (notify.isEmpty())
        return;
    QProcess::startDetached(notify, {QStringLiteral("-a"), QStringLiteral("Klok"),
                                     QStringLiteral("-i"), QStringLiteral("klok"),
                                     QStringLiteral("-u"), QStringLiteral("normal"),
                                     title, body});
}

QSettings Backend::makeSettings() const {
    return m_settingsFile.isEmpty()
        ? QSettings(QStringLiteral("omarchy"), QStringLiteral("klok"))
        : QSettings(m_settingsFile, QSettings::IniFormat);
}

void Backend::loadSettings() {
    QSettings settings = makeSettings();
    m_darkMode = settings.value(QStringLiteral("darkMode"), true).toBool();
    m_scaleFactor = clampScale(settings.value(QStringLiteral("scaleFactor"), 1.0).toDouble());
    m_timerConfiguredSeconds = std::clamp(settings.value(QStringLiteral("timerConfiguredSeconds"), 300).toInt(),
                                          1, kMaxTimerSeconds);
    m_timerRemainingSeconds = m_timerConfiguredSeconds;
    m_timerRemainingMs = static_cast<qint64>(m_timerConfiguredSeconds) * 1000;

    m_alarmModel.loadFromJson(settings.value(QStringLiteral("alarmsJson")).toByteArray());

    const QDateTime savedSnooze = QDateTime::fromString(
        settings.value(QStringLiteral("snoozeTarget")).toString(), Qt::ISODate);
    const QDateTime now = m_clock.now();
    if (savedSnooze.isValid() && savedSnooze > now.addSecs(-kMissedAlarmGraceSeconds)) {
        m_snoozeTarget = savedSnooze;
        m_snoozeLabel = settings.value(QStringLiteral("snoozeLabel")).toString();
    } else if (savedSnooze.isValid()) {
        settings.remove(QStringLiteral("snoozeTarget"));
        settings.remove(QStringLiteral("snoozeLabel"));
    }
}

void Backend::scheduleSaveSettings() {
    m_settingsDirty = true;
    m_saveSettingsTimer.start();
}

void Backend::saveSettingsNow() {
    m_saveSettingsTimer.stop();
    m_settingsDirty = false;
    QSettings settings = makeSettings();
    settings.setValue(QStringLiteral("darkMode"), m_darkMode);
    settings.setValue(QStringLiteral("scaleFactor"), m_scaleFactor);
    settings.setValue(QStringLiteral("timerConfiguredSeconds"), m_timerConfiguredSeconds);
    settings.sync();
}

void Backend::saveAlarms() const {
    QSettings settings = makeSettings();
    settings.setValue(QStringLiteral("alarmsJson"), m_alarmModel.toJson());
    settings.sync();
}

void Backend::saveSnooze() const {
    QSettings settings = makeSettings();
    if (m_snoozeTarget.isValid()) {
        settings.setValue(QStringLiteral("snoozeTarget"), m_snoozeTarget.toString(Qt::ISODate));
        settings.setValue(QStringLiteral("snoozeLabel"), m_snoozeLabel);
    } else {
        settings.remove(QStringLiteral("snoozeTarget"));
        settings.remove(QStringLiteral("snoozeLabel"));
    }
    settings.sync();
}
