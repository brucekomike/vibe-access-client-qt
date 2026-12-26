#pragma once

#include "catalog.h"
#include "receipts.h"

#include <QAbstractListModel>
#include <QHash>
#include <QList>

namespace vibe {

class CatalogModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Role {
        ProductIdRole = Qt::UserRole + 1,
        NameRole,
        DescriptionRole,
        ChannelVersionRole,
        InstalledVersionRole,
        ActionRole,
        ProgressRole,
        DownloadUrlRole,
        SizeBytesRole,
        PlatformRole,
    };
    Q_ENUM(Role)

    explicit CatalogModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void rebuild(const CatalogDoc &catalog, const QString &channel, const QString &platform,
                 const ReceiptStore &receipts);
    void setProgress(const QString &productId, double fraction);

private:
    struct Row {
        QString productId;
        QString name;
        QString description;
        QString channelVersion;
        QString installedVersion;
        QString action;  // install, update, none, unavailable
        QString downloadUrl;
        qint64 sizeBytes = 0;
        QString platform;
    };

    QList<Row> m_rows;
    QHash<QString, double> m_progress;  // productId -> 0..1 while installing
};

}  // namespace vibe
