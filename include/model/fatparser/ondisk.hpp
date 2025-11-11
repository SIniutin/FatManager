// fatparser/ondisk.hpp
#ifndef FATONDISK_HPP
#define FATONDISK_HPP

#include <QtEndian>
#include <QtGlobal>

namespace fat
{

#ifdef _MSC_VER
#define PACKED_STRUCT(name) __pragma(pack(push, 1)) struct name __pragma(pack(pop))
#else
#define PACKED_STRUCT(name) struct __attribute__((packed)) name
#endif

	PACKED_STRUCT(BPB)
	{
		quint8 jmpBoot[3];
		quint8 oemIdent[8];
		quint16 bytesPerSector;
		quint8 sectorsPerCluster;
		quint16 reservedSectors;
		quint8 fatCount;
		quint16 rootEntryCount;
		quint16 totalSectors16;
		quint8 mediaType;
		quint16 sectorPerFat;
		quint16 sectorPerTrack;
		quint16 numberOfHeads;
		quint32 hiddenSectors;
		quint32 totalSectors32;
	};
	static_assert(sizeof(BPB) == 36, "BPB size mismatch");

	PACKED_STRUCT(EBR16)
	{
		quint8 driveNum;
		quint8 reserved1;
		quint8 bootSign;
		quint32 volumeId;
		quint8 volumeLabel[11];
		quint8 fsType[8];
	};
	static_assert(sizeof(EBR16) == 26, "EBR16 size mismatch");

	PACKED_STRUCT(EBR32)
	{
		quint32 sectorsPerFat32;
		quint16 extFlags;
		quint16 fsVersion;
		quint32 rootCluster;
		quint16 fsInfo;
		quint16 backupBootSector;
		quint8 reserved[12];
		quint8 driveNumber;
		quint8 reserved1;
		quint8 bootSignature;
		quint32 volumeId;
		quint8 volumeLabel[11];
		quint8 fsType[8];
	};
	static_assert(sizeof(EBR32) == 54, "EBR32 size mismatch");

	PACKED_STRUCT(BootSector)
	{
		BPB bios;
		union
		{
			EBR16 fat16;
			EBR32 fat32;
		} ebr;
	};
	static_assert(sizeof(BootSector) == 90, "BootSector size mismatch");

	PACKED_STRUCT(FatEntry)
	{
		quint8 name[8];
		quint8 ext[3];
		quint8 attr;
		quint8 ntReserved;
		quint8 createTimeTenth;
		quint16 createTime;
		quint16 createDate;
		quint16 lastAccessDate;
		quint16 firstClusterHigh;
		quint16 writeTime;
		quint16 writeDate;
		quint16 firstClusterLow;
		quint32 fileSize;

		quint32 firstCluster() const noexcept
		{
			return (quint32(qFromLittleEndian(firstClusterHigh)) << 16) | quint32(qFromLittleEndian(firstClusterLow));
		}
	};
	static_assert(sizeof(FatEntry) == 32, "FatEntry size mismatch");

	PACKED_STRUCT(LfnEntry)
	{
		quint8 order;
		quint16 name1[5];
		quint8 attr;
		quint8 type;
		quint8 checksum;
		quint16 name2[6];
		quint16 zero;
		quint16 name3[2];
	};
	static_assert(sizeof(LfnEntry) == 32, "LfnEntry size mismatch");

	enum class Type : quint8
	{
		FAT12,
		FAT16,
		FAT32,
		Unknown
	};

	namespace Consts
	{
		constexpr quint16 EXTFLAGS_MIRROR_DISABLED = 0x0080;
		constexpr quint16 EXTFLAGS_ACTIVE_FAT_MASK = 0x000F;
		constexpr quint32 FAT12_MAX_CLUSTERS = 4085;
		constexpr quint32 FAT16_MAX_CLUSTERS = 65525;
		constexpr quint32 FAT32_MASK = 0x0FFFFFFF;
	}	 // namespace Consts

	enum Attr : quint8
	{
		READ_ONLY = 0x01,
		HIDDEN = 0x02,
		SYSTEM = 0x04,
		VOLUME_ID = 0x08,
		DIRECTORY = 0x10,
		ARCHIVE = 0x20,
		LFN = READ_ONLY | HIDDEN | SYSTEM | VOLUME_ID
	};
	Q_DECLARE_FLAGS(Attrs, Attr)
	Q_DECLARE_OPERATORS_FOR_FLAGS(Attrs)

}	 // namespace fat
#endif
