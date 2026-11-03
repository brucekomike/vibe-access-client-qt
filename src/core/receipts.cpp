#include "receipts.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace vibe {

namespace {

bool isSafeProductId(const QString &id)
{
    static const QRegularExpression pattern(QStringLiteral(R"(^[A-Za-z0-9][A-Za-z0-9._-]{0,127}$)"));
    return pattern.match(id).hasMatch() && !id.contains(QStringLiteral(".."));
}

}  // namespace

ReceiptStore::ReceiptStore(const QString &directory)
    : m_directory(directory)
{
}

QString ReceiptStore::pathFor(const QString &productId) const
{
    return QDir(m_directory).filePath(productId + QStringLiteral(".json"));
}

bool ReceiptStore::save(const Receipt &receipt, QString *error) const
{
    if (!isSafeProductId(receipt.productId)) {
        if (error) {
            *error = QStringLiteral("invalid product id");
        }
        return false;
    }
    if (!QDir().mkpath(m_directory)) {
        if (error) {
            *error = QStringLiteral("cannot create receipt directory");
        }
        return false;
    }

    QJsonObject object;
    object.insert(QStringLiteral("productId"), receipt.productId);
    object.insert(QStringLiteral("version"), receipt.version);
    object.insert(QStringLiteral("channel"), receipt.channel);
    object.insert(QStringLiteral("platform"), receipt.platform);
    object.insert(QStringLiteral("sha256"), receipt.sha256);
    object.insert(QStringLiteral("installedAt"), receipt.installedAt.toUTC().toString(Qt::ISODate));

    QFile file(pathFor(receipt.productId));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) {
            *error = QStringLiteral("cannot write receipt");
        }
        return false;
    }
    file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
    return true;
}

std::optional<Receipt> ReceiptStore::load(const QString &productId) const
{
    if (!isSafeProductId(productId)) {
        return std::nullopt;
    }
    QFile file(pathFor(productId));
    if (!file.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }
    const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();

    Receipt receipt;
    receipt.productId = object.value(QLatin1StringView("productId")).toString();
    receipt.version = object.value(QLatin1StringView("version")).toString();
    receipt.channel = object.value(QLatin1StringView("channel")).toString();
    receipt.platform = object.value(QLatin1StringView("platform")).toString();
    receipt.sha256 = object.value(QLatin1StringView("sha256")).toString();
    receipt.installedAt = QDateTime::fromString(object.value(QLatin1StringView("installedAt")).toString(), Qt::ISODate);
    if (receipt.productId != productId || receipt.version.isEmpty()) {
        return std::nullopt;
    }
    return receipt;
}

bool ReceiptStore::remove(const QString &productId) const
{
    if (!isSafeProductId(productId)) {
        return false;
    }
    return QFile::remove(pathFor(productId));
}

QList<Receipt> ReceiptStore::loadAll() const
{
    QList<Receipt> receipts;
    const QStringList files = QDir(m_directory).entryList({QStringLiteral("*.json")}, QDir::Files);
    for (const QString &file : files) {
        const QString id = QFileInfo(file).completeBaseName();
        if (auto receipt = load(id)) {
            receipts.append(*receipt);
        }
    }
    return receipts;
}

}  // namespace vibe
