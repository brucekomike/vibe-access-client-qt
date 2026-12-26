#include "catalogmodel.h"

#include "installer.h"
#include "semver.h"

namespace vibe {

CatalogModel::CatalogModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int CatalogModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant CatalogModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) {
        return {};
    }
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case ProductIdRole: return row.productId;
    case NameRole: return row.name;
    case DescriptionRole: return row.description;
    case ChannelVersionRole: return row.channelVersion;
    case InstalledVersionRole: return row.installedVersion;
    case ActionRole: return row.action;
    case ProgressRole: return m_progress.value(row.productId, -1.0);
    case DownloadUrlRole: return row.downloadUrl;
    case SizeBytesRole: return row.sizeBytes;
    case PlatformRole: return row.platform;
    default: return {};
    }
}

QHash<int, QByteArray> CatalogModel::roleNames() const
{
    return {
        {ProductIdRole, "productId"},
        {NameRole, "name"},
        {DescriptionRole, "description"},
        {ChannelVersionRole, "channelVersion"},
        {InstalledVersionRole, "installedVersion"},
        {ActionRole, "action"},
        {ProgressRole, "progress"},
        {DownloadUrlRole, "downloadUrl"},
        {SizeBytesRole, "sizeBytes"},
        {PlatformRole, "platform"},
    };
}

void CatalogModel::rebuild(const CatalogDoc &catalog, const QString &channel, const QString &platform,
                           const ReceiptStore &receipts)
{
    beginResetModel();
    m_rows.clear();
    for (const ProductInfo &product : catalog.products) {
        Row row;
        row.productId = product.id;
        row.name = product.name;
        row.description = product.description;

        const auto channelIt = product.channels.constFind(channel);
        const bool hasChannel = channelIt != product.channels.constEnd();
        bool hasArtifact = false;
        QString matchedPlatform;
        ArtifactInfo matchedArtifact;
        if (hasChannel) {
            for (const QString &candidate : candidatePlatformKeys(platform)) {
                if (channelIt->artifacts.contains(candidate)) {
                    hasArtifact = true;
                    matchedPlatform = candidate;
                    matchedArtifact = channelIt->artifacts.value(candidate);
                    break;
                }
            }
        }
        row.channelVersion = hasChannel ? channelIt->version : QString();
        row.platform = matchedPlatform;
        row.downloadUrl = matchedArtifact.downloadUrl;
        row.sizeBytes = matchedArtifact.size;

        const auto receipt = receipts.load(product.id);
        row.installedVersion = receipt ? receipt->version : QString();

        if (!hasArtifact) {
            row.action = QStringLiteral("unavailable");
        } else if (!receipt) {
            row.action = QStringLiteral("install");
        } else {
            const auto cmp = compareVersionStrings(row.channelVersion, row.installedVersion);
            // Never downgrade automatically (protocol.md section 6.5).
            row.action = cmp && *cmp > 0 ? QStringLiteral("update") : QStringLiteral("none");
        }
        m_rows.append(row);
    }
    endResetModel();
}

void CatalogModel::setProgress(const QString &productId, double fraction)
{
    if (fraction < 0) {
        m_progress.remove(productId);
    } else {
        m_progress.insert(productId, fraction);
    }
    for (int i = 0; i < m_rows.size(); ++i) {
        if (m_rows.at(i).productId == productId) {
            const QModelIndex index = createIndex(i, 0);
            emit dataChanged(index, index, {ProgressRole});
        }
    }
}

}  // namespace vibe
