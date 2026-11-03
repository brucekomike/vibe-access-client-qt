#include "ossv1.h"

#include <QCryptographicHash>
#include <QLocale>
#include <QMessageAuthenticationCode>

namespace vibe {

QByteArray ossStringToSign(const QByteArray &verb,
                           const QByteArray &contentMd5,
                           const QByteArray &contentType,
                           const QByteArray &date,
                           const QMap<QByteArray, QByteArray> &ossHeaders,
                           const QByteArray &canonicalizedResource)
{
    QByteArray out = verb + '\n' + contentMd5 + '\n' + contentType + '\n' + date + '\n';
    // QMap keeps keys sorted; keys are stored lower-case by HttpRequest::setHeader.
    for (auto it = ossHeaders.constBegin(); it != ossHeaders.constEnd(); ++it) {
        if (it.key().startsWith("x-oss-")) {
            out += it.key() + ':' + it.value() + '\n';
        }
    }
    out += canonicalizedResource;
    return out;
}

QByteArray ossSignature(const QByteArray &stringToSign, const QString &accessKeySecret)
{
    const QByteArray mac = QMessageAuthenticationCode::hash(stringToSign, accessKeySecret.toUtf8(),
                                                            QCryptographicHash::Sha1);
    return mac.toBase64();
}

QByteArray ossHttpDate(const QDateTime &now)
{
    const QDateTime utc = now.toUTC();
    return QLocale::c().toString(utc, QStringLiteral("ddd, dd MMM yyyy HH:mm:ss 'GMT'")).toLatin1();
}

void signOssRequest(HttpRequest &request, const OssCredentials &credentials, const QString &bucket,
                    const QString &objectKey, const QDateTime &now)
{
    const QByteArray date = ossHttpDate(now);
    request.setHeader("Date", date);
    if (!credentials.securityToken.isEmpty()) {
        request.setHeader("x-oss-security-token", credentials.securityToken.toUtf8());
    }

    const QByteArray resource = "/" + bucket.toUtf8() + "/" + objectKey.toUtf8();
    const QByteArray stringToSign = ossStringToSign(request.method,
                                                    request.header("Content-MD5"),
                                                    request.header("Content-Type"),
                                                    date,
                                                    request.headers,
                                                    resource);
    const QByteArray signature = ossSignature(stringToSign, credentials.accessKeySecret);
    request.setHeader("Authorization", "OSS " + credentials.accessKeyId.toUtf8() + ":" + signature);
}

QUrl ossObjectUrl(const QString &endpoint, const QString &bucket, const QString &objectKey)
{
    QUrl base(endpoint);
    QUrl url;
    url.setScheme(base.scheme());
    url.setHost(bucket + QLatin1Char('.') + base.host());
    if (base.port() > 0) {
        url.setPort(base.port());
    }
    url.setPath(QLatin1Char('/') + objectKey);
    return url;
}

}  // namespace vibe
