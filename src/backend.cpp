#include "backend.h"

#include <QFontDatabase>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QProcess>
#include <QSettings>
#include <QSoundEffect>
#include <QStandardPaths>
#include <QUrl>
#include <QUuid>
#include <algorithm>
#include <cmath>

namespace {

constexpr double kMinScale = 0.60;
constexpr double kMaxScale = 1.25;
constexpr double kScaleStep = 0.05;
constexpr int kMaxTimerSeconds = 99 * 3600 + 59 * 60 + 59;

double clampScale(double value) {
    const double clamped = std::clamp(value, kMinScale, kMaxScale);
    return std::round(clamped * 100.0) / 100.0;
}

QString pad2(int value) {
    return QStringLiteral("%1").arg(value, 2, 10, QChar('0'));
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

} // namespace

Backend::Backend(const QString &settingsFile, QObject *parent)
    : QObject(parent),
      m_settingsFile(settingsFile),
      m_clockFontFamily(resolveClockFont()) {
    loadSettings();

    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &Backend::tick);
    tick();
}

Backend::~Backend() {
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
    const int elapsed = std::clamp(m_timerConfiguredSeconds - m_timerRemainingSeconds, 0, m_timerConfiguredSeconds);
    return static_cast<double>(elapsed) / static_cast<double>(m_timerConfiguredSeconds);
}

QVariantList Backend::alarms() const {
    QVariantList list;
    list.reserve(m_alarms.size());
    for (const auto &a : m_alarms) {
        QVariantMap map;
        map.insert("id", a.id);
        map.insert("hour", a.hour);
        map.insert("minute", a.minute);
        map.insert("timeText", pad2(a.hour) + ":" + pad2(a.minute));
        map.insert("label", a.label);
        map.insert("daysMask", a.daysMask);
        map.insert("enabled", a.enabled);
        list.append(map);
    }
    return list;
}

int Backend::activeAlarmCount() const {
    int count = 0;
    for (const auto &a : m_alarms) {
        if (a.enabled)
            ++count;
    }
    return count;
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
    saveSettings();
    emit preferencesChanged();
}

void Backend::zoomIn() {
    const double next = clampScale(m_scaleFactor + kScaleStep);
    if (qFuzzyCompare(next, m_scaleFactor))
        return;
    m_scaleFactor = next;
    saveSettings();
    emit preferencesChanged();
}

void Backend::zoomOut() {
    const double next = clampScale(m_scaleFactor - kScaleStep);
    if (qFuzzyCompare(next, m_scaleFactor))
        return;
    m_scaleFactor = next;
    saveSettings();
    emit preferencesChanged();
}

void Backend::resetZoom() {
    if (qFuzzyCompare(m_scaleFactor, 1.0))
        return;
    m_scaleFactor = 1.0;
    saveSettings();
    emit preferencesChanged();
}

QString Backend::formatShortDate(const QString &language) const {
    const QDate d = m_currentTime.date();
    if (!d.isValid())
        return {};
    if (language.startsWith("pt")) {
        const QLocale pt(QLocale::Portuguese, QLocale::Brazil);
        QString month = pt.toString(d, "MMM");
        month.remove('.');
        return QStringLiteral("%1 %2").arg(d.day()).arg(month.toLower());
    }
    const QLocale en(QLocale::English, QLocale::UnitedStates);
    return en.toString(d, "MMM d");
}

QString Backend::formatWeekday(const QString &language) const {
    const QDate d = m_currentTime.date();
    if (!d.isValid())
        return {};
    const QLocale locale = language.startsWith("pt")
        ? QLocale(QLocale::Portuguese, QLocale::Brazil)
        : QLocale(QLocale::English, QLocale::UnitedStates);
    return capitalizeFirst(locale.toString(d, "dddd"));
}

void Backend::setTimerPreset(int totalSeconds) {
    const int clamped = std::clamp(totalSeconds, 1, kMaxTimerSeconds);
    m_timerRunning = false;
    m_timerConfiguredSeconds = clamped;
    m_timerRemainingSeconds = clamped;
    saveSettings();
    emit timerChanged();
}

