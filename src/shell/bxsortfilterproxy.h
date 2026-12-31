#pragma once

// BytwX::SortFilterProxyModel — the subset of the third-party
// SortFilterProxyModel API the shell QML uses (verified call sites:
// Shell.qml launcher grid, OverviewPanel.qml window grid — both filter a
// single text role with wildcard syntax). Qt Quick ships no QML-usable
// filter proxy; this stands in without adding a dependency.

#include <QHash>
#include <QRegularExpression>
#include <QSortFilterProxyModel>

namespace BytwX {

class SortFilterProxyModel : public QSortFilterProxyModel {
    Q_OBJECT
    Q_PROPERTY(QString filterRoleName READ filterRoleName WRITE setFilterRoleName
                   NOTIFY filterRoleNameChanged)
    Q_PROPERTY(QString filterString READ filterString WRITE setFilterString
                   NOTIFY filterStringChanged)
    Q_PROPERTY(FilterSyntax filterSyntax READ filterSyntax WRITE setFilterSyntax
                   NOTIFY filterSyntaxChanged)
    Q_PROPERTY(Qt::CaseSensitivity filterCaseSensitivity READ filterCaseSensitivity
                   WRITE setFilterCaseSensitivity NOTIFY filterCaseSensitivityChanged)

public:
    enum FilterSyntax { FixedString, RegularExpression, Wildcard };
    Q_ENUM(FilterSyntax)

    explicit SortFilterProxyModel(QObject* parent = nullptr)
        : QSortFilterProxyModel(parent) {}

    [[nodiscard]] const QString& filterRoleName() const { return m_roleName; }
    void setFilterRoleName(const QString& name) {
        if (m_roleName == name) return;
        m_roleName = name;
        invalidateFilter();
        emit filterRoleNameChanged();
    }

    [[nodiscard]] const QString& filterString() const { return m_filter; }
    void setFilterString(const QString& filter) {
        if (m_filter == filter) return;
        m_filter = filter;
        invalidateFilter();
        emit filterStringChanged();
    }

    [[nodiscard]] FilterSyntax filterSyntax() const { return m_syntax; }
    void setFilterSyntax(FilterSyntax syntax) {
        if (m_syntax == syntax) return;
        m_syntax = syntax;
        invalidateFilter();
        emit filterSyntaxChanged();
    }

    [[nodiscard]] Qt::CaseSensitivity filterCaseSensitivity() const { return m_case; }
    void setFilterCaseSensitivity(Qt::CaseSensitivity cs) {
        if (m_case == cs) return;
        m_case = cs;
        invalidateFilter();
        emit filterCaseSensitivityChanged();
    }

signals:
    void filterRoleNameChanged();
    void filterStringChanged();
    void filterSyntaxChanged();
    void filterCaseSensitivityChanged();

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow,
                                        const QModelIndex& sourceParent) const override {
        if (m_roleName.isEmpty() || m_filter.isEmpty()) return true;
        const QAbstractItemModel* src = sourceModel();
        if (!src) return true;
        // Resolve the role NAME against the source model's roleNames.
        int role = -1;
        const QHash<int, QByteArray> roles = src->roleNames();
        for (auto it = roles.constBegin(); it != roles.constEnd(); ++it) {
            if (QLatin1String(roles.value(it.key())) == m_roleName) {
                role = it.key();
                break;
            }
        }
        if (role < 0) return true; // unknown role — fail open (show all)
        const QString text = src->index(sourceRow, 0, sourceParent).data(role).toString();
        switch (m_syntax) {
        case FixedString:
            return text.compare(m_filter, m_case) == 0;
        case RegularExpression: {
            QRegularExpression re(m_filter,
                m_case == Qt::CaseInsensitive
                    ? QRegularExpression::CaseInsensitiveOption
                    : QRegularExpression::NoPatternOption);
            if (!re.isValid()) return true;
            return re.match(text).hasMatch();
        }
        case Wildcard: {
            QRegularExpression re(
                QRegularExpression::wildcardToRegularExpression(m_filter),
                m_case == Qt::CaseInsensitive
                    ? QRegularExpression::CaseInsensitiveOption
                    : QRegularExpression::NoPatternOption);
            return re.match(text).hasMatch();
        }
        }
        return true;
    }

private:
    QString m_roleName;
    QString m_filter;
    FilterSyntax m_syntax = FixedString;
    Qt::CaseSensitivity m_case = Qt::CaseInsensitive;
};

} // namespace BytwX
