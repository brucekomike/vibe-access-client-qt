#include "indexverifier.h"

#include <openssl/evp.h>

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
    // Release public keys are provisioned at build time. Empty means no index can be verified,
    // and the catalog stays unavailable. See README.md.
    return {};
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
