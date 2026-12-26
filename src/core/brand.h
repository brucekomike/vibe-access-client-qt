#pragma once

#include <QByteArray>
#include <QString>
#include <QVariantMap>

#include <optional>

namespace vibe {

struct BrandColors {
    QString primary = QStringLiteral("#0A84FF");
    QString accent = QStringLiteral("#FF9F0A");
    QString background = QStringLiteral("#FFFFFF");
    QString surface = QStringLiteral("#F5F5F7");
    QString text = QStringLiteral("#1D1D1F");
    QString textOnPrimary = QStringLiteral("#FFFFFF");
};

// Public branding document (protocol.md section 8). Contains no secrets.
struct BrandDocument {
    QString name = QStringLiteral("Vibe Access");
    QString shortName = QStringLiteral("Vibe");
    QString vendor;
    QString description;
    QString edition;
    bool requiresAuth = true;
    BrandColors colors;

    QString logoUrl;
    QString logoDarkUrl;
    QString iconUrl;
    QString iconDarkUrl;

    QString accountUrl;
    QString indexUrl;
    QString storageUrl;
    QString bucket;
    QString region;

    QString oidcIssuer;
    QString oidcClientId;

    QString supportUrl;
    QString supportEmail;

    QString defaultMirrorUrl;

    static BrandDocument defaults();
    static std::optional<BrandDocument> parse(const QByteArray &json, QString *error = nullptr);
    QVariantMap toVariantMap() const;
};

bool isValidHexColor(const QString &value);
bool isWebUrl(const QString &value);

}  // namespace vibe
