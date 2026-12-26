#include "applocale.h"

namespace vibe {

namespace {

const QString kLanguageSettingKey = QStringLiteral("language");

QHash<QString, QString> englishTable()
{
    return {
        // Navigation & chrome
        {QStringLiteral("tabProducts"), QStringLiteral("Products")},
        {QStringLiteral("tabSettings"), QStringLiteral("Settings")},
        {QStringLiteral("btnRefresh"), QStringLiteral("Refresh")},
        {QStringLiteral("btnDownloadOptions"), QStringLiteral("Download Options")},
        {QStringLiteral("langEn"), QStringLiteral("EN")},
        {QStringLiteral("langZh"), QStringLiteral("简体中文")},

        // Catalog page
        {QStringLiteral("btnInstall"), QStringLiteral("Install")},
        {QStringLiteral("btnUpdate"), QStringLiteral("Update")},
        {QStringLiteral("btnDownload"), QStringLiteral("Download")},
        {QStringLiteral("btnReinstall"), QStringLiteral("Reinstall")},
        {QStringLiteral("btnBrowser"), QStringLiteral("Browser")},
        {QStringLiteral("labelUpToDate"), QStringLiteral("Up to date")},
        {QStringLiteral("labelUnavailable"), QStringLiteral("Not available here")},
        {QStringLiteral("labelInstalledNone"), QStringLiteral("none")},
        {QStringLiteral("channelInstalledMeta"), QStringLiteral("Channel %1 · Installed %2")},
        {QStringLiteral("emptyCatalog"), QStringLiteral("No products to show yet")},
        {QStringLiteral("emptyCatalogHint"), QStringLiteral("Click Refresh to reload the catalog or check Download Options.")},

        // Download options dialog
        {QStringLiteral("dlgDownloadTitle"), QStringLiteral("Download Options")},
        {QStringLiteral("labelDownloadDir"), QStringLiteral("Download directory")},
        {QStringLiteral("labelWatchDir"), QStringLiteral("Incoming / watch folder")},
        {QStringLiteral("btnOpenFolder"), QStringLiteral("Open folder")},
        {QStringLiteral("labelMirror"), QStringLiteral("Download mirror / proxy (China acceleration)")},
        {QStringLiteral("mirrorDirect"), QStringLiteral("Direct (GitHub)")},
        {QStringLiteral("mirrorGhProxyNet"), QStringLiteral("ghproxy.net mirror")},
        {QStringLiteral("mirrorGhProxyCom"), QStringLiteral("gh-proxy.com mirror")},
        {QStringLiteral("mirrorCustom"), QStringLiteral("Custom proxy prefix")},
        {QStringLiteral("labelCustomMirror"), QStringLiteral("Custom mirror prefix URL")},
        {QStringLiteral("placeholderCustomMirror"), QStringLiteral("https://your-mirror.example.com/")},
        {QStringLiteral("labelMirrorPreview"), QStringLiteral("Resolved URL preview:")},
        {QStringLiteral("checkAutoInstall"), QStringLiteral("Automatically install after download and verification")},
        {QStringLiteral("checkFallbackBrowser"), QStringLiteral("Offer manual browser download if in-app download fails")},
        {QStringLiteral("btnSave"), QStringLiteral("Save")},
        {QStringLiteral("btnCancel"), QStringLiteral("Cancel")},
        {QStringLiteral("btnResetDefaults"), QStringLiteral("Reset to defaults")},

        // Settings page
        {QStringLiteral("settingsTitle"), QStringLiteral("Settings")},
        {QStringLiteral("labelLanguage"), QStringLiteral("Language")},
        {QStringLiteral("labelDownloadSummary"), QStringLiteral("Downloads & Mirror")},
        {QStringLiteral("downloadSummaryValue"), QStringLiteral("Folder: %1 · Mirror: %2 · Auto-install: %3")},
        {QStringLiteral("labelYes"), QStringLiteral("On")},
        {QStringLiteral("labelNo"), QStringLiteral("Off")},
        {QStringLiteral("labelBootstrapUrl"), QStringLiteral("Bootstrap URL (branding)")},
        {QStringLiteral("btnSaveAndRefresh"), QStringLiteral("Save and refresh")},
        {QStringLiteral("btnResetToDefault"), QStringLiteral("Reset to default")},
        {QStringLiteral("labelVendor"), QStringLiteral("Vendor: %1")},
        {QStringLiteral("labelSupport"), QStringLiteral("Support: %1")},
        {QStringLiteral("btnSignOut"), QStringLiteral("Sign out")},

        // Sign-in page
        {QStringLiteral("btnSignInOidc"), QStringLiteral("Sign in with Casdoor (Browser)")},
        {QStringLiteral("placeholderEmail"), QStringLiteral("Email")},
        {QStringLiteral("placeholderPassword"), QStringLiteral("Password")},
        {QStringLiteral("btnSignIn"), QStringLiteral("Sign in")},

        // Error dialog
        {QStringLiteral("dlgErrorTitle"), QStringLiteral("Download / Install Notice")},
        {QStringLiteral("btnOpenInBrowser"), QStringLiteral("Open in Browser")},
        {QStringLiteral("btnClose"), QStringLiteral("Close")},

        // Status messages
        {QStringLiteral("statusReady"), QStringLiteral("Ready")},
        {QStringLiteral("statusInstalled"), QStringLiteral("Installed %1")},
        {QStringLiteral("statusDownloaded"), QStringLiteral("Downloaded %1 to %2")},
        {QStringLiteral("statusDownloading"), QStringLiteral("Downloading %1 %2…")},
        {QStringLiteral("statusDownloadingShort"), QStringLiteral("Downloading %1…")},
        {QStringLiteral("statusCatalogUpToDate"), QStringLiteral("Catalog is up to date")},
        {QStringLiteral("statusCatalogUpdated"), QStringLiteral("Catalog updated")},
        {QStringLiteral("statusCatalogFetchFailed"), QStringLiteral("Failed to fetch catalog (%1)")},
        {QStringLiteral("statusNoTrustedKey"), QStringLiteral("No trusted catalog key is configured")},
        {QStringLiteral("statusBadSignature"), QStringLiteral("Catalog signature check failed; the previous catalog is kept")},
        {QStringLiteral("statusCachedCatalog"), QStringLiteral("Showing cached catalog")},
        {QStringLiteral("statusLastVerifiedCatalog"), QStringLiteral("Showing the last verified catalog")},
        {QStringLiteral("statusAccountNotConfigured"), QStringLiteral("The account service is not configured")},
        {QStringLiteral("statusSigningIn"), QStringLiteral("Signing in…")},
        {QStringLiteral("statusSignedIn"), QStringLiteral("Signed in")},
        {QStringLiteral("statusSignedInCasdoor"), QStringLiteral("Signed in with Casdoor")},
        {QStringLiteral("statusSignedOut"), QStringLiteral("Signed out")},
        {QStringLiteral("statusOidcNotConfigured"), QStringLiteral("OIDC is not configured in brand.json")},
        {QStringLiteral("statusOidcDiscovering"), QStringLiteral("Discovering OIDC endpoints…")},
        {QStringLiteral("statusOidcDiscoveryFailed"), QStringLiteral("OIDC discovery failed")},
        {QStringLiteral("statusOidcMissingEndpoints"), QStringLiteral("OIDC discovery missing endpoints")},
        {QStringLiteral("statusOidcListenerFailed"), QStringLiteral("Failed to start local OIDC callback listener")},
        {QStringLiteral("statusOidcStateMismatch"), QStringLiteral("OIDC state mismatch")},
        {QStringLiteral("statusOidcAuthFailed"), QStringLiteral("OIDC authorization failed")},
        {QStringLiteral("statusOidcTokenFailed"), QStringLiteral("OIDC token exchange failed (%1)")},
        {QStringLiteral("statusOidcMissingToken"), QStringLiteral("OIDC response missing access_token")},
        {QStringLiteral("statusOidcWaiting"), QStringLiteral("Waiting for browser sign-in…")},
        {QStringLiteral("statusSignInFirst"), QStringLiteral("Sign in first")},
        {QStringLiteral("statusSignInFirstInstall"), QStringLiteral("Sign in first to install %1")},
        {QStringLiteral("statusAnotherInstall"), QStringLiteral("Another install is in progress")},
        {QStringLiteral("statusProductNotFound"), QStringLiteral("Product not found")},
        {QStringLiteral("statusNoPlatformBuild"), QStringLiteral("No build for this platform")},
        {QStringLiteral("statusUnsupportedStorage"), QStringLiteral("This storage provider is not supported by this client yet")},
        {QStringLiteral("statusStorageNotConfigured"), QStringLiteral("Storage is not configured")},
        {QStringLiteral("statusBootstrapInvalid"), QStringLiteral("Bootstrap URL must be an http or https address")},
        {QStringLiteral("statusMirrorInvalid"), QStringLiteral("Custom mirror prefix must be an http or https address")},
        {QStringLiteral("statusDownloadOptionsSaved"), QStringLiteral("Download options saved")},
        {QStringLiteral("statusDetectedMoved"), QStringLiteral("Detected and moved %1 to storage")},
        {QStringLiteral("statusDetectedAndInstalling"), QStringLiteral("Detected %1, launching installer…")},
        {QStringLiteral("statusDetectedSkipInstalled"), QStringLiteral("Detected %1 (%2 is already installed)")},
        {QStringLiteral("statusDownloadOptionsReset"), QStringLiteral("Download options reset to defaults")},
        {QStringLiteral("statusOpenedInBrowser"), QStringLiteral("Opened download URL in browser")},
        {QStringLiteral("statusNoDownloadUrl"), QStringLiteral("No direct download URL available for this product")},
        {QStringLiteral("statusSessionExpired"), QStringLiteral("Your session has expired. Sign in again.")},
        {QStringLiteral("statusInvalidCredentials"), QStringLiteral("Email or password is incorrect")},
        {QStringLiteral("statusRateLimited"), QStringLiteral("Too many attempts. Try again later.")},
        {QStringLiteral("statusNetworkError"), QStringLiteral("Cannot reach the account service")},
        {QStringLiteral("statusForbidden"), QStringLiteral("Your account is not allowed to do that")},
        {QStringLiteral("statusRequestFailed"), QStringLiteral("Request failed (%1)")},
    };
}

QHash<QString, QString> chineseTable()
{
    return {
        // Navigation & chrome
        {QStringLiteral("tabProducts"), QStringLiteral("产品")},
        {QStringLiteral("tabSettings"), QStringLiteral("设置")},
        {QStringLiteral("btnRefresh"), QStringLiteral("刷新")},
        {QStringLiteral("btnDownloadOptions"), QStringLiteral("下载设置")},
        {QStringLiteral("langEn"), QStringLiteral("EN")},
        {QStringLiteral("langZh"), QStringLiteral("简体中文")},

        // Catalog page
        {QStringLiteral("btnInstall"), QStringLiteral("安装")},
        {QStringLiteral("btnUpdate"), QStringLiteral("更新")},
        {QStringLiteral("btnDownload"), QStringLiteral("下载")},
        {QStringLiteral("btnReinstall"), QStringLiteral("重装")},
        {QStringLiteral("btnBrowser"), QStringLiteral("网页下载")},
        {QStringLiteral("labelUpToDate"), QStringLiteral("已是最新")},
        {QStringLiteral("labelUnavailable"), QStringLiteral("暂不支持此系统")},
        {QStringLiteral("labelInstalledNone"), QStringLiteral("未安装")},
        {QStringLiteral("channelInstalledMeta"), QStringLiteral("版本 %1 · 当前 %2")},
        {QStringLiteral("emptyCatalog"), QStringLiteral("还没有可展示的产品")},
        {QStringLiteral("emptyCatalogHint"), QStringLiteral("点一下刷新，或检查下载设置。")},

        // Download options dialog
        {QStringLiteral("dlgDownloadTitle"), QStringLiteral("下载设置")},
        {QStringLiteral("labelDownloadDir"), QStringLiteral("保存到")},
        {QStringLiteral("labelWatchDir"), QStringLiteral("监控下载目录")},
        {QStringLiteral("btnOpenFolder"), QStringLiteral("打开目录")},
        {QStringLiteral("labelMirror"), QStringLiteral("下载加速镜像")},
        {QStringLiteral("mirrorDirect"), QStringLiteral("直连 GitHub")},
        {QStringLiteral("mirrorGhProxyNet"), QStringLiteral("ghproxy.net")},
        {QStringLiteral("mirrorGhProxyCom"), QStringLiteral("gh-proxy.com")},
        {QStringLiteral("mirrorCustom"), QStringLiteral("自定义镜像")},
        {QStringLiteral("labelCustomMirror"), QStringLiteral("镜像前缀地址")},
        {QStringLiteral("placeholderCustomMirror"), QStringLiteral("https://your-mirror.example.com/")},
        {QStringLiteral("labelMirrorPreview"), QStringLiteral("实际下载地址")},
        {QStringLiteral("checkAutoInstall"), QStringLiteral("下载校验后自动安装")},
        {QStringLiteral("checkFallbackBrowser"), QStringLiteral("下载失败时引导用浏览器下载")},
        {QStringLiteral("btnSave"), QStringLiteral("保存")},
        {QStringLiteral("btnCancel"), QStringLiteral("取消")},
        {QStringLiteral("btnResetDefaults"), QStringLiteral("还原默认")},

        // Settings page
        {QStringLiteral("settingsTitle"), QStringLiteral("设置")},
        {QStringLiteral("labelLanguage"), QStringLiteral("语言")},
        {QStringLiteral("labelDownloadSummary"), QStringLiteral("下载与加速")},
        {QStringLiteral("downloadSummaryValue"), QStringLiteral("位置：%1 · 加速：%2 · 自动安装：%3")},
        {QStringLiteral("labelYes"), QStringLiteral("开")},
        {QStringLiteral("labelNo"), QStringLiteral("关")},
        {QStringLiteral("labelBootstrapUrl"), QStringLiteral("品牌配置地址")},
        {QStringLiteral("btnSaveAndRefresh"), QStringLiteral("应用并刷新")},
        {QStringLiteral("btnResetToDefault"), QStringLiteral("还原默认")},
        {QStringLiteral("labelVendor"), QStringLiteral("开发者：%1")},
        {QStringLiteral("labelSupport"), QStringLiteral("联系支持：%1")},
        {QStringLiteral("btnSignOut"), QStringLiteral("退出登录")},

        // Sign-in page
        {QStringLiteral("btnSignInOidc"), QStringLiteral("用浏览器通过 Casdoor 登录")},
        {QStringLiteral("placeholderEmail"), QStringLiteral("邮箱")},
        {QStringLiteral("placeholderPassword"), QStringLiteral("密码")},
        {QStringLiteral("btnSignIn"), QStringLiteral("登录")},

        // Error dialog
        {QStringLiteral("dlgErrorTitle"), QStringLiteral("操作未完成")},
        {QStringLiteral("btnOpenInBrowser"), QStringLiteral("去浏览器下载")},
        {QStringLiteral("btnClose"), QStringLiteral("知道了")},

        // Status messages
        {QStringLiteral("statusReady"), QStringLiteral("就绪")},
        {QStringLiteral("statusInstalled"), QStringLiteral("已安装 %1")},
        {QStringLiteral("statusDownloaded"), QStringLiteral("已下载 %1 到 %2")},
        {QStringLiteral("statusDownloading"), QStringLiteral("正在下载 %1 %2…")},
        {QStringLiteral("statusDownloadingShort"), QStringLiteral("正在下载 %1…")},
        {QStringLiteral("statusCatalogUpToDate"), QStringLiteral("已经是最新列表了")},
        {QStringLiteral("statusCatalogUpdated"), QStringLiteral("列表已更新")},
        {QStringLiteral("statusCatalogFetchFailed"), QStringLiteral("拉取列表失败（%1）")},
        {QStringLiteral("statusNoTrustedKey"), QStringLiteral("还没配置列表签名公钥")},
        {QStringLiteral("statusBadSignature"), QStringLiteral("列表签名无效，已继续使用旧列表")},
        {QStringLiteral("statusCachedCatalog"), QStringLiteral("当前显示本地缓存")},
        {QStringLiteral("statusLastVerifiedCatalog"), QStringLiteral("当前显示上次验证的列表")},
        {QStringLiteral("statusAccountNotConfigured"), QStringLiteral("还没配置账号服务")},
        {QStringLiteral("statusSigningIn"), QStringLiteral("正在登录…")},
        {QStringLiteral("statusSignedIn"), QStringLiteral("已登录")},
        {QStringLiteral("statusSignedInCasdoor"), QStringLiteral("已通过 Casdoor 登录")},
        {QStringLiteral("statusSignedOut"), QStringLiteral("已退出登录")},
        {QStringLiteral("statusOidcNotConfigured"), QStringLiteral("品牌配置里没有启用 OIDC")},
        {QStringLiteral("statusOidcDiscovering"), QStringLiteral("正在获取登录配置…")},
        {QStringLiteral("statusOidcDiscoveryFailed"), QStringLiteral("获取登录配置失败")},
        {QStringLiteral("statusOidcMissingEndpoints"), QStringLiteral("登录配置不完整")},
        {QStringLiteral("statusOidcListenerFailed"), QStringLiteral("本地登录回调启动失败")},
        {QStringLiteral("statusOidcStateMismatch"), QStringLiteral("登录校验未通过，请重试")},
        {QStringLiteral("statusOidcAuthFailed"), QStringLiteral("浏览器授权失败")},
        {QStringLiteral("statusOidcTokenFailed"), QStringLiteral("获取登录凭证失败（%1）")},
        {QStringLiteral("statusOidcMissingToken"), QStringLiteral("登录凭证缺失，请重试")},
        {QStringLiteral("statusOidcWaiting"), QStringLiteral("请在浏览器中完成登录…")},
        {QStringLiteral("statusSignInFirst"), QStringLiteral("登录后再试")},
        {QStringLiteral("statusSignInFirstInstall"), QStringLiteral("请先登录，再安装 %1")},
        {QStringLiteral("statusAnotherInstall"), QStringLiteral("正在安装其他内容，请稍候")},
        {QStringLiteral("statusProductNotFound"), QStringLiteral("找不到这个产品")},
        {QStringLiteral("statusNoPlatformBuild"), QStringLiteral("暂不支持当前系统")},
        {QStringLiteral("statusUnsupportedStorage"), QStringLiteral("暂不支持这个下载源")},
        {QStringLiteral("statusStorageNotConfigured"), QStringLiteral("下载源还没配置")},
        {QStringLiteral("statusBootstrapInvalid"), QStringLiteral("配置地址需以 http:// 或 https:// 开头")},
        {QStringLiteral("statusMirrorInvalid"), QStringLiteral("镜像前缀需以 http:// 或 https:// 开头")},
        {QStringLiteral("statusDownloadOptionsSaved"), QStringLiteral("下载设置已保存")},
        {QStringLiteral("statusDetectedMoved"), QStringLiteral("已检测到 %1，并移至保存目录")},
        {QStringLiteral("statusDetectedAndInstalling"), QStringLiteral("已检测到 %1，正在启动安装…")},
        {QStringLiteral("statusDetectedSkipInstalled"), QStringLiteral("已检测到 %1（当前已安装 %2）")},
        {QStringLiteral("statusDownloadOptionsReset"), QStringLiteral("已还原默认下载设置")},
        {QStringLiteral("statusOpenedInBrowser"), QStringLiteral("已在浏览器打开下载页")},
        {QStringLiteral("statusNoDownloadUrl"), QStringLiteral("暂无直接下载链接")},
        {QStringLiteral("statusSessionExpired"), QStringLiteral("登录已过期，请重新登录")},
        {QStringLiteral("statusInvalidCredentials"), QStringLiteral("邮箱或密码不对")},
        {QStringLiteral("statusRateLimited"), QStringLiteral("操作太频繁，稍后再试")},
        {QStringLiteral("statusNetworkError"), QStringLiteral("连不上账号服务")},
        {QStringLiteral("statusForbidden"), QStringLiteral("当前账号没有权限")},
        {QStringLiteral("statusRequestFailed"), QStringLiteral("请求出错（%1）")},
    };
}

}  // namespace

AppLocale::AppLocale(QSettings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    if (m_settings) {
        m_language = normalizeLanguage(m_settings->value(kLanguageSettingKey, QStringLiteral("en")).toString());
    }
}

QString AppLocale::normalizeLanguage(const QString &language)
{
    const QString lower = language.trimmed().toLower();
    if (lower == QLatin1StringView("zh-cn") || lower == QLatin1StringView("zh_cn")
        || lower == QLatin1StringView("zh") || lower == QLatin1StringView("cn")) {
        return QStringLiteral("zh-CN");
    }
    return QStringLiteral("en");
}

QStringList AppLocale::allKeys()
{
    return englishTable().keys();
}

QHash<QString, QString> AppLocale::tableFor(const QString &language)
{
    return normalizeLanguage(language) == QLatin1StringView("zh-CN") ? chineseTable() : englishTable();
}

QVariantMap AppLocale::strings() const
{
    const QHash<QString, QString> table = tableFor(m_language);
    QVariantMap map;
    for (auto it = table.constBegin(); it != table.constEnd(); ++it) {
        map.insert(it.key(), it.value());
    }
    return map;
}

void AppLocale::setLanguage(const QString &language)
{
    const QString normalized = normalizeLanguage(language);
    if (m_language == normalized) {
        return;
    }
    m_language = normalized;
    if (m_settings) {
        m_settings->setValue(kLanguageSettingKey, m_language);
    }
    emit languageChanged();
}

void AppLocale::toggle()
{
    setLanguage(isChinese() ? QStringLiteral("en") : QStringLiteral("zh-CN"));
}

QString AppLocale::t(const QString &key) const
{
    const QHash<QString, QString> table = tableFor(m_language);
    const auto it = table.constFind(key);
    if (it != table.constEnd()) {
        return it.value();
    }
    const QHash<QString, QString> fallback = englishTable();
    return fallback.value(key, key);
}

QString AppLocale::format(const QString &key, const QStringList &args) const
{
    QString result = t(key);
    for (const QString &arg : args) {
        result = result.arg(arg);
    }
    return result;
}

}  // namespace vibe