void Backend::adjustTimerPart(int part, int delta) {
    if (m_timerRunning)
        return;
    int h = m_timerConfiguredSeconds / 3600;
    int m = (m_timerConfiguredSeconds % 3600) / 60;
    int s = m_timerConfiguredSeconds % 60;

    if (part == 0)
        h = (h + delta + 100) % 100;
    else if (part == 1)
        m = (m + delta + 60) % 60;
    else if (part == 2)
        s = (s + delta + 60) % 60;

    int next = h * 3600 + m * 60 + s;
    if (next <= 0)
        next = 1;
    m_timerConfiguredSeconds = std::clamp(next, 1, kMaxTimerSeconds);
    m_timerRemainingSeconds = m_timerConfiguredSeconds;
    saveSettings();
    emit timerChanged();
}

void Backend::startPauseTimer() {
    if (m_timerRunning) {
        m_timerRunning = false;
        emit timerChanged();
        return;
    }
    if (m_timerRemainingSeconds <= 0)
        m_timerRemainingSeconds = m_timerConfiguredSeconds;
    if (m_timerRemainingSeconds <= 0)
        return;
    m_timerRunning = true;
    emit timerChanged();
}

void Backend::resetTimer() {
    m_timerRunning = false;
    m_timerRemainingSeconds = m_timerConfiguredSeconds;
    emit timerChanged();
}

void Backend::addAlarm(int hour, int minute, const QString &label, int daysMask) {
    AlarmEntry entry;
    entry.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    entry.hour = std::clamp(hour, 0, 23);
    entry.minute = std::clamp(minute, 0, 59);
    entry.label = label.trimmed();
    entry.daysMask = daysMask & 0x7F;
    entry.enabled = true;

    m_alarms.append(entry);
    std::sort(m_alarms.begin(), m_alarms.end(), [](const AlarmEntry &a, const AlarmEntry &b) {
        return a.hour != b.hour ? a.hour < b.hour : a.minute < b.minute;
    });
    saveAlarms();
    emit alarmsChanged();
}

void Backend::toggleAlarm(const QString &id) {
    for (auto &a : m_alarms) {
        if (a.id == id) {
            a.enabled = !a.enabled;
            saveAlarms();
            emit alarmsChanged();
            return;
        }
    }
}

void Backend::deleteAlarm(const QString &id) {
    const auto before = m_alarms.size();
    m_alarms.erase(std::remove_if(m_alarms.begin(), m_alarms.end(),
                                  [&](const AlarmEntry &a) { return a.id == id; }),
                   m_alarms.end());
    if (m_alarms.size() != before) {
        saveAlarms();
        emit alarmsChanged();
    }
}

void Backend::cancelSnooze() {
    if (!m_snoozeTarget.isValid())
        return;
    m_snoozeTarget = {};
    m_snoozeLabel.clear();
    emit alertChanged();
}

void Backend::dismissAlert() {
    stopAlertSound();
    if (!m_alertActive)
        return;
    m_alertActive = false;
    m_alertKind.clear();
    m_alertLabel.clear();
    m_alertTimeText.clear();
    emit alertChanged();
}

void Backend::snoozeAlert(int minutes) {
    const int mins = std::clamp(minutes, 1, 60);
    const QDateTime base = m_frozen ? m_currentTime : QDateTime::currentDateTime();
    m_snoozeTarget = base.addSecs(mins * 60);
    m_snoozeLabel = m_alertLabel;
    stopAlertSound();
    m_alertActive = false;
    m_alertKind.clear();
    m_alertLabel.clear();
    m_alertTimeText.clear();
    emit alertChanged();
}

void Backend::setTimeForTesting(const QDateTime &dateTime) {
    m_frozen = true;
    m_timer.stop();
    applyTime(dateTime);
    checkAlarms(dateTime);
}

