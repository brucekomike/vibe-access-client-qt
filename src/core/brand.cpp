#include "brand.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrl>

namespace vibe {

namespace {

QString stringField(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1StringView(key)).toString().trimmed();
}

QString colorField(const QJsonObject &colors, const char *key, const QString &fallback)
{
    const QString value = stringField(colors, key);
    return isValidHexColor(value) ? value : fallback;
}

QString urlField(const QJsonObject &assets, const char *key)
{
    const QString value = stringField(assets, key);
    return isWebUrl(value) ? value : QString();
}

}  // namespace

bool isValidHexColor(const QString &value)
{
    static const QRegularExpression pattern(QStringLiteral(R"(^#[0-9A-Fa-f]{6}$)"));
    return pattern.match(value).hasMatch();
}

bool isWebUrl(const QString &value)
{
    const QUrl url(value);
    const QString scheme = url.scheme().toLower();
    return url.isValid() && (scheme == QLatin1StringView("https") || scheme == QLatin1StringView("http"))
        && !url.host().isEmpty();
}

BrandDocument BrandDocument::defaults()
{
    return BrandDocument();
}

std::optional<BrandDocument> BrandDocument::parse(const QByteArray &json, QString *error)
{
    QByteArray payload = json;
    if (payload.startsWith("\xEF\xBB\xBF")) {
        payload.remove(0, 3);
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error) {
            *error = QStringLiteral("brand document is not a JSON object");
        }
        return std::nullopt;
    }

    const QJsonObject root = doc.object();
    if (root.value(QLatin1StringView("schemaVersion")).toInt() != 1) {
        if (error) {
            *error = QStringLiteral("unsupported brand schemaVersion");
        }
        return std::nullopt;
    }

    const QJsonObject colorsObject = root.value(QLatin1StringView("colors")).toObject();
    const QString primary = stringField(colorsObject, "primary");
    if (!isValidHexColor(primary)) {
        if (error) {
            *error = QStringLiteral("brand colors.primary is missing or invalid");
        }
        return std::nullopt;
    }

    BrandDocument brand = defaults();
    if (const QString name = stringField(root, "name"); !name.isEmpty()) {
        brand.name = name;
    }
    if (const QString shortName = stringField(root, "shortName"); !shortName.isEmpty()) {
        brand.shortName = shortName;
    }
    brand.vendor = stringField(root, "vendor");
    brand.description = stringField(root, "description");
    brand.edition = stringField(root, "edition");
    if (root.contains(QLatin1StringView("requiresAuth"))) {
        brand.requiresAuth = root.value(QLatin1StringView("requiresAuth")).toBool(true);
    } else if (brand.edition == QLatin1StringView("hobbist")) {
        brand.requiresAuth = false;
    }

    brand.colors.primary = primary;
    brand.colors.accent = colorField(colorsObject, "accent", brand.colors.accent);
    brand.colors.background = colorField(colorsObject, "background", brand.colors.background);
    brand.colors.surface = colorField(colorsObject, "surface", brand.colors.surface);
    brand.colors.text = colorField(colorsObject, "text", brand.colors.text);
    brand.colors.textOnPrimary = colorField(colorsObject, "textOnPrimary", brand.colors.textOnPrimary);

    const QJsonObject assets = root.value(QLatin1StringView("assets")).toObject();
    brand.logoUrl = urlField(assets, "logo");
    brand.logoDarkUrl = urlField(assets, "logoDark");
    brand.iconUrl = urlField(assets, "icon");
    brand.iconDarkUrl = urlField(assets, "iconDark");

    const QJsonObject endpoints = root.value(QLatin1StringView("endpoints")).toObject();
    brand.accountUrl = urlField(endpoints, "account");
    brand.indexUrl = urlField(endpoints, "index");
    brand.storageUrl = urlField(endpoints, "storage");
    brand.bucket = stringField(endpoints, "bucket");
    brand.region = stringField(endpoints, "region");

    const QJsonObject oidc = root.value(QLatin1StringView("oidc")).toObject();
    brand.oidcIssuer = urlField(oidc, "issuer");
    brand.oidcClientId = stringField(oidc, "clientId");

    const QJsonObject support = root.value(QLatin1StringView("support")).toObject();
    brand.supportUrl = urlField(support, "url");
    brand.supportEmail = stringField(support, "email");

    const QJsonObject download = root.value(QLatin1StringView("download")).toObject();
    brand.defaultMirrorUrl = urlField(download, "mirrorUrl");

    return brand;
}

QVariantMap BrandDocument::toVariantMap() const
{
    QVariantMap map;
    map.insert(QStringLiteral("name"), name);
    map.insert(QStringLiteral("shortName"), shortName);
    map.insert(QStringLiteral("vendor"), vendor);
    map.insert(QStringLiteral("description"), description);
    map.insert(QStringLiteral("edition"), edition);
    map.insert(QStringLiteral("requiresAuth"), requiresAuth);
    map.insert(QStringLiteral("primary"), colors.primary);
    map.insert(QStringLiteral("accent"), colors.accent);
    map.insert(QStringLiteral("background"), colors.background);
    map.insert(QStringLiteral("surface"), colors.surface);
    map.insert(QStringLiteral("text"), colors.text);
    map.insert(QStringLiteral("textOnPrimary"), colors.textOnPrimary);
    map.insert(QStringLiteral("logo"), logoUrl);
    map.insert(QStringLiteral("logoDark"), logoDarkUrl);
    map.insert(QStringLiteral("icon"), iconUrl);
    map.insert(QStringLiteral("iconDark"), iconDarkUrl);
    map.insert(QStringLiteral("accountUrl"), accountUrl);
    map.insert(QStringLiteral("indexUrl"), indexUrl);
    map.insert(QStringLiteral("supportUrl"), supportUrl);
    map.insert(QStringLiteral("supportEmail"), supportEmail);
    map.insert(QStringLiteral("oidcEnabled"), !oidcIssuer.isEmpty() && !oidcClientId.isEmpty());
    map.insert(QStringLiteral("oidcIssuer"), oidcIssuer);
    map.insert(QStringLiteral("oidcClientId"), oidcClientId);
    map.insert(QStringLiteral("defaultMirrorUrl"), defaultMirrorUrl);
    return map;
}

}  // namespace vibe
