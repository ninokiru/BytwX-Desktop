#include "bxcalendar.h"

#include <QFile>
#include <QUrl>

namespace BytwX {

CalendarSource::CalendarSource(QObject* parent)
    : QObject(parent) {}

void CalendarSource::setIcsPath(const QString& path) {
    const QString clean = path.startsWith(QStringLiteral("file://"))
        ? QUrl(path).toLocalFile()
        : path;
    if (clean == m_path) {
        return;
    }
    m_path = clean;
    emit icsPathChanged();
    reload();
}

void CalendarSource::reload() {
    m_events.clear();
    m_loaded = false;
    if (!m_path.isEmpty()) {
        QFile file(m_path);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            m_events = parseIcs(QString::fromUtf8(file.readAll()));
            m_loaded = true;
        }
    }
    emit loadedChanged();
}

// Minimal, strict ICS subset: BEGIN:VEVENT … DTSTART[:;...]…  SUMMARY:…
// Handles folded lines (continuation lines start with space/tab).
QVector<CalendarEvent> CalendarSource::parseIcs(const QString& content) {
    QVector<CalendarEvent> events;

    // Unfold per RFC 5545.
    QString unfolded;
    const QStringList lines = content.split(QLatin1Char('\n'));
    for (const QString& raw : lines) {
        QString line = raw;
        line.remove(QLatin1Char('\r'));
        if (line.startsWith(QLatin1Char(' ')) || line.startsWith(QLatin1Char('\t'))) {
            unfolded += line.mid(1);
        } else {
            if (!unfolded.isEmpty()) {
                unfolded += QLatin1Char('\n');
            }
            unfolded += line;
        }
    }

    bool inEvent = false;
    CalendarEvent current;
    for (const QString& line : unfolded.split(QLatin1Char('\n'))) {
        if (line == QLatin1String("BEGIN:VEVENT")) {
            inEvent = true;
            current = CalendarEvent{};
            continue;
        }
        if (line == QLatin1String("END:VEVENT")) {
            if (inEvent && !current.date.isEmpty() && !current.summary.isEmpty()) {
                events.append(current);
            }
            inEvent = false;
            continue;
        }
        if (!inEvent || !line.contains(QLatin1Char(':'))) {
            continue;
        }
        const QString key = line.section(QLatin1Char(':'), 0, 0);
        const QString value = line.section(QLatin1Char(':'), 1);
        if (key.startsWith(QLatin1String("DTSTART"))) {
            // Forms: 20250107 / 20250107T090000 / 20250107T090000Z
            QString digits;
            for (const QChar& ch : value) {
                if (ch.isDigit()) digits += ch;
                if (digits.size() == 8) break;
            }
            if (digits.size() == 8) {
                current.date = digits.mid(0, 4) + QLatin1Char('-') + digits.mid(4, 2)
                             + QLatin1Char('-') + digits.mid(6, 2);
            }
        } else if (key == QLatin1String("SUMMARY")) {
            current.summary = value;
        }
    }
    return events;
}

QVariantList CalendarSource::eventsFor(int year, int month) const {
    const QString prefix = QStringLiteral("%1-%2")
        .arg(year, 4, 10, QLatin1Char('0'))
        .arg(month, 2, 10, QLatin1Char('0'));
    QVariantList out;
    for (const CalendarEvent& e : m_events) {
        if (e.date.startsWith(prefix)) {
            out.append(QVariantMap{{"date", e.date}, {"summary", e.summary}});
        }
    }
    return out;
}

} // namespace BytwX