void Backend::advanceTimerSecondsForTesting(int seconds) {
    if (!m_timerRunning || seconds <= 0)
        return;
    m_timerRemainingSeconds = std::max(0, m_timerRemainingSeconds - seconds);
    if (m_timerRemainingSeconds == 0) {
        m_timerRunning = false;
        emit timerChanged();
        fireAlert("timer", tr("Timer finished"), pad2(m_timerConfiguredSeconds / 3600) + ":" +
                                                     pad2((m_timerConfiguredSeconds % 3600) / 60) + ":" +
                                                     pad2(m_timerConfiguredSeconds % 60));
        return;
    }
    emit timerChanged();
}

void Backend::triggerAlertForTesting(const QString &kind, const QString &label, const QString &timeText) {
    fireAlert(kind, label, timeText);
}

void Backend::tick() {
    if (m_frozen)
        return;
    const QDateTime now = QDateTime::currentDateTime();
    applyTime(now);

    if (m_timerRunning) {
        if (m_timerRemainingSeconds > 0)
            --m_timerRemainingSeconds;
        if (m_timerRemainingSeconds == 0) {
            m_timerRunning = false;
            emit timerChanged();
            fireAlert("timer", tr("Timer finished"),
                      pad2(m_timerConfiguredSeconds / 3600) + ":" +
                          pad2((m_timerConfiguredSeconds % 3600) / 60) + ":" +
                          pad2(m_timerConfiguredSeconds % 60));
        } else {
            emit timerChanged();
        }
    }

    checkAlarms(now);

    // Align each wake-up to the next whole second so flips happen right on the
    // mark without polling multiple times per second.
    const int remainingMs = 1000 - now.time().msec() + 12;
    m_timer.start(std::clamp(remainingMs, 25, 1050));
}

void Backend::applyTime(const QDateTime &dateTime) {
    const QTime t = dateTime.time();
    const QString hours = pad2(t.hour());
    const QString minutes = pad2(t.minute());
    const QString seconds = pad2(t.second());
    const bool dateChanged = m_currentTime.date() != dateTime.date();

    m_currentTime = dateTime;
    if (hours != m_hours || minutes != m_minutes || seconds != m_seconds || dateChanged) {
        m_hours = hours;
        m_minutes = minutes;
        m_seconds = seconds;
        emit timeChanged();
    }
}

void Backend::checkAlarms(const QDateTime &dateTime) {
    // Check pending snooze first.
    if (m_snoozeTarget.isValid() && dateTime >= m_snoozeTarget) {
        const QString label = m_snoozeLabel;
        const QString timeStr = m_snoozeTarget.toString("HH:mm");
        m_snoozeTarget = {};
        m_snoozeLabel.clear();
        fireAlert("alarm", label.isEmpty() ? tr("Alarm") : label, timeStr);
        return;
    }

    const QString minuteKey = dateTime.toString("yyyy-MM-dd HH:mm");
    if (minuteKey == m_lastAlarmMinuteKey)
        return;

    const int h = dateTime.time().hour();
    const int m = dateTime.time().minute();
    const int todayBit = 1 << weekdayBit(dateTime.date().dayOfWeek());

    bool changed = false;
    QString firedLabel;
    bool fired = false;

    for (auto &a : m_alarms) {
        if (!a.enabled || a.hour != h || a.minute != m)
            continue;
        if (a.daysMask != 0 && (a.daysMask & todayBit) == 0)
            continue;
        fired = true;
        if (firedLabel.isEmpty())
            firedLabel = a.label;
        if (a.daysMask == 0) {
            // One-time alarms switch themselves off once they have rung.
            a.enabled = false;
            changed = true;
        }
    }

    if (fired) {
        m_lastAlarmMinuteKey = minuteKey;
        if (changed) {
            saveAlarms();
            emit alarmsChanged();
        }
        fireAlert("alarm", firedLabel.isEmpty() ? tr("Alarm") : firedLabel, pad2(h) + ":" + pad2(m));
    }
}

