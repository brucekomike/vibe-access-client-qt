#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

#include <optional>

namespace vibe {

struct ArtifactInfo {
    QString key;
    QString downloadUrl;
    qint64 size = 0;
    QString sha256;
    QString kind;
    QString installType;
    QString installName;
    QString productCode;
    QStringList installArgs;
};

struct ChannelInfo {
    QString version;
    QString notes;
    QDateTime releasedAt;
    QMap<QString, ArtifactInfo> artifacts;
};

struct ProductInfo {
    QString id;
    QString name;
    QString description;
    QMap<QString, ChannelInfo> channels;
};

// Signed catalog (protocol.md section 2). Parse only after the signature is verified.
struct CatalogDoc {
    QString vendorName;
    QDateTime generatedAt;
    QList<ProductInfo> products;

    const ProductInfo *findProduct(const QString &id) const;
};

std::optional<CatalogDoc> parseCatalog(const QByteArray &json, QString *error = nullptr);

}  // namespace vibe
