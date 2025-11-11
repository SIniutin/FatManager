#ifndef FATPARSER_FATFILESYSTEM_HPP
#define FATPARSER_FATFILESYSTEM_HPP

#include "model/fatparser/BootView.hpp"
#include "model/fatparser/FatTable.hpp"

#include <QByteArray>
#include <QFile>
#include <QSharedPointer>
#include <QString>
#include <QVector>

namespace fat
{
	class DirEntry;

	class FatFileSystem
	{
	  public:
		enum class Mode
		{
			ReadOnly,
			ReadWrite
		};

		explicit FatFileSystem(const QString& path);
		~FatFileSystem();

		FatFileSystem(const FatFileSystem&) = delete;
		FatFileSystem& operator=(const FatFileSystem&) = delete;

		bool isOpen() const noexcept { return opened; }
		Type fatType() const noexcept { return bootSector.fatType(); }

		QVector< QSharedPointer< DirEntry > > readRootDir() const;
		QVector< QSharedPointer< DirEntry > > readDir(const QSharedPointer< DirEntry >& dir) const;

		QByteArray readFile(const QSharedPointer< DirEntry >& entry) const;
		QSharedPointer< DirEntry > writeFile(const QByteArray* data, const QString& name, const QSharedPointer< DirEntry >& parent);
		QSharedPointer< DirEntry > makeDir(const QString& name, const QSharedPointer< DirEntry >& parent);
		void deleteEntry(const QSharedPointer< DirEntry >& entry);

		QString volumeLabel() const;
		quint64 totalSize() const;
		quint64 freeSize() const;

	  private:
		bool loadImage(const QString& path);
		qint64 clusterToOffset(quint32 cluster) const;

		struct DirParseResult
		{
			QVector< QSharedPointer< DirEntry > > entries;
			bool sawEnd = false;
		};
		DirParseResult parseDirectoryRegion(const QByteArray& data, quint64 baseOffset, const QSharedPointer< DirEntry >& parent) const;
		QVector< QSharedPointer< DirEntry > >
			readDirFromCluster(quint32 startCluster, const QSharedPointer< DirEntry >& parent = {}) const;

		quint64 findFreeDirSlotOffset(const QSharedPointer< DirEntry >& parent, int needSlots);
		template< typename T >
		bool writeRawEntryAt(quint64 offset, const T& e)
		{
			static_assert(sizeof(T) == 32, "On-disk entry must be 32 bytes");
			if (!imageFile.seek(offset))
				return false;
			return imageFile.write(reinterpret_cast< const char* >(&e), 32) == 32;
		}
		QSharedPointer< DirEntry >
			createEntry(const QString& name, const QSharedPointer< DirEntry >& parent, quint8 attr, quint32 firstCluster, quint32 fileSize);

		mutable QFile imageFile;
		BootView bootSector;
		FatTable fatTable;
		bool opened{ false };
		Mode mode;
	};
}	 // namespace fat

#endif
