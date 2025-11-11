#include "controller/LocalFileSystemModel.hpp"

#include <QDateTime>
#include <QFileInfo>
#include <QLocale>

FileSystem::FileSystem(QObject *parent) : QFileSystemModel(parent) {}

int FileSystem::columnCount(const QModelIndex &parent) const
{
	(void)parent;
	return 3;
}

QVariant FileSystem::headerData(int section, Qt::Orientation orientation, int role) const
{
	if (orientation == Qt::Horizontal && role == Qt::DisplayRole)
	{
		switch (section)
		{
		case 0:
			return "Name";
		case 1:
			return "Size";
		case 2:
			return "Time";
		}
	}

	return QFileSystemModel::headerData(section, orientation, role);
}

QVariant FileSystem::data(const QModelIndex &index, int role) const
{
	if (index.column() >= 3)
		return QVariant();

	if (role == Qt::DisplayRole)
	{
		QFileInfo info = fileInfo(index);

		if (index.column() == 1)
		{
			if (info.isDir())
			{
				return "Dir";
			}
			else
			{
				return formatSize(info.size());
			}
		}

		if (index.column() == 2)
		{
			return formatDateTime(info.birthTime());
		}
	}

	return QFileSystemModel::data(index, role);
}

QString FileSystem::formatSize(qint64 size) const
{
	return QLocale(QLocale::English).toString(size);
}

QString FileSystem::formatDateTime(const QDateTime &dt) const
{
	return dt.toString("yyyy-MM-dd HH:mm");
}

FileSystem::~FileSystem() {}
