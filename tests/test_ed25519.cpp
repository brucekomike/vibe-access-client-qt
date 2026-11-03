#include "indexverifier.h"

#include <QTest>

#include <openssl/evp.h>

using namespace vibe;

namespace {

struct KeyPair {
    QByteArray publicKey;  // raw 32 bytes
    EVP_PKEY *pkey = nullptr;

    KeyPair()
    {
        EVP_PKEY_CTX *ctx = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, nullptr);
        if (ctx && EVP_PKEY_keygen_init(ctx) == 1) {
            EVP_PKEY_keygen(ctx, &pkey);
        }
        EVP_PKEY_CTX_free(ctx);
        size_t len = 32;
        publicKey.resize(32);
        EVP_PKEY_get_raw_public_key(pkey, reinterpret_cast<unsigned char *>(publicKey.data()), &len);
    }
    ~KeyPair() { EVP_PKEY_free(pkey); }

    QByteArray sign(const QByteArray &message) const
    {
        EVP_MD_CTX *ctx = EVP_MD_CTX_new();
        size_t len = 0;
        EVP_DigestSignInit(ctx, nullptr, nullptr, nullptr, pkey);
        EVP_DigestSign(ctx, nullptr, &len, reinterpret_cast<const unsigned char *>(message.constData()),
                       message.size());
        QByteArray sig(static_cast<qsizetype>(len), Qt::Uninitialized);
        EVP_DigestSign(ctx, reinterpret_cast<unsigned char *>(sig.data()), &len,
                       reinterpret_cast<const unsigned char *>(message.constData()), message.size());
        sig.resize(static_cast<qsizetype>(len));
        EVP_MD_CTX_free(ctx);
        return sig;
    }
};

}  // namespace

class Ed25519Test : public QObject {
    Q_OBJECT

private slots:
    void acceptsValidSignature()
    {
        KeyPair keys;
        QVERIFY(!keys.publicKey.isEmpty());
        const QByteArray doc = R"({"schemaVersion":1,"products":[]})";
        const QByteArray sig = keys.sign(doc).toBase64();
        QVERIFY(ed25519Verify(keys.publicKey, doc, QByteArray::fromBase64(sig)));

        IndexVerifier verifier({QString::fromLatin1(keys.publicKey.toBase64())});
        QVERIFY(verifier.verify(doc, sig));
    }

    void rejectsTamperedDocument()
    {
        KeyPair keys;
        const QByteArray doc = R"({"schemaVersion":1,"products":[]})";
        const QByteArray sig = keys.sign(doc).toBase64();
        IndexVerifier verifier({QString::fromLatin1(keys.publicKey.toBase64())});
        QVERIFY(!verifier.verify(doc + " ", sig));
    }

    void rejectsSignatureFromOtherKey()
    {
        KeyPair trusted;
        KeyPair attacker;
        const QByteArray doc = "{}";
        IndexVerifier verifier({QString::fromLatin1(trusted.publicKey.toBase64())});
        QVERIFY(!verifier.verify(doc, attacker.sign(doc).toBase64()));
    }

    void rejectsMalformedSignature()
    {
        KeyPair keys;
        IndexVerifier verifier({QString::fromLatin1(keys.publicKey.toBase64())});
        QVERIFY(!verifier.verify("{}", QByteArrayLiteral("not-a-signature")));
        QVERIFY(!verifier.verify("{}", QByteArray()));
    }

    void emptyTrustListRejectsEverything()
    {
        KeyPair keys;
        IndexVerifier verifier(IndexVerifier::bundledTrustedKeys());
        QVERIFY(!verifier.hasKeys());
        QVERIFY(!verifier.verify("{}", keys.sign("{}").toBase64()));
    }
};

QTEST_APPLESS_MAIN(Ed25519Test)
#include "test_ed25519.moc"
