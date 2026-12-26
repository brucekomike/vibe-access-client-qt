#pragma once

#include "accountclient.h"
#include "applocale.h"
#include "brand.h"
#include "catalog.h"
#include "catalogmodel.h"
#include "downloadoptions.h"
#include "http.h"
#include "indexverifier.h"
#include "installer.h"
#include "receipts.h"
#include "secretstore.h"

#include <QObject>
#include <QSettings>
#include <QTimer>
#include <QVariantMap>

#include <functional>
#include <memory>

namespace vibe {

class AppController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY sessionChanged)
    Q_PROPERTY(QString userEmail READ userEmail NOTIFY sessionChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(QVariantMap brand READ brand NOTIFY brandChanged)
    Q_PROPERTY(bool accountConfigured READ accountConfigured NOTIFY brandChanged)
    Q_PROPERTY(bool requiresAuth READ requiresAuth NOTIFY brandChanged)
    Q_PROPERTY(QString bootstrapUrl READ bootstrapUrl NOTIFY settingsChanged)
    Q_PROPERTY(QVariantMap downloadOptions READ downloadOptions NOTIFY downloadOptionsChanged)
    Q_PROPERTY(CatalogModel *catalog READ catalog CONSTANT)
    Q_PROPERTY(AppLocale *locale READ locale CONSTANT)

public:
    explicit AppController(QObject *parent = nullptr);

    // Loads the session and cached data, then refreshes. Call once after the QML engine is ready.
    void start();

    bool signedIn() const { return m_signedIn; }
    QString userEmail() const { return m_userEmail; }
    bool busy() const { return m_busy; }
    QString statusText() const { return m_status; }
    QVariantMap brand() const { return m_brand.toVariantMap(); }
    bool accountConfigured() const { return !m_account.baseUrl().isEmpty(); }
    bool requiresAuth() const { return m_brand.requiresAuth; }
    QString bootstrapUrl() const;
    QVariantMap downloadOptions() const { return m_downloadOptions.toVariantMap(); }
    CatalogModel *catalog() const { return m_model; }
    AppLocale *locale() { return &m_locale; }

    Q_INVOKABLE void signIn(const QString &email, const QString &password);
    Q_INVOKABLE void signInWithOidc();
    Q_INVOKABLE void signOut();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void install(const QString &productId);
    Q_INVOKABLE void setBootstrapOverride(const QString &url);
    Q_INVOKABLE bool saveDownloadOptions(const QString &downloadDir, const QString &mirrorMode,
                                         const QString &customMirrorPrefix, bool autoInstall,
                                         bool fallbackToBrowser, const QString &watchDir = QString());
    Q_INVOKABLE void resetDownloadOptions();
    Q_INVOKABLE void openDownloadInBrowser(const QString &productId);
    Q_INVOKABLE void openUrlInBrowser(const QString &url);
    Q_INVOKABLE void openDownloadDirectory();
    Q_INVOKABLE void openWatchDirectory();
    Q_INVOKABLE QString resolveProductDownloadUrl(const QString &productId) const;
    Q_INVOKABLE QString previewMirrorUrl(const QString &mirrorMode, const QString &customMirrorPrefix) const;
    Q_INVOKABLE QString formatBytes(qint64 bytes) const;

    // Non-persistent runtime bootstrap URL override (used by --bootstrap CLI flag).
    void setRuntimeBootstrapOverride(const QString &url);
    // Queues a product install once brand + catalog finish loading and auth allows it.
    void queueInstall(const QString &productId, bool quitAfterInstall = false);

signals:
    void sessionChanged();
    void busyChanged();
    void statusChanged();
    void brandChanged();
    void settingsChanged();
    void downloadOptionsChanged();
    void errorOccurred(const QString &message, const QString &fallbackUrl);

private:
    void loadSession();
    void persistSession();
    void clearLocalSession();
    void loadBrandCache();
    void applyBrand(const BrandDocument &brand);
    void fetchBrand();
    void refreshIndex();
    void fetchIndex();
    void finishRefresh();
    void renewStorage(std::function<void(bool)> next);
    void withFreshStorage(std::function<void(bool)> next);
    void loadCachedCatalog();
    bool applyIndex(const IndexResponse &response);
    void rebuildCatalog();
    void maybeRunPendingInstall();
    void scanWatchFolder();
    void handleApiError(const ApiError &error);
    QString describeError(const ApiError &error) const;
    void setBusy(bool busy);
    void setStatus(const QString &text);
    void setStatusKey(const QString &key, const QStringList &args = {});
    void applyDownloadOptionsToInstaller();
    QString rawDownloadUrlForProduct(const QString &productId) const;
    QString dataPath(const QString &relative) const;

    QtHttpTransport m_http;
    AccountClient m_account;
    std::unique_ptr<SecretStore> m_secrets;
    ReceiptStore m_receipts;
    IndexVerifier m_verifier;
    CatalogModel *m_model = nullptr;
    Installer *m_installer = nullptr;
    QTimer m_timer;
    QSettings m_settings;
    AppLocale m_locale;
    DownloadOptions m_downloadOptions;
    QString m_dataDir;

    BrandDocument m_brand;
    CatalogDoc m_catalog;
    QString m_indexEtag;
    StorageCredentials m_storage;
    QString m_sessionToken;
    QString m_userEmail;
    bool m_signedIn = false;
    bool m_busy = false;
    bool m_refreshing = false;
    QString m_status;
    QString m_statusKey;
    QStringList m_statusArgs;
    QString m_runtimeBootstrapOverride;
    QString m_pendingInstallProductId;
    bool m_quitAfterPendingInstall = false;
    bool m_activeInstallFromCli = false;
    QString m_activeDownloadUrl;
};

}  // namespace vibe
