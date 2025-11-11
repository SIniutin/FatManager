#ifndef FATFILESYSTEMMODEL_H
#define FATFILESYSTEMMODEL_H

namespace fat
{
	class FatFileSystem;
	class DirEntry;
}	 // namespace fat

#include <QAbstractTableModel>
#include <QSharedPointer>
#include <QVector>

class FatFileSystemModel : public QAbstractTableModel
{
	Q_OBJECT

  public:
	explicit FatFileSystemModel(fat::FatFileSystem *fat, QObject *parent = nullptr);
	~FatFileSystemModel() override;

	int rowCount(const QModelIndex &parent = QModelIndex()) const override;
	int columnCount(const QModelIndex &parent = QModelIndex()) const override;

	void sort(int column, Qt::SortOrder order) override;

	QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
	QVariant data(const QModelIndex &index, int role) const override;
	Qt::ItemFlags flags(const QModelIndex &index) const override;

	void setCurrentDir(const QSharedPointer< fat::DirEntry > &dir);
	QSharedPointer< fat::DirEntry > currentDir() const { return currentNode; }

	QSharedPointer< fat::DirEntry > fileEntry(const QModelIndex &index) const;

	void createFile(const QString &name, const QByteArray &data);
	void createDir(const QString &name);
	void removeFile(const QModelIndex &index);

	void setShowHidden(bool on);
	void setShowDeleted(bool on);
	bool isShowHidden() const { return showHidden; }
	bool isShowDeleted() const { return showDeleted; }

  private:
	void applySortNoSignals();
	void clearEntries();
	void loadDir(const QSharedPointer< fat::DirEntry > &dir);

	fat::FatFileSystem *fat = nullptr;
	QSharedPointer< fat::DirEntry > currentNode;
	QVector< QSharedPointer< fat::DirEntry > > entries;

	int sortColumn_ = 0;
	Qt::SortOrder sortOrder = Qt::AscendingOrder;
	bool foldersFirst = true;

	bool showHidden = false;
	bool showDeleted = false;
};

#endif
