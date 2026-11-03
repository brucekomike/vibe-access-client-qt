#include "accountclient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QRegularExpression>
#include <QUrl>

namespace vibe {

namespace {

constexpr double kRenewalFraction = 0.8;

QString isoString(const QDateTime &value)
{
    return value.toUTC().toString(Qt::ISODate);
}

QDateTime parseIso(const QJsonValue &value)
{
    return QDateTime::fromString(value.toString(), Qt::ISODate).toUTC();
}

QString stringOf(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1StringView(key)).toString();
}

QJsonObject jsonBody(const QByteArray &body)
{
    return QJsonDocument::fromJson(body).object();
}

}  // namespace

bool StorageCredentials::isUsable(const QDateTime &now) const
{
    return !accessKeyId.isEmpty() && !secretAccessKey.isEmpty() && expiresAt.isValid() && expiresAt > now;
}

bool StorageCredentials::needsRenewal(const QDateTime &now) const
{
    if (!expiresAt.isValid()) {
        return true;
    }
    const QDateTime start = receivedAt.isValid() ? receivedAt : now;
    const qint64 lifetime = start.msecsTo(expiresAt);
    const qint64 elapsed = start.msecsTo(now);
    return elapsed >= static_cast<qint64>(lifetime * kRenewalFraction);
}

QJsonObject StorageCredentials::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("provider"), provider);
    object.insert(QStringLiteral("endpoint"), endpoint);
    object.insert(QStringLiteral("region"), region);
    object.insert(QStringLiteral("bucket"), bucket);
    object.insert(QStringLiteral("prefix"), prefix);
    object.insert(QStringLiteral("accessKeyId"), accessKeyId);
    object.insert(QStringLiteral("secretAccessKey"), secretAccessKey);
    object.insert(QStringLiteral("sessionToken"), sessionToken);
    object.insert(QStringLiteral("expiresAt"), isoString(expiresAt));
    object.insert(QStringLiteral("receivedAt"), isoString(receivedAt));
    QJsonArray scopeArray;
    for (const QString &scope : scopes) {
        scopeArray.append(scope);
    }
    object.insert(QStringLiteral("scopes"), scopeArray);
    return object;
}

std::optional<StorageCredentials> StorageCredentials::fromJson(const QJsonObject &object)
{
    StorageCredentials creds;
    creds.provider = stringOf(object, "provider");
    creds.endpoint = stringOf(object, "endpoint");
    creds.region = stringOf(object, "region");
    creds.bucket = stringOf(object, "bucket");
    creds.prefix = stringOf(object, "prefix");
    creds.accessKeyId = stringOf(object, "accessKeyId");
    creds.secretAccessKey = stringOf(object, "secretAccessKey");
    creds.sessionToken = stringOf(object, "sessionToken");
    creds.expiresAt = parseIso(object.value(QLatin1StringView("expiresAt")));
    creds.receivedAt = parseIso(object.value(QLatin1StringView("receivedAt")));
    for (const QJsonValue &scope : object.value(QLatin1StringView("scopes")).toArray()) {
        creds.scopes.append(scope.toString());
    }
    if (creds.accessKeyId.isEmpty() || creds.secretAccessKey.isEmpty()) {
        return std::nullopt;
    }
    return creds;
}

std::optional<StorageCredentials> StorageCredentials::parse(const QJsonObject &object, const QDateTime &now)
{
    auto creds = fromJson(object);
    if (!creds) {
        return std::nullopt;
    }
    if (creds->provider != QLatin1StringView("aliyun-oss") && creds->provider != QLatin1StringView("s3")) {
        return std::nullopt;
    }
    creds->expiresAt = parseIso(object.value(QLatin1StringView("expiresAt")));
    creds->receivedAt = now.toUTC();
    return creds;
}

AccountClient::AccountClient(HttpTransport *transport)
    : m_transport(transport)
{
}

void AccountClient::setBaseUrl(const QString &url)
{
    m_baseUrl = url;
    while (m_baseUrl.endsWith(QLatin1Char('/'))) {
        m_baseUrl.chop(1);
    }
}

QString AccountClient::baseUrl() const
{
    return m_baseUrl;
}

void AccountClient::setSessionToken(const QString &token)
{
    m_sessionToken = token;
}

bool AccountClient::hasSession() const
{
    return !m_sessionToken.isEmpty();
}

HttpRequest AccountClient::makeRequest(const QByteArray &method, const QString &path, bool authenticated) const
{
    HttpRequest request;
    request.method = method;
    request.url = QUrl(m_baseUrl + path);
    request.setHeader("Accept", "application/json");
    if (authenticated) {
        request.setHeader("Authorization", "Bearer " + m_sessionToken.toUtf8());
    }
    return request;
}

