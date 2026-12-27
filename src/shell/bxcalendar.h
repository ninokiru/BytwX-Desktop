#pragma once

// BytwX::CalendarSource (M3.3/M1.2 §3) — local ICS calendar file support.
// Parses VEVENT blocks (DTSTART date or datetime, SUMMARY) from a user-chosen
// .ics file. No account coupling; no invented events.

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVector>

namespace BytwX {

struct CalendarEvent {
    Q_GADGET
    Q_PROPERTY(QString date MEMBER date)   // "yyyy-MM-dd"
    Q_PROPERTY(QString summary MEMBER summary)
public:
    QString date;
    QString summary;
    bool operator==(const CalendarEvent& o) const { return date == o.date && summary == o.summary; }
};

class CalendarSource : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString icsPath READ icsPath WRITE setIcsPath NOTIFY icsPathChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY loadedChanged)

public:
    explicit CalendarSource(QObject* parent = nullptr);

    [[nodiscard]] QString icsPath() const { return m_path; }
    void setIcsPath(const QString& path);
    [[nodiscard]] bool loaded() const { return m_loaded; }

    Q_INVOKABLE QVariantList eventsFor(int year, int month) const; // month 1-12
    Q_INVOKABLE void reload();

    // Exposed for tests and QML diagnostics.
    static QVector<CalendarEvent> parseIcs(const QString& content);

signals:
    void icsPathChanged();
    void loadedChanged();

private:
    QString m_path;
    bool m_loaded = false;
    QVector<CalendarEvent> m_events;
};

} // namespace BytwX
