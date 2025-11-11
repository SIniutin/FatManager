#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <QFileSystemModel>

class FileSystem : public QFileSystemModel
{
	Q_OBJECT

  public:
	explicit FileSystem(QObject *parent = nullptr);
	~FileSystem();

	int columnCount(const QModelIndex &parent) const;
	QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
	QVariant data(const QModelIndex &index, int role) const override;
  signals:
	void fileSelected(const QString &path);

  private:
	QString formatSize(qint64 size) const;
	QString formatDateTime(const QDateTime &dt) const;
};
#endif
