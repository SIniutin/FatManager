#ifndef FAT_DIRENTRY_HPP
#define FAT_DIRENTRY_HPP

#include "model/fatparser/FatTable.hpp"
#include "model/fatparser/ondisk.hpp"

#include <QDateTime>
#include <QSharedPointer>
#include <QString>
#include <QVector>
#include <QWeakPointer>

namespace fat
{
	class DirEntry : public QEnableSharedFromThis< DirEntry >
	{
	  public:
		using Ptr = QSharedPointer< DirEntry >;
		using WeakPtr = QWeakPointer< DirEntry >;

		explicit DirEntry(const FatEntry& entry, WeakPtr parent = {}, const QString& lfn = QString(), quint64 offset = 0);
		~DirEntry();

		bool isDir() const noexcept { return attrs.testFlag(Attr::DIRECTORY); }
		bool isVolumeLabel() const noexcept { return attrs.testFlag(Attr::VOLUME_ID); }
		bool isDeleted() const noexcept;
		bool isHidden() const noexcept { return attrs.testFlag(Attr::HIDDEN); }

		const QString& displayName() const noexcept { return name.isEmpty() ? shortName : name; }

		const QDateTime& creationTime() const noexcept { return createdUTC; }
		const QDateTime& modificationTime() const noexcept { return modifiedUTC; }
		const QDateTime& accessTime() const noexcept { return accessedUTC; }

		const QString& longName() const noexcept { return name; }
		const QString& short83() const noexcept { return shortName; }
		const QString& path() const noexcept { return fullPath; }
		const Attrs& attributes() const noexcept { return attrs; }

		Ptr parentDir() const noexcept { return parent.lock(); }

		const QVector< Ptr >& getChildren() const noexcept { return children; }
		void appendChild(const Ptr& ch) { children.push_back(ch); }
		void appendChildren(const QVector< Ptr >& ch) { children += ch; }

		bool areChildrenLoaded() const { return childrenLoaded; }
		void setChildrenLoaded(bool v) { childrenLoaded = v; }
		bool isLoading() const { return loading; }
		void setLoading(bool v) { loading = v; }

		quint64 dirOffset() const noexcept { return offset; }
		quint32 firstCluster() const noexcept { return raw.firstCluster(); }
		quint32 fileSize() const noexcept { return raw.fileSize; }
		const FatEntry& rawEntry() const noexcept { return raw; }

	  private:
		static QString makeShort83(const FatEntry& e);
		static QDateTime dosDateTime(quint16 date, quint16 time, int tenths100 = 0);
		static QDate dosDate(quint16 date);

		void initTimesFromRaw();
		void buildNames(const QString& lfn);
		// void buildFullPath();

	  private:
		FatEntry raw;
		QString name;
		QString shortName;
		QString fullPath;

		WeakPtr parent;
		QVector< Ptr > children;

		QDateTime createdUTC, modifiedUTC, accessedUTC;
		Attrs attrs;
		bool childrenLoaded = false;
		bool loading = false;
		quint64 offset = 0;
	};
}	 // namespace fat

#endif
