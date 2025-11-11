#ifndef BOOTVIEW_HPP
#define BOOTVIEW_HPP

#include "model/fatparser/ondisk.hpp"

#include <QByteArray>
#include <QString>
#include <QtEndian>
#include <QtGlobal>
#include <limits>

namespace fat
{

	class BootView
	{
	  public:
		explicit BootView() = default;
		void loadBoot(const QByteArray& buffer);

		inline bool isLoaded() { return loaded; };
		inline bool validSignature() const noexcept { return signedOk; };

		inline const BootSector& raw() const noexcept { return boot; };

		inline quint16 bytesPerSector() const noexcept { return boot.bios.bytesPerSector; };
		inline quint8 sectorsPerCluster() const noexcept { return boot.bios.sectorsPerCluster; };
		inline quint16 reservedSectors() const noexcept { return boot.bios.reservedSectors; };
		inline quint8 numFATs() const noexcept { return boot.bios.fatCount; };
		inline quint16 rootEntryCount() const noexcept { return boot.bios.rootEntryCount; };
		inline quint32 totalSectors() const noexcept
		{
			return boot.bios.totalSectors16 == 0 ? boot.bios.totalSectors32 : boot.bios.totalSectors16;
		}
		inline quint32 rootDirSectors() const noexcept
		{
			return ((rootEntryCount() * 32) + (bytesPerSector() - 1)) / bytesPerSector();
		}

		// Сектор начала FAT
		inline quint32 fatStartSector() const noexcept { return reservedSectors(); }

		// Сектор начала RootDir (только FAT12/16)
		inline quint32 rootDirStartSector() const noexcept { return fatStartSector() + numFATs() * fatSectors(); }

		// Первый сектор данных (кластер #2)
		inline quint32 firstDataSector() const noexcept
		{
			return reservedSectors() + numFATs() * fatSectors() + rootDirSectors();
		}

		// Смещения в байтах
		inline quint64 fatOffset() const noexcept { return quint64(fatStartSector()) * bytesPerSector(); }

		inline quint64 rootDirOffset() const noexcept { return quint64(rootDirStartSector()) * bytesPerSector(); }

		inline quint64 dataOffset() const noexcept { return quint64(firstDataSector()) * bytesPerSector(); }

		// Количество кластеров (для определения FAT12/16/32)
		inline quint32 clusterCount() const noexcept
		{
			return (totalSectors() - firstDataSector()) / sectorsPerCluster();
		}
		inline quint32 fatSectors() const noexcept
		{
			return boot.bios.sectorPerFat == 0 ? boot.ebr.fat32.sectorsPerFat32 : boot.bios.sectorPerFat;
		};

		// inline quint32 fatOffset() const noexcept { return reservedSectors() * bytesPerSector(); };
		// inline quint32 rootDirOffset() const noexcept { return fatOffset() + numFATs() * fatSectors() *
		// bytesPerSector(); }; inline quint32 dataOffset() const noexcept { return rootDirOffset() + rootDirSectors() *
		// bytesPerSector(); };

		// inline quint32 rootDirSectors() const noexcept { return ((rootEntryCount() * 32) + (bytesPerSector() - 1)) /
		// bytesPerSector(); }; inline quint32 clusterCount() const noexcept { return (totalSectors() -
		// (reservedSectors() + numFATs() * fatSectors() + rootDirSectors())) / sectorsPerCluster(); };
		Type fatType() const noexcept;

		// quint16 extFlags() const noexcept;
		// quint16 fsVersion() const noexcept;
		inline quint32 rootCluster() const noexcept
		{
			return fatType() == Type::FAT32 ? boot.ebr.fat32.rootCluster : 0;
		};
		// quint16 fsInfoSector() const noexcept;
		// quint16 backupBootSector() const noexcept;

		// int activeFatIndex() const noexcept;
		// bool mirroringDisabled() const noexcept;

		// QString volumeLabel() const;
		// QString fsTypeString() const;

	  private:
		BootSector boot;
		bool loaded = false;
		bool signedOk = false;
	};

}	 // namespace fat

#endif
