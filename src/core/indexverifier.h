#pragma once

#include <QByteArray>
#include <QList>
#include <QStringList>

namespace vibe {

// Verifies Ed25519 (RFC 8032) signatures with OpenSSL 3 EVP.
bool ed25519Verify(const QByteArray &rawPublicKey, const QByteArray &message, const QByteArray &signature);

// Trust list for signed indexes (protocol.md section 3).
class IndexVerifier {
public:
    IndexVerifier() = default;
    explicit IndexVerifier(const QStringList &base64PublicKeys);

    static QStringList bundledTrustedKeys();

    bool hasKeys() const { return !m_keys.isEmpty(); }
    // signatureBase64 is the standard base64 signature over the exact document bytes.
    bool verify(const QByteArray &document, const QByteArray &signatureBase64) const;

private:
    QList<QByteArray> m_keys;  // raw 32-byte public keys
};

}  // namespace vibe
