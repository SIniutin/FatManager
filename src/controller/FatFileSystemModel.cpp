#include "controller/FatFileSystemModel.hpp"

#include "model/fatparser/DirEntry.hpp"
#include "model/fatparser/FatFileSystem.hpp"

#include <QDateTime>
#include <QDebug>
#include <QLocale>
#include <QStringList>

FatFileSystemModel::FatFileSystemModel(fat::FatFileSystem *fat, QObject *parent) : QAbstractTableModel(parent), fat(fat)
{
	setCurrentDir(nullptr);
	applySortNoSignals();
}

FatFileSystemModel::~FatFileSystemModel()
{
	clearEntries();
}

int FatFileSystemModel::rowCount(const QModelIndex &parent) const
{
	if (parent.isValid())
		return 0;
	return entries.size();
}

int FatFileSystemModel::columnCount(const QModelIndex &) const
{
	return 3;
}

QVariant FatFileSystemModel::headerData(int section, Qt::Orientation orientation, int role) const
{
	if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
		return {};

	switch (section)
	{
	case 0:
		return tr("Name");
	case 1:
		return tr("Size");
	case 2:
		return tr("Time");
	default:
		return {};
	}
}

static QString formatSize(quint64 v)
{
	return QLocale().toString(v);
}

QVariant FatFileSystemModel::data(const QModelIndex &index, int role) const
{
	if (!index.isValid() || index.row() >= entries.size())
		return {};

	auto node = entries[index.row()];
	if (!node)
		return {};

	if (role == Qt::DisplayRole)
	{
		switch (index.column())
		{
		case 0:
			return node->displayName();
		case 1:
			return node->isDir() ? tr("Dir") : formatSize(node->fileSize());
		case 2:
			return node->creationTime().isValid() ? node->creationTime().toLocalTime().toString("yyyy-MM-dd HH:mm:ss") : QString();
		}
	}
	else if (role == Qt::TextAlignmentRole && index.column() == 1)
	{
		return QVariant(int(Qt::AlignRight | Qt::AlignVCenter));
	}
	return {};
}

Qt::ItemFlags FatFileSystemModel::flags(const QModelIndex &index) const
{
	return index.isValid() ? Qt::ItemIsEnabled | Qt::ItemIsSelectable : Qt::NoItemFlags;
}

QSharedPointer< fat::DirEntry > FatFileSystemModel::fileEntry(const QModelIndex &index) const
{
	if (!index.isValid() || index.row() >= entries.size())
		return {};
	return entries[index.row()];
}

void FatFileSystemModel::createFile(const QString &name, const QByteArray &data)
{
	if (!fat)
		return;
	auto parent = currentNode;
	auto newEntry = fat->writeFile(&data, name, parent);
	if (newEntry)
	{
		beginResetModel();
		entries.push_back(newEntry);
		applySortNoSignals();
		endResetModel();
	}
}

void FatFileSystemModel::createDir(const QString &name)
{
	if (!fat)
		return;
	auto parent = currentNode;
	auto newEntry = fat->makeDir(name, parent);
	if (newEntry)
	{
		beginInsertRows(QModelIndex(), entries.size(), entries.size());
		entries.append(newEntry);
		applySortNoSignals();
		endInsertRows();
	}
}

void FatFileSystemModel::removeFile(const QModelIndex &index)
{
	if (!index.isValid() || index.row() >= entries.size())
		return;

	auto entry = entries[index.row()];
	if (!entry)
		return;

	fat->deleteEntry(entry);

	beginResetModel();
	entries.removeAt(index.row());
	applySortNoSignals();
	endResetModel();
}

void FatFileSystemModel::applySortNoSignals()
{
	if (entries.isEmpty() || entries.size() <= 1)
		return;

	auto itBegin = entries.begin();
	if (!entries.isEmpty() && entries.first()->displayName() == "..")
		++itBegin;

	auto cmp = [&](QSharedPointer< fat::DirEntry > a, QSharedPointer< fat::DirEntry > b)
	{
		if (foldersFirst)
		{
			const bool ad = a->isDir();
			const bool bd = b->isDir();
			if (ad != bd)
				return ad;
		}
		auto less = [&](auto va, auto vb)
		{
			return (sortOrder == Qt::AscendingOrder) ? (va < vb) : (va > vb);
		};
		switch (sortColumn_)
		{
		case 0:
			return less(a->displayName().toLower(), b->displayName().toLower());
		case 1:
		{
			qlonglong sa = a->isDir() ? -1 : qlonglong(a->fileSize());
			qlonglong sb = b->isDir() ? -1 : qlonglong(b->fileSize());
			return less(sa, sb);
		}
		case 2:
			return less(a->creationTime(), b->creationTime());
		default:
			return false;
		}
	};

	std::stable_sort(itBegin, entries.end(), cmp);
}

void FatFileSystemModel::sort(int column, Qt::SortOrder order)
{
	sortColumn_ = column;
	sortOrder = order;

	beginResetModel();
	applySortNoSignals();
	endResetModel();
}

void FatFileSystemModel::loadDir(const QSharedPointer< fat::DirEntry > &dir)
{
	clearEntries();
	currentNode = dir;
	qDebug() << "loading dir" << (dir.data() == nullptr ? "nullptr" : dir.data()->displayName());
	if (fat)
	{
		QVector< QSharedPointer< fat::DirEntry > > all = !currentNode ? fat->readRootDir() : fat->readDir(currentNode);

		for (auto &e : all)
		{
			if (!showHidden && e->isHidden())
				continue;
			if (!showDeleted && e->isDeleted())
				continue;
			entries.push_back(e);
		}
	}
	applySortNoSignals();
}

void FatFileSystemModel::setCurrentDir(const QSharedPointer< fat::DirEntry > &dir)
{
	beginResetModel();
	loadDir(dir);
	endResetModel();
}

void FatFileSystemModel::clearEntries()
{
	entries.clear();
}

void FatFileSystemModel::setShowHidden(bool on)
{
	showHidden = on;
	setCurrentDir(currentNode);
}

void FatFileSystemModel::setShowDeleted(bool on)
{
	showDeleted = on;
	setCurrentDir(currentNode);
}
