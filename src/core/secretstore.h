#pragma once

#include <QByteArray>
#include <QString>

#include <memory>

namespace vibe {

// Interface over the OS credential store. Values are never written to QSettings or logs.
class SecretStore {
public:
    virtual ~SecretStore() = default;

    virtual bool write(const QString &key, const QByteArray &value, QString *error) = 0;
    // Returns an empty array when the key does not exist.
    virtual QByteArray read(const QString &key) const = 0;
    virtual bool remove(const QString &key) = 0;
};

// Windows: Credential Manager. macOS: Keychain. Linux: libsecret (Secret Service API).
std::unique_ptr<SecretStore> createPlatformSecretStore(const QString &service);

}  // namespace vibe
