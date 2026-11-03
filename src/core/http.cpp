#include "http.h"

#include <QFile>
#include <QNetworkReply>
#include <QNetworkRequest>

namespace vibe {

QNetworkRequest QtHttpTransport::buildRequest(const HttpRequest &request) const
{
    QNetworkRequest nr(request.url);
    for (auto it = request.headers.constBegin(); it != request.headers.constEnd(); ++it) {
        nr.setRawHeader(it.key(), it.value());
    }
    nr.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                    QNetworkRequest::NoLessSafeRedirectPolicy);
    return nr;
}

namespace {

void copyHeaders(QNetworkReply *reply, HttpResponse &response)
{
    response.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    for (const auto &pair : reply->rawHeaderPairs()) {
        response.headers.insert(pair.first.toLower(), pair.second);
    }
    if (response.status == 0 && reply->error() != QNetworkReply::NoError) {
        response.transportError = QStringLiteral("network request failed");
    }
}

}  // namespace

void QtHttpTransport::send(const HttpRequest &request, ResponseHandler done)
{
    QNetworkReply *reply = m_manager.sendCustomRequest(buildRequest(request), request.method, request.body);
    QObject::connect(reply, &QNetworkReply::finished, reply, [reply, done]() {
        HttpResponse response;
        copyHeaders(reply, response);
        response.body = reply->readAll();
        reply->deleteLater();
        done(response);
    });
}

void QtHttpTransport::download(const HttpRequest &request, const QString &filePath,
                               ProgressHandler progress, ResponseHandler done)
{
    QNetworkReply *reply = m_manager.sendCustomRequest(buildRequest(request), request.method, request.body);
    auto *file = new QFile(filePath, reply);
    const bool opened = file->open(QIODevice::WriteOnly | QIODevice::Truncate);

    if (progress) {
        QObject::connect(reply, &QNetworkReply::downloadProgress, reply,
                         [progress](qint64 received, qint64 total) { progress(received, total); });
    }
    QObject::connect(reply, &QNetworkReply::readyRead, reply, [reply, file]() {
        if (file->isOpen()) {
            file->write(reply->readAll());
        }
    });
    QObject::connect(reply, &QNetworkReply::finished, reply, [reply, file, opened, done]() {
        HttpResponse response;
        copyHeaders(reply, response);
        if (!opened) {
            response.transportError = QStringLiteral("cannot write download file");
        } else {
            file->write(reply->readAll());
            file->close();
            if (file->error() != QFileDevice::NoError) {
                response.transportError = QStringLiteral("cannot write download file");
            }
        }
        if (reply->error() != QNetworkReply::NoError && response.transportError.isEmpty()) {
            response.transportError = QStringLiteral("download failed");
        }
        reply->deleteLater();
        done(response);
    });
}

}  // namespace vibe