void Backend::fireAlert(const QString &kind, const QString &label, const QString &timeText) {
    m_alertActive = true;
    m_alertKind = kind;
    m_alertLabel = label;
    m_alertTimeText = timeText;
    emit alertChanged();

    startAlertSound();
    const QString notifTitle = kind == "timer" ? tr("Timer finished") : tr("Alarm");
    const QString notifBody = label.isEmpty() ? timeText : QStringLiteral("%1 — %2").arg(timeText, label);
    sendDesktopNotification(notifTitle, notifBody);
}

void Backend::startAlertSound() {
    if (m_silentForTesting)
        return;
    if (!m_sound) {
        m_sound = std::make_unique<QSoundEffect>();
        m_sound->setSource(QUrl("qrc:/sounds/chime.wav"));
        m_sound->setLoopCount(QSoundEffect::Infinite);
        m_sound->setVolume(0.75);
    }
    m_sound->play();
}

void Backend::stopAlertSound() {
    if (m_sound)
        m_sound->stop();
}

void Backend::sendDesktopNotification(const QString &title, const QString &body) const {
    if (m_silentForTesting)
        return;
    const QString notify = QStandardPaths::findExecutable("notify-send");
    if (notify.isEmpty())
        return;
    QProcess::startDetached(notify, {"-a", "Klok", "-i", "klok", "-u", "normal", title, body});
}

void Backend::loadSettings() {
    QSettings settings = m_settingsFile.isEmpty()
        ? QSettings("omarchy", "klok")
        : QSettings(m_settingsFile, QSettings::IniFormat);
    m_darkMode = settings.value("darkMode", true).toBool();
    m_scaleFactor = clampScale(settings.value("scaleFactor", 1.0).toDouble());
    m_timerConfiguredSeconds = std::clamp(settings.value("timerConfiguredSeconds", 300).toInt(), 1, kMaxTimerSeconds);
    m_timerRemainingSeconds = m_timerConfiguredSeconds;

    m_alarms.clear();
    const QByteArray raw = settings.value("alarmsJson").toByteArray();
    if (!raw.isEmpty()) {
        const QJsonArray arr = QJsonDocument::fromJson(raw).array();
        for (const auto &v : arr) {
            const QJsonObject obj = v.toObject();
            AlarmEntry a;
            a.id = obj.value("id").toString();
            if (a.id.isEmpty())
                a.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            a.hour = std::clamp(obj.value("hour").toInt(7), 0, 23);
            a.minute = std::clamp(obj.value("minute").toInt(0), 0, 59);
            a.label = obj.value("label").toString();
            a.daysMask = obj.value("daysMask").toInt(0) & 0x7F;
            a.enabled = obj.value("enabled").toBool(true);
            m_alarms.append(a);
        }
    }
}

void Backend::saveSettings() const {
    QSettings settings = m_settingsFile.isEmpty()
        ? QSettings("omarchy", "klok")
        : QSettings(m_settingsFile, QSettings::IniFormat);
    settings.setValue("darkMode", m_darkMode);
    settings.setValue("scaleFactor", m_scaleFactor);
    settings.setValue("timerConfiguredSeconds", m_timerConfiguredSeconds);
    settings.sync();
}

void Backend::saveAlarms() const {
    QJsonArray arr;
    for (const auto &a : m_alarms) {
        QJsonObject obj;
        obj.insert("id", a.id);
        obj.insert("hour", a.hour);
        obj.insert("minute", a.minute);
        obj.insert("label", a.label);
        obj.insert("daysMask", a.daysMask);
        obj.insert("enabled", a.enabled);
        arr.append(obj);
    }
    QSettings settings = m_settingsFile.isEmpty()
        ? QSettings("omarchy", "klok")
        : QSettings(m_settingsFile, QSettings::IniFormat);
    settings.setValue("alarmsJson", QJsonDocument(arr).toJson(QJsonDocument::Compact));
    settings.sync();
}