ApiError AccountClient::errorFrom(const HttpResponse &response)
{
    ApiError error;
    error.httpStatus = response.status;
    if (response.status == 0) {
        error.code = QStringLiteral("network");
        error.message = response.transportError.isEmpty() ? QStringLiteral("network request failed")
                                                          : response.transportError;
        return error;
    }

    const QJsonObject envelope = jsonBody(response.body).value(QLatin1StringView("error")).toObject();
    error.code = stringOf(envelope, "code");
    error.message = stringOf(envelope, "message");
    if (error.code.isEmpty()) {
        error.code = response.status == 401   ? QStringLiteral("invalid_token")
                     : response.status == 403 ? QStringLiteral("forbidden")
                     : response.status == 404 ? QStringLiteral("not_found")
                     : response.status == 429 ? QStringLiteral("rate_limited")
                     : response.status >= 500 ? QStringLiteral("internal")
                                              : QStringLiteral("bad_response");
    }
    return error;
}

void AccountClient::login(const QString &email, const QString &password, LoginHandler done)
{
    HttpRequest request = makeRequest("POST", QStringLiteral("/v1/auth/login"), false);
    request.setHeader("Content-Type", "application/json");
    QJsonObject body;
    body.insert(QStringLiteral("email"), email);
    body.insert(QStringLiteral("password"), password);
    request.body = QJsonDocument(body).toJson(QJsonDocument::Compact);

    m_transport->send(request, [done](const HttpResponse &response) {
        Result<LoginResult> result;
        if (response.status != 200) {
            result.error = AccountClient::errorFrom(response);
            done(result);
            return;
        }
        const QJsonObject root = jsonBody(response.body);
        const QJsonObject session = root.value(QLatin1StringView("session")).toObject();
        const QJsonObject user = root.value(QLatin1StringView("user")).toObject();
        const auto storage = StorageCredentials::parse(root.value(QLatin1StringView("storage")).toObject(),
                                                       QDateTime::currentDateTimeUtc());
        if (stringOf(session, "token").isEmpty() || !storage) {
            result.error = {QStringLiteral("bad_response"), QStringLiteral("unexpected login response"), 200};
            done(result);
            return;
        }
        result.value.sessionToken = stringOf(session, "token");
        result.value.sessionExpiresAt = parseIso(session.value(QLatin1StringView("expiresAt")));
        result.value.userId = stringOf(user, "id");
        result.value.email = stringOf(user, "email");
        result.value.name = stringOf(user, "name");
        result.value.storage = *storage;
        done(result);
    });
}

void AccountClient::renewStorage(StorageHandler done)
{
    HttpRequest request = makeRequest("POST", QStringLiteral("/v1/storage/credentials"), true);
    request.setHeader("Content-Type", "application/json");
    request.body = "{}";

    m_transport->send(request, [done](const HttpResponse &response) {
        Result<StorageCredentials> result;
        if (response.status != 200) {
            result.error = AccountClient::errorFrom(response);
            done(result);
            return;
        }
        const auto storage = StorageCredentials::parse(
            jsonBody(response.body).value(QLatin1StringView("storage")).toObject(),
            QDateTime::currentDateTimeUtc());
        if (!storage) {
            result.error = {QStringLiteral("bad_response"), QStringLiteral("unexpected storage response"), 200};
        } else {
            result.value = *storage;
        }
        done(result);
    });
}

void AccountClient::fetchIndex(const QByteArray &etag, IndexHandler done)
{
    HttpRequest request = makeRequest("GET", QStringLiteral("/v1/index"), true);
    if (!etag.isEmpty()) {
        request.setHeader("If-None-Match", etag);
    }

    m_transport->send(request, [done](const HttpResponse &response) {
        Result<IndexResponse> result;
        if (response.status == 304) {
            result.value.notModified = true;
            done(result);
            return;
        }
        if (response.status != 200) {
            result.error = AccountClient::errorFrom(response);
            done(result);
            return;
        }
        const QByteArray signature = response.header("X-Vibe-Signature").trimmed();
        if (signature.isEmpty()) {
            result.error = {QStringLiteral("bad_response"), QStringLiteral("index signature missing"), 200};
            done(result);
            return;
        }
        result.value.document = response.body;
        result.value.signature = signature;
        result.value.etag = response.header("ETag");
        done(result);
    });
}

void AccountClient::logout(DoneHandler done)
{
    HttpRequest request = makeRequest("POST", QStringLiteral("/v1/auth/logout"), true);
    m_transport->send(request, [done](const HttpResponse &response) {
        if (response.status == 204 || response.status == 200) {
            done(ApiError());
        } else {
            done(AccountClient::errorFrom(response));
        }
    });
}

}  // namespace vibe
