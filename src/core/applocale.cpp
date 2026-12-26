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
        {QStringLiteral("btnDownloadOptions"), QStringLiteral("下载选项")},
        {QStringLiteral("langEn"), QStringLiteral("EN")},
        {QStringLiteral("langZh"), QStringLiteral("简体中文")},

        // Catalog page
        {QStringLiteral("btnInstall"), QStringLiteral("安装")},
        {QStringLiteral("btnUpdate"), QStringLiteral("更新")},
        {QStringLiteral("btnDownload"), QStringLiteral("下载")},
        {QStringLiteral("btnReinstall"), QStringLiteral("重新安装")},
        {QStringLiteral("btnBrowser"), QStringLiteral("浏览器下载")},
        {QStringLiteral("labelUpToDate"), QStringLiteral("已是最新")},
        {QStringLiteral("labelUnavailable"), QStringLiteral("当前平台暂无版本")},
        {QStringLiteral("labelInstalledNone"), QStringLiteral("未安装")},
        {QStringLiteral("channelInstalledMeta"), QStringLiteral("通道 %1 · 已安装 %2")},
        {QStringLiteral("emptyCatalog"), QStringLiteral("暂无可显示的产品")},
        {QStringLiteral("emptyCatalogHint"), QStringLiteral("点击“刷新”重新加载目录，或检查“下载选项”。")},

        // Download options dialog
        {QStringLiteral("dlgDownloadTitle"), QStringLiteral("下载选项")},
        {QStringLiteral("labelDownloadDir"), QStringLiteral("下载目录")},
        {QStringLiteral("btnOpenFolder"), QStringLiteral("打开文件夹")},
        {QStringLiteral("labelMirror"), QStringLiteral("下载镜像 / 代理（国内加速）")},
        {QStringLiteral("mirrorDirect"), QStringLiteral("直连（GitHub）")},
        {QStringLiteral("mirrorGhProxyNet"), QStringLiteral("ghproxy.net 镜像")},
        {QStringLiteral("mirrorGhProxyCom"), QStringLiteral("gh-proxy.com 镜像")},
        {QStringLiteral("mirrorCustom"), QStringLiteral("自定义代理前缀")},
        {QStringLiteral("labelCustomMirror"), QStringLiteral("自定义镜像前缀 URL")},
        {QStringLiteral("placeholderCustomMirror"), QStringLiteral("https://your-mirror.example.com/")},
        {QStringLiteral("labelMirrorPreview"), QStringLiteral("解析后 URL 预览：")},
        {QStringLiteral("checkAutoInstall"), QStringLiteral("下载并校验完成后自动安装")},
        {QStringLiteral("checkFallbackBrowser"), QStringLiteral("应用内下载失败时提供浏览器手动下载")},
        {QStringLiteral("btnSave"), QStringLiteral("保存")},
        {QStringLiteral("btnCancel"), QStringLiteral("取消")},
        {QStringLiteral("btnResetDefaults"), QStringLiteral("恢复默认")},

        // Settings page
        {QStringLiteral("settingsTitle"), QStringLiteral("设置")},
        {QStringLiteral("labelLanguage"), QStringLiteral("界面语言")},
        {QStringLiteral("labelDownloadSummary"), QStringLiteral("下载与镜像")},
        {QStringLiteral("downloadSummaryValue"), QStringLiteral("目录：%1 · 镜像：%2 · 自动安装：%3")},
        {QStringLiteral("labelYes"), QStringLiteral("开启")},
        {QStringLiteral("labelNo"), QStringLiteral("关闭")},
        {QStringLiteral("labelBootstrapUrl"), QStringLiteral("Bootstrap 地址（品牌配置）")},
        {QStringLiteral("btnSaveAndRefresh"), QStringLiteral("保存并刷新")},
        {QStringLiteral("btnResetToDefault"), QStringLiteral("恢复默认")},
        {QStringLiteral("labelVendor"), QStringLiteral("厂商：%1")},
        {QStringLiteral("labelSupport"), QStringLiteral("支持：%1")},
        {QStringLiteral("btnSignOut"), QStringLiteral("退出登录")},

        // Sign-in page
        {QStringLiteral("btnSignInOidc"), QStringLiteral("使用 Casdoor 登录（浏览器）")},
        {QStringLiteral("placeholderEmail"), QStringLiteral("邮箱")},
        {QStringLiteral("placeholderPassword"), QStringLiteral("密码")},
        {QStringLiteral("btnSignIn"), QStringLiteral("登录")},

        // Error dialog
        {QStringLiteral("dlgErrorTitle"), QStringLiteral("下载 / 安装提示")},
        {QStringLiteral("btnOpenInBrowser"), QStringLiteral("在浏览器中打开")},
        {QStringLiteral("btnClose"), QStringLiteral("关闭")},

        // Status messages
        {QStringLiteral("statusReady"), QStringLiteral("就绪")},
        {QStringLiteral("statusInstalled"), QStringLiteral("已安装 %1")},
        {QStringLiteral("statusDownloaded"), QStringLiteral("已下载 %1 到 %2")},
        {QStringLiteral("statusDownloading"), QStringLiteral("正在下载 %1 %2…")},
        {QStringLiteral("statusDownloadingShort"), QStringLiteral("正在下载 %1…")},
        {QStringLiteral("statusCatalogUpToDate"), QStringLiteral("目录已是最新")},
        {QStringLiteral("statusCatalogUpdated"), QStringLiteral("目录已更新")},
        {QStringLiteral("statusCatalogFetchFailed"), QStringLiteral("获取目录失败（%1）")},
        {QStringLiteral("statusNoTrustedKey"), QStringLiteral("未配置受信任的目录公钥")},
        {QStringLiteral("statusBadSignature"), QStringLiteral("目录签名校验失败，已保留上一个有效目录")},
        {QStringLiteral("statusCachedCatalog"), QStringLiteral("正在显示缓存目录")},
        {QStringLiteral("statusLastVerifiedCatalog"), QStringLiteral("正在显示上次校验通过的目录")},
        {QStringLiteral("statusAccountNotConfigured"), QStringLiteral("账户服务未配置")},
        {QStringLiteral("statusSigningIn"), QStringLiteral("正在登录…")},
        {QStringLiteral("statusSignedIn"), QStringLiteral("已登录")},
        {QStringLiteral("statusSignedInCasdoor"), QStringLiteral("已通过 Casdoor 登录")},
        {QStringLiteral("statusSignedOut"), QStringLiteral("已退出登录")},
        {QStringLiteral("statusOidcNotConfigured"), QStringLiteral("brand.json 中未配置 OIDC")},
        {QStringLiteral("statusOidcDiscovering"), QStringLiteral("正在发现 OIDC 端点…")},
        {QStringLiteral("statusOidcDiscoveryFailed"), QStringLiteral("OIDC 发现失败")},
        {QStringLiteral("statusOidcMissingEndpoints"), QStringLiteral("OIDC 发现响应缺少端点")},
        {QStringLiteral("statusOidcListenerFailed"), QStringLiteral("无法启动本地 OIDC 回调监听")},
        {QStringLiteral("statusOidcStateMismatch"), QStringLiteral("OIDC state 不匹配")},
        {QStringLiteral("statusOidcAuthFailed"), QStringLiteral("OIDC 授权失败")},
        {QStringLiteral("statusOidcTokenFailed"), QStringLiteral("OIDC 令牌交换失败（%1）")},
        {QStringLiteral("statusOidcMissingToken"), QStringLiteral("OIDC 响应缺少 access_token")},
        {QStringLiteral("statusOidcWaiting"), QStringLiteral("正在等待浏览器登录完成…")},
        {QStringLiteral("statusSignInFirst"), QStringLiteral("请先登录")},
        {QStringLiteral("statusSignInFirstInstall"), QStringLiteral("请先登录再安装 %1")},
        {QStringLiteral("statusAnotherInstall"), QStringLiteral("另一个安装任务正在进行中")},
        {QStringLiteral("statusProductNotFound"), QStringLiteral("未找到该产品")},
        {QStringLiteral("statusNoPlatformBuild"), QStringLiteral("当前平台暂无可用安装包")},
        {QStringLiteral("statusUnsupportedStorage"), QStringLiteral("此客户端暂不支持该存储服务商")},
        {QStringLiteral("statusStorageNotConfigured"), QStringLiteral("存储服务未配置")},
        {QStringLiteral("statusBootstrapInvalid"), QStringLiteral("Bootstrap 地址必须是 http 或 https")},
        {QStringLiteral("statusMirrorInvalid"), QStringLiteral("自定义镜像前缀必须是 http 或 https 地址")},
        {QStringLiteral("statusDownloadOptionsSaved"), QStringLiteral("下载选项已保存")},
        {QStringLiteral("statusDownloadOptionsReset"), QStringLiteral("下载选项已恢复默认")},
        {QStringLiteral("statusOpenedInBrowser"), QStringLiteral("已在浏览器中打开下载链接")},
        {QStringLiteral("statusNoDownloadUrl"), QStringLiteral("该产品暂无可用的直接下载链接")},
        {QStringLiteral("statusSessionExpired"), QStringLiteral("会话已过期，请重新登录。")},
        {QStringLiteral("statusInvalidCredentials"), QStringLiteral("邮箱或密码不正确")},
        {QStringLiteral("statusRateLimited"), QStringLiteral("尝试次数过多，请稍后再试。")},
        {QStringLiteral("statusNetworkError"), QStringLiteral("无法连接到账户服务")},
        {QStringLiteral("statusForbidden"), QStringLiteral("你的账户无权执行此操作")},
        {QStringLiteral("statusRequestFailed"), QStringLiteral("请求失败（%1）")},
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
