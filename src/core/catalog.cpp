#include "catalog.h"

#include "semver.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace vibe {

namespace {

QString stringValue(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1StringView(key)).toString();
}

ArtifactInfo parseArtifact(const QJsonObject &object, bool *valid)
{
    ArtifactInfo artifact;
    artifact.key = stringValue(object, "key");
    artifact.size = static_cast<qint64>(object.value(QLatin1StringView("size")).toDouble());
    artifact.sha256 = stringValue(object, "sha256");
    artifact.kind = stringValue(object, "kind");

    const QJsonObject install = object.value(QLatin1StringView("install")).toObject();
    artifact.installType = stringValue(install, "type");
    artifact.installName = stringValue(install, "name");
    artifact.productCode = stringValue(install, "productCode");
    const QJsonArray installArgs = install.value(QLatin1StringView("args")).toArray();
    for (const QJsonValue &argVal : installArgs) {
        if (argVal.isString()) {
            artifact.installArgs.append(argVal.toString());
        }
    }

    const QJsonArray sources = object.value(QLatin1StringView("sources")).toArray();
    for (const QJsonValue &srcVal : sources) {
        const QJsonObject src = srcVal.toObject();
        const QString srcKind = stringValue(src, "kind");
        if (srcKind == QLatin1StringView("git_release")) {
            const QString repo = stringValue(src, "repo");
            const QString tag = stringValue(src, "tag");
            const QString asset = stringValue(src, "asset");
            if (!repo.isEmpty() && !tag.isEmpty() && !asset.isEmpty()) {
                artifact.downloadUrl = QStringLiteral("https://github.com/%1/releases/download/%2/%3")
                                           .arg(repo, tag, asset);
                break;
            }
        } else if (srcKind == QLatin1StringView("direct")) {
            const QString url = stringValue(src, "url");
            if (!url.isEmpty()) {
                artifact.downloadUrl = url;
                break;
            }
        }
    }

    static const QRegularExpression sha256Pattern(QStringLiteral(R"(^[0-9a-f]{64}$)"));
    const bool hasLocation = !artifact.key.isEmpty() || !artifact.downloadUrl.isEmpty();
    *valid = hasLocation && artifact.size > 0 && sha256Pattern.match(artifact.sha256).hasMatch()
        && !artifact.kind.isEmpty() && !artifact.installType.isEmpty();
    return artifact;
}

ChannelInfo parseChannel(const QJsonObject &object, bool *valid)
{
    ChannelInfo channel;
    channel.version = stringValue(object, "version");
    channel.notes = stringValue(object, "notes");
    channel.releasedAt = QDateTime::fromString(stringValue(object, "releasedAt"), Qt::ISODate);

    const QJsonObject artifacts = object.value(QLatin1StringView("artifacts")).toObject();
    for (auto it = artifacts.constBegin(); it != artifacts.constEnd(); ++it) {
        bool artifactValid = false;
        const ArtifactInfo artifact = parseArtifact(it.value().toObject(), &artifactValid);
        if (artifactValid) {
            channel.artifacts.insert(it.key(), artifact);
        }
    }

    *valid = parseSemVer(channel.version).has_value();
    return channel;
}

}  // namespace

const ProductInfo *CatalogDoc::findProduct(const QString &id) const
{
    for (const ProductInfo &product : products) {
        if (product.id == id) {
            return &product;
        }
    }
    return nullptr;
}

std::optional<CatalogDoc> parseCatalog(const QByteArray &json, QString *error)
{
    QByteArray payload = json;
    if (payload.startsWith("\xEF\xBB\xBF")) {
        payload.remove(0, 3);
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error) {
            *error = QStringLiteral("catalog is not a JSON object");
        }
        return std::nullopt;
    }

    const QJsonObject root = doc.object();
    // Clients MUST refuse a schema version they do not know.
    if (root.value(QLatin1StringView("schemaVersion")).toInt() != 1) {
        if (error) {
            *error = QStringLiteral("unsupported catalog schemaVersion");
        }
        return std::nullopt;
    }

    CatalogDoc catalog;
    catalog.vendorName = stringValue(root.value(QLatin1StringView("vendor")).toObject(), "name");
    catalog.generatedAt = QDateTime::fromString(stringValue(root, "generatedAt"), Qt::ISODate);

    const QJsonArray products = root.value(QLatin1StringView("products")).toArray();
    for (const QJsonValue &value : products) {
        const QJsonObject object = value.toObject();
        ProductInfo product;
        product.id = stringValue(object, "id");
        product.name = stringValue(object, "name");
        product.description = stringValue(object, "description");
        if (product.id.isEmpty() || product.name.isEmpty()) {
            continue;
        }

        const QJsonObject channels = object.value(QLatin1StringView("channels")).toObject();
        for (auto it = channels.constBegin(); it != channels.constEnd(); ++it) {
            bool channelValid = false;
            const ChannelInfo channel = parseChannel(it.value().toObject(), &channelValid);
            if (channelValid) {
                product.channels.insert(it.key(), channel);
            }
        }
        catalog.products.append(product);
    }
    return catalog;
}

}  // namespace vibe
