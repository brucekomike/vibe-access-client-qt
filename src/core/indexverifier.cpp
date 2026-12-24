#include "indexverifier.h"

#include <QRegularExpression>
#include <openssl/evp.h>

#ifndef VIBE_TRUSTED_PUBLIC_KEYS_DEFAULT
#define VIBE_TRUSTED_PUBLIC_KEYS_DEFAULT ""
#endif

namespace vibe {

namespace {
constexpr int kPublicKeySize = 32;
constexpr int kSignatureSize = 64;
}  // namespace

bool ed25519Verify(const QByteArray &rawPublicKey, const QByteArray &message, const QByteArray &signature)
{
    if (rawPublicKey.size() != kPublicKeySize || signature.size() != kSignatureSize) {
        return false;
    }

    EVP_PKEY *key = EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr,
                                                reinterpret_cast<const unsigned char *>(rawPublicKey.constData()),
                                                rawPublicKey.size());
    if (!key) {
        return false;
    }

    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    bool ok = ctx != nullptr
        && EVP_DigestVerifyInit(ctx, nullptr, nullptr, nullptr, key) == 1
        && EVP_DigestVerify(ctx,
                            reinterpret_cast<const unsigned char *>(signature.constData()), signature.size(),
                            reinterpret_cast<const unsigned char *>(message.constData()), message.size()) == 1;

    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(key);
    return ok;
}

IndexVerifier::IndexVerifier(const QStringList &base64PublicKeys)
{
    for (const QString &encoded : base64PublicKeys) {
        const QByteArray raw = QByteArray::fromBase64(encoded.trimmed().toLatin1());
        if (raw.size() == kPublicKeySize) {
            m_keys.append(raw);
        }
    }
}

QStringList IndexVerifier::bundledTrustedKeys()
{
    QStringList keys;
    auto appendFrom = [&keys](const QString &raw) {
        static const QRegularExpression sep(QStringLiteral(R"([,;\s]+)"));
        for (const QString &part : raw.split(sep, Qt::SkipEmptyParts)) {
            if (!keys.contains(part)) {
                keys.append(part);
            }
        }
    };
    appendFrom(QStringLiteral(VIBE_TRUSTED_PUBLIC_KEYS_DEFAULT));
    appendFrom(qEnvironmentVariable("VIBE_TRUSTED_PUBLIC_KEYS"));
    return keys;
}

bool IndexVerifier::verify(const QByteArray &document, const QByteArray &signatureBase64) const
{
    const QByteArray signature = QByteArray::fromBase64(signatureBase64.trimmed());
    for (const QByteArray &key : m_keys) {
        if (ed25519Verify(key, document, signature)) {
            return true;
        }
    }
    return false;
}

}  // namespace vibe
