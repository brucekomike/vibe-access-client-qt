#pragma once

#include "http.h"

#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

namespace vibe {

struct ApiError {
    QString code;  // protocol codes from section 4.5, or "network" / "bad_response"
    QString message;
    int httpStatus = 0;

    bool isEmpty() const { return code.isEmpty(); }
};

template <typename T>
struct Result {
    T value{};
    ApiError error;

    bool ok() const { return error.isEmpty(); }
};

struct StorageCredentials {
    QString provider;
    QString endpoint;
    QString region;
    QString bucket;
    QString prefix;
    QString accessKeyId;
    QString secretAccessKey;
    QString sessionToken;
    QDateTime expiresAt;
    QDateTime receivedAt;
    QStringList scopes;

    bool isUsable(const QDateTime &now) const;
    // Renew at 80% of the credential lifetime (protocol.md section 9).
    bool needsRenewal(const QDateTime &now) const;

    QJsonObject toJson() const;
    static std::optional<StorageCredentials> fromJson(const QJsonObject &object);
    static std::optional<StorageCredentials> parse(const QJsonObject &object, const QDateTime &now);
};

struct LoginResult {
    QString sessionToken;
    QDateTime sessionExpiresAt;
    QString userId;
    QString email;
    QString name;
    StorageCredentials storage;
};

struct IndexResponse {
    bool notModified = false;
    QByteArray document;
    QByteArray signature;  // base64 as sent in X-Vibe-Signature
    QByteArray etag;
};

class AccountClient {
public:
    using LoginHandler = std::function<void(Result<LoginResult>)>;
    using StorageHandler = std::function<void(Result<StorageCredentials>)>;
    using IndexHandler = std::function<void(Result<IndexResponse>)>;
    using DoneHandler = std::function<void(ApiError)>;

    explicit AccountClient(HttpTransport *transport);

    void setBaseUrl(const QString &url);
    QString baseUrl() const;
    void setSessionToken(const QString &token);
    bool hasSession() const;

    void login(const QString &email, const QString &password, LoginHandler done);
    void renewStorage(StorageHandler done);
    void fetchIndex(const QByteArray &etag, IndexHandler done);
    void logout(DoneHandler done);

    static ApiError errorFrom(const HttpResponse &response);

private:
    HttpRequest makeRequest(const QByteArray &method, const QString &path, bool authenticated) const;

    HttpTransport *m_transport;
    QString m_baseUrl;
    QString m_sessionToken;
};

}  // namespace vibe
