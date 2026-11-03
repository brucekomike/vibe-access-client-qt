#pragma once

#include <QByteArray>
#include <QMap>
#include <QNetworkAccessManager>
#include <QString>
#include <QUrl>

#include <functional>

namespace vibe {

struct HttpRequest {
    QByteArray method = "GET";
    QUrl url;
    QMap<QByteArray, QByteArray> headers;  // lower-case names
    QByteArray body;

    void setHeader(const QByteArray &name, const QByteArray &value)
    {
        headers.insert(name.toLower(), value);
    }

    QByteArray header(const QByteArray &name) const
    {
        return headers.value(name.toLower());
    }
};

struct HttpResponse {
    int status = 0;
    QMap<QByteArray, QByteArray> headers;  // lower-case names
    QByteArray body;
    QString transportError;

    QByteArray header(const QByteArray &name) const
    {
        return headers.value(name.toLower());
    }
};

// Network boundary. Core code depends on this interface so tests can run without a server.
class HttpTransport {
public:
    using ResponseHandler = std::function<void(const HttpResponse &)>;
    using ProgressHandler = std::function<void(qint64 received, qint64 total)>;

    virtual ~HttpTransport() = default;
    virtual void send(const HttpRequest &request, ResponseHandler done) = 0;
    // Streams the body to filePath. The response body is left empty.
    virtual void download(const HttpRequest &request, const QString &filePath,
                          ProgressHandler progress, ResponseHandler done) = 0;
};

class QtHttpTransport final : public HttpTransport {
public:
    void send(const HttpRequest &request, ResponseHandler done) override;
    void download(const HttpRequest &request, const QString &filePath,
                  ProgressHandler progress, ResponseHandler done) override;

private:
    QNetworkRequest buildRequest(const HttpRequest &request) const;

    QNetworkAccessManager m_manager;
};

}  // namespace vibe
