#include "appcontroller.h"

#include "ossv1.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QUrl>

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
}

void AppController::refreshIndex()
{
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
    if (!m_signedIn) {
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
    const QString platform = currentPlatformKey();
    const auto channelIt = product->channels.constFind(kChannel);
    if (channelIt == product->channels.constEnd() || !channelIt->artifacts.contains(platform)) {
        setStatus(tr("No build for this platform"));
        return;
    }
    if (m_storage.provider != QLatin1StringView("aliyun-oss")) {
        setStatus(tr("This storage provider is not supported by this client yet"));
        return;
    }

    const ChannelInfo channel = *channelIt;
    const ArtifactInfo artifact = channel.artifacts.value(platform);
    const QString productName = product->name;

    withFreshStorage([this, productId, productName, channel, artifact, platform](bool ok) {
        if (!ok) {
            return;
        }
        const QString endpoint = m_storage.endpoint.isEmpty() ? m_brand.storageUrl : m_storage.endpoint;
        if (endpoint.isEmpty() || m_storage.bucket.isEmpty()) {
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
        request.url = ossObjectUrl(endpoint, m_storage.bucket, artifact.key);
        const OssCredentials credentials{m_storage.accessKeyId, m_storage.secretAccessKey, m_storage.sessionToken};
        signOssRequest(request, credentials, m_storage.bucket, artifact.key, QDateTime::currentDateTimeUtc());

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
