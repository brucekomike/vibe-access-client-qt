#include "appcontroller.h"

#include "ossv1.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>
#include <QUrlQuery>

#ifndef VIBE_BOOTSTRAP_URL_DEFAULT
#define VIBE_BOOTSTRAP_URL_DEFAULT "https://cdn.example.com/brand/v1/brand.json"
#endif

namespace vibe {

namespace {

const QString kSecretService = QStringLiteral("com.vibeaccess.client");
const QString kTokenKey = QStringLiteral("session-token");
const QString kStorageKey = QStringLiteral("storage-credentials");
const QString kChannel = QStringLiteral("stable");
const QString kBootstrapSetting = QStringLiteral("bootstrapOverride");
const QString kEmailSetting = QStringLiteral("userEmail");
constexpr int kRefreshIntervalMs = 6 * 60 * 60 * 1000;

QByteArray readFileBytes(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool writeFileBytes(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return file.write(data) == data.size();
}

}  // namespace

AppController::AppController(QObject *parent)
    : QObject(parent)
    , m_account(&m_http)
    , m_secrets(createPlatformSecretStore(kSecretService))
    , m_receipts(QString())
    , m_model(new CatalogModel(this))
    , m_installer(nullptr)
{
    m_dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_receipts = ReceiptStore(dataPath(QStringLiteral("receipts")));
    m_verifier = IndexVerifier(IndexVerifier::bundledTrustedKeys());
    m_installer = new Installer(&m_http, dataPath(QStringLiteral("staging")), m_receipts, this);

    connect(m_installer, &Installer::progress, this, [this](const QString &id, qint64 received, qint64 total) {
        m_model->setProgress(id, total > 0 ? static_cast<double>(received) / static_cast<double>(total) : 0.0);
    });
    connect(m_installer, &Installer::finished, this,
            [this](const QString &id, bool ok, const QString &error) {
                m_model->setProgress(id, -1);
                setBusy(false);
                if (ok) {
                    const ProductInfo *product = m_catalog.findProduct(id);
                    setStatus(tr("Installed %1").arg(product ? product->name : id));
                } else {
                    setStatus(error);
                }
                rebuildCatalog();
                if (m_activeInstallFromCli) {
                    m_activeInstallFromCli = false;
                    QCoreApplication::exit(ok ? 0 : 1);
                }
            });

    m_timer.setInterval(kRefreshIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &AppController::refresh);
}

void AppController::start()
{
    loadSession();
    loadBrandCache();
    loadCachedCatalog();
    refresh();
    m_timer.start();
}

QString AppController::bootstrapUrl() const
{
    if (!m_runtimeBootstrapOverride.isEmpty()) {
        return m_runtimeBootstrapOverride;
    }
    const QString override = m_settings.value(kBootstrapSetting).toString();
    if (!override.isEmpty()) {
        return override;
    }
    const QString fromEnv = qEnvironmentVariable("VIBE_BOOTSTRAP_URL");
    return fromEnv.isEmpty() ? QStringLiteral(VIBE_BOOTSTRAP_URL_DEFAULT) : fromEnv;
}

void AppController::loadSession()
{
    const QByteArray token = m_secrets->read(kTokenKey);
    const QByteArray storageJson = m_secrets->read(kStorageKey);
    if (token.isEmpty() || storageJson.isEmpty()) {
        return;
    }
    const auto storage = StorageCredentials::fromJson(QJsonDocument::fromJson(storageJson).object());
    if (!storage) {
        return;
    }
    m_storage = *storage;
    m_sessionToken = QString::fromUtf8(token);
    m_account.setSessionToken(m_sessionToken);
    m_userEmail = m_settings.value(kEmailSetting).toString();
    m_signedIn = true;
}

void AppController::persistSession()
{
    QString error;
    m_secrets->write(kTokenKey, m_sessionToken.toUtf8(), &error);
    m_secrets->write(kStorageKey, QJsonDocument(m_storage.toJson()).toJson(QJsonDocument::Compact), &error);
    m_settings.setValue(kEmailSetting, m_userEmail);
}

void AppController::clearLocalSession()
{
    m_secrets->remove(kTokenKey);
    m_secrets->remove(kStorageKey);
    m_sessionToken.clear();
    m_account.setSessionToken(QString());
    m_storage = StorageCredentials();
    m_signedIn = false;
    m_userEmail.clear();
    m_settings.remove(kEmailSetting);

    // The cached catalog is entitlement-filtered, so it must not survive sign-out.
    QFile::remove(dataPath(QStringLiteral("catalog/index.json")));
    QFile::remove(dataPath(QStringLiteral("catalog/index.json.sig")));
    QFile::remove(dataPath(QStringLiteral("catalog/index.etag")));
    m_catalog = CatalogDoc();
    m_indexEtag.clear();
    rebuildCatalog();

    emit sessionChanged();
}

void AppController::loadBrandCache()
{
    const QByteArray cached = readFileBytes(dataPath(QStringLiteral("brand.json")));
    if (!cached.isEmpty()) {
        if (auto brand = BrandDocument::parse(cached)) {
            applyBrand(*brand);
            return;
        }
    }
    applyBrand(BrandDocument::defaults());
}

void AppController::applyBrand(const BrandDocument &brand)
{
    m_brand = brand;
    if (!brand.accountUrl.isEmpty()) {
        m_account.setBaseUrl(brand.accountUrl);
    }
    emit brandChanged();
}

void AppController::fetchBrand()
{
    HttpRequest request;
    request.url = QUrl(bootstrapUrl());
    request.setHeader("Accept", "application/json");
    m_http.send(request, [this](const HttpResponse &response) {
        if (response.status == 200) {
            if (auto brand = BrandDocument::parse(response.body)) {
                applyBrand(*brand);
                writeFileBytes(dataPath(QStringLiteral("brand.json")), response.body);
            }
        }
        // Brand is optional. Keep the cached or bundled defaults when the fetch fails.
        refreshIndex();
    });
}

void AppController::refresh()
{
    if (m_refreshing) {
        return;
    }
    m_refreshing = true;
    fetchBrand();
}

void AppController::finishRefresh()
{
    m_refreshing = false;
    maybeRunPendingInstall();
}

void AppController::refreshIndex()
{
    if (!requiresAuth()) {
        fetchIndex();
        return;
    }
    if (!m_signedIn) {
        finishRefresh();
        return;
    }
    if (m_storage.needsRenewal(QDateTime::currentDateTimeUtc())) {
        renewStorage([this](bool ok) {
            if (ok) {
                fetchIndex();
            } else {
                finishRefresh();
            }
        });
        return;
    }
    fetchIndex();
}

void AppController::fetchIndex()
{
    if (!requiresAuth() && !m_brand.indexUrl.isEmpty()) {
        HttpRequest request;
        request.url = QUrl(m_brand.indexUrl);
        request.setHeader("Accept", "application/json");
        if (!m_indexEtag.isEmpty()) {
            request.setHeader("If-None-Match", m_indexEtag.toLatin1());
        }
        m_http.send(request, [this](const HttpResponse &response) {
            if (response.status == 304) {
                setStatus(tr("Catalog is up to date"));
            } else if (response.status == 200) {
                QString error;
                auto catalog = parseCatalog(response.body, &error);
                if (catalog) {
                    writeFileBytes(dataPath(QStringLiteral("catalog/index.json")), response.body);
                    const QByteArray etag = response.header(QByteArrayLiteral("etag"));
                    if (!etag.isEmpty()) {
                        writeFileBytes(dataPath(QStringLiteral("catalog/index.etag")), etag);
                        m_indexEtag = QString::fromLatin1(etag);
                    }
                    m_catalog = *catalog;
                    rebuildCatalog();
                    setStatus(tr("Catalog updated"));
                } else {
                    setStatus(error);
                }
            } else {
                setStatus(tr("Failed to fetch catalog (%1)").arg(response.status));
            }
            finishRefresh();
        });
        return;
    }
    m_account.fetchIndex(m_indexEtag.toUtf8(), [this](Result<IndexResponse> result) {
        if (!result.ok()) {
            handleApiError(result.error);
        } else if (result.value.notModified) {
            setStatus(tr("Catalog is up to date"));
        } else if (applyIndex(result.value)) {
            setStatus(tr("Catalog updated"));
        }
        finishRefresh();
    });
}

bool AppController::applyIndex(const IndexResponse &response)
{
    if (!m_verifier.hasKeys()) {
        setStatus(tr("No trusted catalog key is configured"));
        return false;
    }
    if (!m_verifier.verify(response.document, response.signature)) {
        setStatus(tr("Catalog signature check failed; the previous catalog is kept"));
        return false;
    }
    QString error;
    auto catalog = parseCatalog(response.document, &error);
    if (!catalog) {
        setStatus(error);
        return false;
    }

    writeFileBytes(dataPath(QStringLiteral("catalog/index.json")), response.document);
    writeFileBytes(dataPath(QStringLiteral("catalog/index.json.sig")), response.signature);
    writeFileBytes(dataPath(QStringLiteral("catalog/index.etag")), response.etag);
    m_indexEtag = QString::fromLatin1(response.etag);
    m_catalog = *catalog;
    rebuildCatalog();
    return true;
}

void AppController::loadCachedCatalog()
{
    if (!requiresAuth()) {
        const QByteArray document = readFileBytes(dataPath(QStringLiteral("catalog/index.json")));
        if (document.isEmpty()) {
            return;
        }
        if (auto catalog = parseCatalog(document)) {
            m_catalog = *catalog;
            m_indexEtag = QString::fromLatin1(readFileBytes(dataPath(QStringLiteral("catalog/index.etag"))));
            rebuildCatalog();
            setStatus(tr("Showing cached catalog"));
        }
        return;
    }
    if (!m_signedIn) {
        return;
    }
    const QByteArray document = readFileBytes(dataPath(QStringLiteral("catalog/index.json")));
    const QByteArray signature = readFileBytes(dataPath(QStringLiteral("catalog/index.json.sig")));
    if (document.isEmpty() || signature.isEmpty()) {
        return;
    }
    IndexResponse cached;
    cached.document = document;
    cached.signature = signature;
    cached.etag = readFileBytes(dataPath(QStringLiteral("catalog/index.etag")));
    // Re-verify on load, because the trust list may have changed with an app update.
    if (applyIndex(cached)) {
        setStatus(tr("Showing the last verified catalog"));
    }
}

void AppController::renewStorage(std::function<void(bool)> next)
{
    m_account.renewStorage([this, next](Result<StorageCredentials> result) {
        if (!result.ok()) {
            handleApiError(result.error);
            next(false);
            return;
        }
        m_storage = result.value;
        persistSession();
        next(true);
    });
}

void AppController::withFreshStorage(std::function<void(bool)> next)
{
    if (m_storage.needsRenewal(QDateTime::currentDateTimeUtc())) {
        renewStorage(next);
    } else {
        next(true);
    }
}

void AppController::signIn(const QString &email, const QString &password)
{
    if (m_busy) {
        return;
    }
    if (!accountConfigured()) {
        setStatus(tr("The account service is not configured"));
        return;
    }
    setBusy(true);
    setStatus(tr("Signing in…"));

    m_account.login(email.trimmed(), password, [this, email](Result<LoginResult> result) {
        setBusy(false);
        if (!result.ok()) {
            handleApiError(result.error);
            return;
        }
        m_sessionToken = result.value.sessionToken;
        m_account.setSessionToken(m_sessionToken);
        m_storage = result.value.storage;
        m_userEmail = result.value.email.isEmpty() ? email.trimmed() : result.value.email;
        m_signedIn = true;
        persistSession();
        emit sessionChanged();
        setStatus(tr("Signed in"));
        refresh();
    });
}

void AppController::signInWithOidc()
{
    if (m_busy) {
        return;
    }
    if (m_brand.oidcIssuer.isEmpty() || m_brand.oidcClientId.isEmpty()) {
        setStatus(tr("OIDC is not configured in brand.json"));
        return;
    }
    setBusy(true);
    setStatus(tr("Discovering OIDC endpoints…"));

    QString issuer = m_brand.oidcIssuer;
    while (issuer.endsWith(QLatin1Char('/'))) {
        issuer.chop(1);
    }

    HttpRequest discoReq;
    discoReq.method = "GET";
    discoReq.url = QUrl(issuer + QStringLiteral("/.well-known/openid-configuration"));
    m_http.send(discoReq, [this](const HttpResponse &resp) {
        if (resp.status != 200) {
            setBusy(false);
            setStatus(tr("OIDC discovery failed"));
            return;
        }
        const QJsonObject disco = QJsonDocument::fromJson(resp.body).object();
        const QString authEndpoint = disco.value(QLatin1StringView("authorization_endpoint")).toString();
        const QString tokenEndpoint = disco.value(QLatin1StringView("token_endpoint")).toString();
        if (authEndpoint.isEmpty() || tokenEndpoint.isEmpty()) {
            setBusy(false);
            setStatus(tr("OIDC discovery missing endpoints"));
            return;
        }

        auto *server = new QTcpServer(this);
        if (!server->listen(QHostAddress::LocalHost, 0)) {
            server->deleteLater();
            setBusy(false);
            setStatus(tr("Failed to start local OIDC callback listener"));
            return;
        }

        auto randomBase64Url = [](int bytes) {
            QByteArray raw(bytes, Qt::Uninitialized);
            for (int i = 0; i < bytes; ++i) {
                raw[i] = static_cast<char>(QRandomGenerator::global()->generate() & 0xff);
            }
            return raw.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
        };

        const QByteArray verifier = randomBase64Url(32);
        const QByteArray challenge = QCryptographicHash::hash(verifier, QCryptographicHash::Sha256)
                                         .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
        const QString state = QString::fromLatin1(randomBase64Url(16));
        const QString redirectUri = QStringLiteral("http://127.0.0.1:%1/callback").arg(server->serverPort());

        connect(server, &QTcpServer::newConnection, this, [this, server, tokenEndpoint, verifier, state, redirectUri]() {
            QTcpSocket *sock = server->nextPendingConnection();
            if (!sock) {
                return;
            }
            connect(sock, &QTcpSocket::readyRead, this, [this, sock, server, tokenEndpoint, verifier, state, redirectUri]() {
                const QByteArray reqData = sock->readAll();
                const int firstLineEnd = reqData.indexOf("\r\n");
                const QList<QByteArray> parts = reqData.left(firstLineEnd).split(' ');
                const QUrl reqUrl = (parts.size() >= 2) ? QUrl(QString::fromUtf8(parts[1])) : QUrl();
                const QUrlQuery query(reqUrl);

                const QByteArray html =
                    "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\n\r\n"
                    "<html><body><h2>Sign-in complete</h2><p>You may close this window and return to Vibe Access.</p></body></html>";
                sock->write(html);
                sock->disconnectFromHost();
                sock->deleteLater();

                if (query.queryItemValue(QStringLiteral("state")) != state) {
                    server->close();
                    server->deleteLater();
                    setBusy(false);
                    setStatus(tr("OIDC state mismatch"));
                    return;
                }
                const QString code = query.queryItemValue(QStringLiteral("code"));
                if (code.isEmpty()) {
                    server->close();
                    server->deleteLater();
                    setBusy(false);
                    setStatus(tr("OIDC authorization failed"));
                    return;
                }

                server->close();
                server->deleteLater();

                QUrlQuery form;
                form.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("authorization_code"));
                form.addQueryItem(QStringLiteral("client_id"), m_brand.oidcClientId);
                form.addQueryItem(QStringLiteral("code"), code);
                form.addQueryItem(QStringLiteral("redirect_uri"), redirectUri);
                form.addQueryItem(QStringLiteral("code_verifier"), QString::fromLatin1(verifier));

                HttpRequest tokenReq;
                tokenReq.method = "POST";
                tokenReq.url = QUrl(tokenEndpoint);
                tokenReq.setHeader(QByteArrayLiteral("Content-Type"),
                                   QByteArrayLiteral("application/x-www-form-urlencoded"));
                tokenReq.body = form.toString(QUrl::FullyEncoded).toUtf8();
                m_http.send(tokenReq, [this](const HttpResponse &tokenResp) {
                    if (tokenResp.status != 200) {
                        setBusy(false);
                        setStatus(tr("OIDC token exchange failed (%1)").arg(tokenResp.status));
                        return;
                    }
                    const QJsonObject tokObj = QJsonDocument::fromJson(tokenResp.body).object();
                    const QString accessToken = tokObj.value(QLatin1StringView("access_token")).toString();
                    if (accessToken.isEmpty()) {
                        setBusy(false);
                        setStatus(tr("OIDC response missing access_token"));
                        return;
                    }
                    m_sessionToken = accessToken;
                    m_account.setSessionToken(m_sessionToken);
                    m_account.renewStorage([this](Result<StorageCredentials> stRes) {
                        setBusy(false);
                        if (!stRes.ok()) {
                            handleApiError(stRes.error);
                            return;
                        }
                        m_storage = stRes.value;
                        m_signedIn = true;
                        persistSession();
                        emit sessionChanged();
                        setStatus(tr("Signed in with Casdoor"));
                        refresh();
                    });
                });
            });
        });

        QUrl authUrl(authEndpoint);
        QUrlQuery q;
        q.addQueryItem(QStringLiteral("client_id"), m_brand.oidcClientId);
        q.addQueryItem(QStringLiteral("response_type"), QStringLiteral("code"));
        q.addQueryItem(QStringLiteral("redirect_uri"), redirectUri);
        q.addQueryItem(QStringLiteral("scope"), QStringLiteral("openid profile email"));
        q.addQueryItem(QStringLiteral("code_challenge"), QString::fromLatin1(challenge));
        q.addQueryItem(QStringLiteral("code_challenge_method"), QStringLiteral("S256"));
        q.addQueryItem(QStringLiteral("state"), state);
        authUrl.setQuery(q);

        setStatus(tr("Waiting for browser sign-in…"));
        QDesktopServices::openUrl(authUrl);
    });
}

void AppController::signOut()
{
    if (m_signedIn && m_account.hasSession()) {
        // Fire and forget: local state is cleared even when the service is unreachable.
        m_account.logout([](ApiError) {});
    }
    clearLocalSession();
    setStatus(tr("Signed out"));
}

void AppController::install(const QString &productId)
{
    if (requiresAuth() && !m_signedIn) {
        setStatus(tr("Sign in first"));
        return;
    }
    if (m_installer->isBusy()) {
        setStatus(tr("Another install is in progress"));
        return;
    }
    const ProductInfo *product = m_catalog.findProduct(productId);
    if (!product) {
        setStatus(tr("Product not found"));
        return;
    }
    const QString hostPlatform = currentPlatformKey();
    const auto channelIt = product->channels.constFind(kChannel);
    QString platform;
    if (channelIt != product->channels.constEnd()) {
        for (const QString &candidate : candidatePlatformKeys(hostPlatform)) {
            if (channelIt->artifacts.contains(candidate)) {
                platform = candidate;
                break;
            }
        }
    }
    if (platform.isEmpty()) {
        setStatus(tr("No build for this platform"));
        return;
    }

    const ChannelInfo channel = *channelIt;
    const ArtifactInfo artifact = channel.artifacts.value(platform);
    const QString productName = product->name;

    if (!requiresAuth() && !artifact.downloadUrl.isEmpty()) {
        InstallPlan plan;
        plan.productId = productId;
        plan.version = channel.version;
        plan.channel = kChannel;
        plan.platform = platform;
        plan.kind = artifact.kind;
        plan.installType = artifact.installType;
        plan.installName = artifact.installName;
        plan.productCode = artifact.productCode;
        plan.sha256 = artifact.sha256;
        plan.size = artifact.size;

        HttpRequest request;
        request.url = QUrl(artifact.downloadUrl);
        setBusy(true);
        setStatus(tr("Downloading %1 %2…").arg(productName, channel.version));
        m_model->setProgress(productId, 0.0);
        m_installer->install(plan, request);
        return;
    }

    const bool isOss = (m_storage.provider == QLatin1StringView("aliyun-oss"));
    const bool isDirect = (m_storage.provider == QLatin1StringView("direct")
                           || m_storage.provider == QLatin1StringView("http")
                           || m_storage.provider == QLatin1StringView("memory"));
    if (!isOss && !isDirect) {
        setStatus(tr("This storage provider is not supported by this client yet"));
        return;
    }

    withFreshStorage([this, productId, productName, channel, artifact, platform, isOss](bool ok) {
        if (!ok) {
            return;
        }
        QString endpoint = m_storage.endpoint.isEmpty() ? m_brand.storageUrl : m_storage.endpoint;
        if (endpoint.isEmpty() && !isOss) {
            endpoint = m_brand.accountUrl;
        }
        if (endpoint.isEmpty() || (isOss && m_storage.bucket.isEmpty())) {
            setStatus(tr("Storage is not configured"));
            return;
        }

        InstallPlan plan;
        plan.productId = productId;
        plan.version = channel.version;
        plan.channel = kChannel;
        plan.platform = platform;
        plan.kind = artifact.kind;
        plan.installType = artifact.installType;
        plan.installName = artifact.installName;
        plan.productCode = artifact.productCode;
        plan.sha256 = artifact.sha256;
        plan.size = artifact.size;

        HttpRequest request;
        if (isOss) {
            request.url = ossObjectUrl(endpoint, m_storage.bucket, artifact.key);
            const OssCredentials credentials{m_storage.accessKeyId, m_storage.secretAccessKey, m_storage.sessionToken};
            signOssRequest(request, credentials, m_storage.bucket, artifact.key, QDateTime::currentDateTimeUtc());
        } else {
            QString base = endpoint;
            while (base.endsWith(QLatin1Char('/'))) {
                base.chop(1);
            }
            QString key = artifact.key;
            while (key.startsWith(QLatin1Char('/'))) {
                key.remove(0, 1);
            }
            request.url = QUrl(base + QLatin1Char('/') + key);
        }

        setBusy(true);
        m_model->setProgress(productId, 0.0);
        setStatus(tr("Downloading %1…").arg(productName));
        m_installer->install(plan, request);
    });
}

void AppController::setBootstrapOverride(const QString &url)
{
    const QString trimmed = url.trimmed();
    if (trimmed.isEmpty()) {
        m_settings.remove(kBootstrapSetting);
    } else if (isWebUrl(trimmed)) {
        m_settings.setValue(kBootstrapSetting, trimmed);
    } else {
        setStatus(tr("Bootstrap URL must be an http or https address"));
        return;
    }
    emit settingsChanged();
    refresh();
}

void AppController::setRuntimeBootstrapOverride(const QString &url)
{
    const QString trimmed = url.trimmed();
    if (trimmed.isEmpty() || isWebUrl(trimmed)) {
        m_runtimeBootstrapOverride = trimmed;
        emit settingsChanged();
    } else {
        setStatus(tr("Bootstrap URL must be an http or https address"));
    }
}

void AppController::queueInstall(const QString &productId, bool quitAfterInstall)
{
    m_pendingInstallProductId = productId.trimmed();
    m_quitAfterPendingInstall = quitAfterInstall;
}

void AppController::maybeRunPendingInstall()
{
    if (m_pendingInstallProductId.isEmpty()) {
        return;
    }
    if (requiresAuth() && !m_signedIn) {
        setStatus(tr("Sign in first to install %1").arg(m_pendingInstallProductId));
        return;
    }
    const QString productId = m_pendingInstallProductId;
    m_pendingInstallProductId.clear();
    m_activeInstallFromCli = m_quitAfterPendingInstall;
    install(productId);
    if (!m_installer->isBusy() && m_activeInstallFromCli) {
        m_activeInstallFromCli = false;
        QCoreApplication::exit(1);
    }
}

void AppController::rebuildCatalog()
{
    m_model->rebuild(m_catalog, kChannel, currentPlatformKey(), m_receipts);
}

void AppController::handleApiError(const ApiError &error)
{
    if (error.code == QLatin1StringView("invalid_token")) {
        clearLocalSession();
        setStatus(tr("Your session has expired. Sign in again."));
        return;
    }
    setStatus(describeError(error));
}

QString AppController::describeError(const ApiError &error) const
{
    if (error.code == QLatin1StringView("invalid_credentials")) {
        return tr("Email or password is incorrect");
    }
    if (error.code == QLatin1StringView("rate_limited")) {
        return tr("Too many attempts. Try again later.");
    }
    if (error.code == QLatin1StringView("network")) {
        return tr("Cannot reach the account service");
    }
    if (error.code == QLatin1StringView("forbidden")) {
        return tr("Your account is not allowed to do that");
    }
    return tr("Request failed (%1)").arg(error.code);
}

void AppController::setBusy(bool busy)
{
    if (m_busy != busy) {
        m_busy = busy;
        emit busyChanged();
    }
}

void AppController::setStatus(const QString &text)
{
    m_status = text;
    emit statusChanged();
}

QString AppController::dataPath(const QString &relative) const
{
    return QDir(m_dataDir).filePath(relative);
}

}  // namespace vibe
