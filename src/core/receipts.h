#pragma once

#include <QDateTime>
#include <QList>
#include <QString>

#include <optional>

namespace vibe {

// Install receipt (protocol.md section 7). Receipts are the only source of installed version.
struct Receipt {
    QString productId;
    QString version;
    QString channel;
    QString platform;
    QString sha256;
    QDateTime installedAt;
};

class ReceiptStore {
public:
    explicit ReceiptStore(const QString &directory);

    bool save(const Receipt &receipt, QString *error = nullptr) const;
    std::optional<Receipt> load(const QString &productId) const;
    bool remove(const QString &productId) const;
    QList<Receipt> loadAll() const;

private:
    QString pathFor(const QString &productId) const;

    QString m_directory;
};

}  // namespace vibe
