#include "secretstore.h"

#if defined(Q_OS_WIN)
#include <windows.h>
#include <wincred.h>
#include <string>
#elif defined(Q_OS_MACOS)
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#else
// qtmetamacros.h defines `signals` as Q_SIGNALS, and gio's gdbusintrospection.h uses
// `signals` as a struct field, so the glib headers must not be parsed with that macro live.
#pragma push_macro("signals")
#undef signals
#include <libsecret/secret.h>
#pragma pop_macro("signals")
#endif

namespace vibe {

namespace {

#if defined(Q_OS_WIN)

class CredentialManagerStore final : public SecretStore {
public:
    explicit CredentialManagerStore(const QString &service) : m_service(service) {}

    bool write(const QString &key, const QByteArray &value, QString *error) override
    {
        std::wstring target = targetName(key);
        CREDENTIALW cred{};
        cred.Type = CRED_TYPE_GENERIC;
        cred.TargetName = target.data();
        cred.CredentialBlobSize = static_cast<DWORD>(value.size());
        cred.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<char *>(value.constData()));
        cred.Persist = CRED_PERSIST_LOCAL_MACHINE;
        if (!CredWriteW(&cred, 0)) {
            if (error) {
                *error = QStringLiteral("cannot write to Credential Manager");
            }
            return false;
        }
        return true;
    }

    QByteArray read(const QString &key) const override
    {
        std::wstring target = targetName(key);
        PCREDENTIALW cred = nullptr;
        if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &cred)) {
            return {};
        }
        QByteArray value(reinterpret_cast<const char *>(cred->CredentialBlob),
                         static_cast<qsizetype>(cred->CredentialBlobSize));
        CredFree(cred);
        return value;
    }

    bool remove(const QString &key) override
    {
        std::wstring target = targetName(key);
        return CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0) != FALSE;
    }

private:
    std::wstring targetName(const QString &key) const
    {
        return (m_service + QLatin1Char('/') + key).toStdWString();
    }

    QString m_service;
};

#elif defined(Q_OS_MACOS)

CFStringRef cfString(const QString &text)
{
    const QByteArray utf8 = text.toUtf8();
    return CFStringCreateWithBytes(kCFAllocatorDefault, reinterpret_cast<const UInt8 *>(utf8.constData()),
                                   utf8.size(), kCFStringEncodingUTF8, false);
}

class KeychainStore final : public SecretStore {
public:
    explicit KeychainStore(const QString &service) : m_service(service) {}

    bool write(const QString &key, const QByteArray &value, QString *error) override
    {
        CFMutableDictionaryRef query = baseQuery(key);
        CFDataRef data = CFDataCreate(kCFAllocatorDefault, reinterpret_cast<const UInt8 *>(value.constData()),
                                      value.size());

        OSStatus status = errSecItemNotFound;
        if (SecItemCopyMatching(query, nullptr) == errSecSuccess) {
            CFMutableDictionaryRef update = CFDictionaryCreateMutable(kCFAllocatorDefault, 0,
                                                                      &kCFTypeDictionaryKeyCallBacks,
                                                                      &kCFTypeDictionaryValueCallBacks);
            CFDictionarySetValue(update, kSecValueData, data);
            status = SecItemUpdate(query, update);
            CFRelease(update);
        } else {
            CFDictionarySetValue(query, kSecValueData, data);
            status = SecItemAdd(query, nullptr);
        }

        CFRelease(data);
        CFRelease(query);
        if (status != errSecSuccess) {
            if (error) {
                *error = QStringLiteral("cannot write to the Keychain");
            }
            return false;
        }
        return true;
    }

    QByteArray read(const QString &key) const override
    {
        CFMutableDictionaryRef query = baseQuery(key);
        CFDictionarySetValue(query, kSecReturnData, kCFBooleanTrue);
        CFDictionarySetValue(query, kSecMatchLimit, kSecMatchLimitOne);

        CFTypeRef result = nullptr;
        QByteArray value;
        if (SecItemCopyMatching(query, &result) == errSecSuccess && result) {
            CFDataRef data = static_cast<CFDataRef>(result);
            value = QByteArray(reinterpret_cast<const char *>(CFDataGetBytePtr(data)),
                               static_cast<qsizetype>(CFDataGetLength(data)));
            CFRelease(result);
        }
        CFRelease(query);
        return value;
    }

    bool remove(const QString &key) override
    {
        CFMutableDictionaryRef query = baseQuery(key);
        const OSStatus status = SecItemDelete(query);
        CFRelease(query);
        return status == errSecSuccess || status == errSecItemNotFound;
    }

private:
    CFMutableDictionaryRef baseQuery(const QString &key) const
    {
        CFMutableDictionaryRef query = CFDictionaryCreateMutable(kCFAllocatorDefault, 0,
                                                                 &kCFTypeDictionaryKeyCallBacks,
                                                                 &kCFTypeDictionaryValueCallBacks);
        CFStringRef service = cfString(m_service);
        CFStringRef account = cfString(key);
        CFDictionarySetValue(query, kSecClass, kSecClassGenericPassword);
        CFDictionarySetValue(query, kSecAttrService, service);
        CFDictionarySetValue(query, kSecAttrAccount, account);
        CFRelease(service);
        CFRelease(account);
        return query;
    }

    QString m_service;
};

#else

const SecretSchema kSecretSchema = {
    "com.vibeaccess.client",
    SECRET_SCHEMA_NONE,
    {
        {"service", SECRET_SCHEMA_ATTRIBUTE_STRING},
        {"account", SECRET_SCHEMA_ATTRIBUTE_STRING},
        {nullptr, SECRET_SCHEMA_ATTRIBUTE_STRING},
    },
};

class LibSecretStore final : public SecretStore {
public:
    explicit LibSecretStore(const QString &service) : m_service(service.toUtf8()) {}

    bool write(const QString &key, const QByteArray &value, QString *error) override
    {
        GError *gerror = nullptr;
        const QByteArray account = key.toUtf8();
        const bool ok = secret_password_store_sync(&kSecretSchema, SECRET_COLLECTION_DEFAULT,
                                                   "Vibe Access credential", value.constData(), nullptr, &gerror,
                                                   "service", m_service.constData(),
                                                   "account", account.constData(), nullptr);
        if (gerror) {
            g_error_free(gerror);
        }
        if (!ok && error) {
            *error = QStringLiteral("cannot write to the Secret Service");
        }
        return ok;
    }

    QByteArray read(const QString &key) const override
    {
        const QByteArray account = key.toUtf8();
        gchar *value = secret_password_lookup_sync(&kSecretSchema, nullptr, nullptr,
                                                   "service", m_service.constData(),
                                                   "account", account.constData(), nullptr);
        if (!value) {
            return {};
        }
        QByteArray result(value);
        secret_password_free(value);
        return result;
    }

    bool remove(const QString &key) override
    {
        const QByteArray account = key.toUtf8();
        return secret_password_clear_sync(&kSecretSchema, nullptr, nullptr,
                                          "service", m_service.constData(),
                                          "account", account.constData(), nullptr) != FALSE;
    }

private:
    QByteArray m_service;
};

#endif

}  // namespace

std::unique_ptr<SecretStore> createPlatformSecretStore(const QString &service)
{
#if defined(Q_OS_WIN)
    return std::make_unique<CredentialManagerStore>(service);
#elif defined(Q_OS_MACOS)
    return std::make_unique<KeychainStore>(service);
#else
    return std::make_unique<LibSecretStore>(service);
#endif
}

}  // namespace vibe
