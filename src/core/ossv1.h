#pragma once

#include "http.h"

#include <QByteArray>
#include <QDateTime>
#include <QMap>
#include <QString>

namespace vibe {

struct OssCredentials {
    QString accessKeyId;
    QString accessKeySecret;
    QString securityToken;  // optional, sent as x-oss-security-token
};

// OSS V1 StringToSign:
// VERB \n Content-MD5 \n Content-Type \n Date \n CanonicalizedOSSHeaders CanonicalizedResource
QByteArray ossStringToSign(const QByteArray &verb,
                           const QByteArray &contentMd5,
                           const QByteArray &contentType,
                           const QByteArray &date,
                           const QMap<QByteArray, QByteArray> &ossHeaders,
                           const QByteArray &canonicalizedResource);

// Base64 HMAC-SHA1 of stringToSign with the access key secret.
QByteArray ossSignature(const QByteArray &stringToSign, const QString &accessKeySecret);

// Adds Date, x-oss-security-token (if any) and Authorization: OSS id:signature to the request.
// request.url must already point at the object (virtual-hosted style, bucket in the host).
void signOssRequest(HttpRequest &request, const OssCredentials &credentials, const QString &bucket,
                    const QString &objectKey, const QDateTime &now);

// Object URL for virtual-hosted style access: https://<bucket>.<endpoint host>/<key>.
QUrl ossObjectUrl(const QString &endpoint, const QString &bucket, const QString &objectKey);

QByteArray ossHttpDate(const QDateTime &now);

}  // namespace vibe
