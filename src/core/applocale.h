#pragma once

#include <QHash>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace vibe {

// Lightweight live EN / zh-CN localization helper (no LC_* / LANG env dependency).
class AppLocale : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(bool isChinese READ isChinese NOTIFY languageChanged)
    Q_PROPERTY(QVariantMap strings READ strings NOTIFY languageChanged)

public:
    explicit AppLocale(QSettings *settings = nullptr, QObject *parent = nullptr);

    QString language() const { return m_language; }
    bool isChinese() const { return m_language == QLatin1StringView("zh-CN"); }
    QVariantMap strings() const;

    Q_INVOKABLE void setLanguage(const QString &language);
    Q_INVOKABLE void toggle();
    Q_INVOKABLE QString t(const QString &key) const;
    QString format(const QString &key, const QStringList &args) const;

    static QString normalizeLanguage(const QString &language);
    static QStringList allKeys();
    static QHash<QString, QString> tableFor(const QString &language);

signals:
    void languageChanged();

private:
    QSettings *m_settings = nullptr;
    QString m_language = QStringLiteral("en");
};

}  // namespace vibe
