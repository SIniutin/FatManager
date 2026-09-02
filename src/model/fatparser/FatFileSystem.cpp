#include "model/fatparser/FatFileSystem.hpp"

#include "model/fatparser/BootView.hpp"
#include "model/fatparser/DirEntry.hpp"
#include "model/fatparser/FatTable.hpp"
#include "utils.hpp"

#include <QApplication>
#include <QDebug>
#include <QList>
#include <QtEndian>
#include <cstddef>

namespace
{
	inline bool isLfnAttr(quint8 attr)
	{
		return attr == 0x0F;
	}
	inline bool isEndMarker(quint8 firstByte)
	{
		return firstByte == 0x00;
	}
	inline bool isDeletedMarker(quint8 firstByte)
	{
		return firstByte == 0xE5;
	}

	inline quint8 shortNameChecksum(const fat::FatEntry& fe)
	{
		quint8 sum = 0;
		auto upd = [&](uchar b)
		{
			sum = ((sum & 1) ? 0x80 : 0) + (sum >> 1) + b;
		};
		for (int i = 0; i < 8; ++i)
			upd(fe.name[i]);
		for (int i = 0; i < 3; ++i)
			upd(fe.ext[i]);
		return sum;
	}

	inline void appendUcs2Block(QString& acc, const fat::LfnEntry& entry, size_t offset, int n)
	{
		const uchar* u = reinterpret_cast< const uchar* >(&entry) + offset;
		for (int i = 0; i < n; ++i)
		{
			const quint16 ch = qFromLittleEndian< quint16 >(u + i * sizeof(quint16));
			if (ch == 0x0000 || ch == 0xFFFF)
				break;
			acc.append(QChar(ch));
		}
	}

	inline QString buildLfnFromSlots(const QList< fat::LfnEntry >& lfns)
	{
		QString out;
		for (int i = lfns.size() - 1; i >= 0; --i)
		{
			const fat::LfnEntry& s = lfns[i];
			appendUcs2Block(out, s, offsetof(fat::LfnEntry, name1), 5);
			appendUcs2Block(out, s, offsetof(fat::LfnEntry, name2), 6);
			appendUcs2Block(out, s, offsetof(fat::LfnEntry, name3), 2);
		}
		return out;
	}

	inline bool validateLfnChain(const QList< fat::LfnEntry >& lfns, quint8 needChecksum)
	{
		if (lfns.isEmpty())
			return false;
		for (const auto& s : lfns)
		{
			if (s.attr != 0x0F || s.type != 0 || s.zero != 0)
				return false;
			if (s.checksum != needChecksum)
				return false;
		}
		const quint8 last = lfns.front().order;
		if ((last & 0x40) == 0)
			return false;
		const int n = (last & ~0x40);
		if (n != lfns.size())
			return false;
		for (int i = 0; i < lfns.size(); ++i)
		{
			const quint8 ord = lfns[i].order & ~0x40;
			const quint8 expected = n - i;
			if (ord != expected)
				return false;
		}
		return true;
	}
}	 // namespace

static quint16 toDosDate(const QDate& d)
{
	return ((d.year() - 1980) << 9) | (d.month() << 5) | d.day();
}

static quint16 toDosTime(const QTime& t)
{
	return (t.hour() << 11) | (t.minute() << 5) | (t.second() / 2);
}

static inline bool isValid83Char(ushort u)
{
	if ((u >= 'A' && u <= 'Z') || (u >= '0' && u <= '9'))
		return true;
	switch (u)
	{
	case '!':
	case '#':
	case '$':
	case '%':
	case '&':
	case '\'':
	case '(':
	case ')':
	case '-':
	case '@':
	case '^':
	case '_':
	case '`':
	case '{':
	case '}':
	case '~':
		return true;
	}
	return false;
}

static QString toSafeBase(const QString& s)
{
	QString out;
	out.reserve(8);
	for (QChar c : s.toUpper())
	{
		if (out.size() == 8)
			break;
		ushort u = c.unicode();
		if (isValid83Char(u))
			out += c;
		else if (u != '.')
			out += QChar('_');
	}
	while (out.endsWith(' ') || out.endsWith('.'))
		out.chop(1);
	if (out.isEmpty())
		out = "FILE";
	return out.left(8);
}

static QString toSafeExt(const QString& s)
{
	QString out;
	out.reserve(3);
	for (QChar c : s.toUpper())
	{
		if (out.size() == 3)
			break;
		ushort u = c.unicode();
		if (isValid83Char(u))
			out += c;
		else if (u != '.')
			out += QChar('_');
	}
	return out.left(3);
}

static inline bool isFreeSlot(const uchar* p)
{
	return p[0] == 0x00 || p[0] == 0xE5;
}

// ctor/dtor
fat::FatFileSystem::FatFileSystem(const QString& path)
{
	opened = loadImage(path);
}
fat::FatFileSystem::~FatFileSystem()
{
	if (imageFile.isOpen())
		imageFile.close();
}

// private
bool fat::FatFileSystem::loadImage(const QString& path)
{
	imageFile.setFileName(path);

	if (imageFile.open(QIODevice::ReadWrite))
		mode = Mode::ReadWrite;
	else if (imageFile.open(QIODevice::ReadOnly))
		mode = Mode::ReadOnly;
	else
	{
		qWarning() << "Cannot open image:" << path;
		return false;
	}

	auto boot = imageFile.read(512);
	if (boot.size() != 512)
	{
		qWarning() << "Image is too small to be FAT";
		return false;
	}

	bootSector.loadBoot(boot);
	if (!bootSector.isLoaded())
	{
		qWarning() << "Boot sector isn't loaded";
		return false;
	}

	if (!bootSector.validSignature())
	{
		qWarning() << "Invalid VBR signature";
		return false;
	}

	fatTable.read(imageFile, bootSector);
	return true;
}

qint64 fat::FatFileSystem::clusterToOffset(quint32 cluster) const
{
	quint64 sector = bootSector.firstDataSector() + (cluster - 2) * bootSector.sectorsPerCluster();
	return sector * bootSector.bytesPerSector();
}

fat::FatFileSystem::DirParseResult
	fat::FatFileSystem::parseDirectoryRegion(const QByteArray& data, quint64 baseOffset, const QSharedPointer< DirEntry >& parent) const
{
	DirParseResult result;
	QList< LfnEntry > lfnSlots;

	for (int i = 0; i + int(sizeof(FatEntry)) <= data.size(); i += int(sizeof(FatEntry)))
	{
		const uchar* p = reinterpret_cast< const uchar* >(data.constData()) + i;

		if (isEndMarker(p[0]))
		{
			result.sawEnd = true;
			break;
		}
		if (isDeletedMarker(p[0]))
		{
			lfnSlots.clear();
			continue;
		}
		if (isLfnAttr(p[11]))
		{
			LfnEntry s{};
			memcpy(&s, p, sizeof(LfnEntry));
			lfnSlots.push_back(s);
			continue;
		}

		FatEntry fe{};
		memcpy(&fe, p, sizeof(FatEntry));
		if (fe.attr & static_cast< quint8 >(Attr::VOLUME_ID))
		{
			lfnSlots.clear();
			continue;
		}

		QString lfn;
		if (!lfnSlots.isEmpty())
		{
			if (validateLfnChain(lfnSlots, shortNameChecksum(fe)))
				lfn = buildLfnFromSlots(lfnSlots);
			lfnSlots.clear();
		}

		auto entry = QSharedPointer< DirEntry >::create(fe, parent, lfn, baseOffset + i);
		result.entries.append(entry);
	}
	return result;
}

QVector< QSharedPointer< fat::DirEntry > >
	fat::FatFileSystem::readDirFromCluster(quint32 startCluster, const QSharedPointer< DirEntry >& parent) const
{
	if (startCluster < 2)
		return {};

	const QVector< quint32 > chain = fatTable.getClusterChain(startCluster);
	const quint64 clusterBytes = bootSector.bytesPerSector() * bootSector.sectorsPerCluster();

	QVector< QSharedPointer< DirEntry > > result;
	for (quint32 cl : chain)
	{
		const quint64 off = clusterToOffset(cl);
		if (!imageFile.seek(off))
			break;

		QByteArray data = imageFile.read(clusterBytes);
		if (data.isEmpty())
			break;

		auto pr = parseDirectoryRegion(data, off, parent);
		result += pr.entries;

		if (pr.sawEnd)
			break;
	}
	return result;
}

quint64 fat::FatFileSystem::findFreeDirSlotOffset(const QSharedPointer< DirEntry >& parent, int neededSlots)
{
	const int entrySize = int(sizeof(FatEntry));
	auto scanRegion = [&](quint64 baseOff, quint64 bytes) -> quint64
	{
		if (!imageFile.seek(baseOff))
			return 0;
		QByteArray buf = imageFile.read(bytes);
		if (quint64(buf.size()) != bytes)
			return 0;

		int run = 0;
		for (int i = 0; i + entrySize <= buf.size(); i += entrySize)
		{
			const uchar* p = reinterpret_cast< const uchar* >(buf.constData()) + i;
			if (isEndMarker(p[0]))
				return baseOff + i;
			if (isFreeSlot(p))
			{
				if (++run >= neededSlots)
					return baseOff + i - (neededSlots - 1) * entrySize;
			}
			else
				run = 0;
		}
		return 0;
	};

	if (!parent && bootSector.fatType() != Type::FAT32)
	{
		const quint64 off = bootSector.rootDirOffset();
		const quint64 sz = quint64(bootSector.rootDirSectors()) * bootSector.bytesPerSector();
		return scanRegion(off, sz);
	}

	QVector< quint32 > chain = fatTable.getClusterChain(parent->firstCluster());
	const quint64 clusterBytes = bootSector.bytesPerSector() * bootSector.sectorsPerCluster();

	for (quint32 cl : chain)
	{
		quint64 off = clusterToOffset(cl);
		quint64 found = scanRegion(off, clusterBytes);
		if (found)
			return found;
	}
	return 0;
}

// public
QVector< QSharedPointer< fat::DirEntry > > fat::FatFileSystem::readRootDir() const
{
	if (bootSector.fatType() == Type::FAT32)
		return readDirFromCluster(bootSector.rootCluster());

	const quint32 rootBytes = bootSector.rootDirSectors() * bootSector.bytesPerSector();
	if (!imageFile.seek(bootSector.rootDirOffset()))
		return {};

	const QByteArray rootData = imageFile.read(rootBytes);
	if (rootData.size() != int(rootBytes))
		return {};

	fat::FatEntry dummy{};
	auto root = QSharedPointer< DirEntry >::create(dummy, QSharedPointer< DirEntry >(), "/", bootSector.rootDirOffset());

	return parseDirectoryRegion(rootData, bootSector.rootDirOffset(), root).entries;
}

// QVector<QSharedPointer<fat::DirEntry>> fat::FatFileSystem::readRootDir() const
// {
//     fat::FatEntry dummy{};
//     auto root = QSharedPointer<fat::DirEntry>::create(dummy, QSharedPointer<fat::DirEntry>(), "/",
//     bootSector.rootDirOffset());

//     const quint32 rootBytes = bootSector.rootDirSectors() * bootSector.bytesPerSector();
//     if (!imageFile.seek(bootSector.rootDirOffset()))
//         return { root };

//     const QByteArray rootData = imageFile.read(rootBytes);
//     if (rootData.size() != int(rootBytes))
//         return { root };

//     auto parsed = parseDirectoryRegion(rootData, bootSector.rootDirOffset(), root);
//     root->appendChildren(parsed.entries);

//     QVector<QSharedPointer<fat::DirEntry>> out;
//     out.push_back(root);
//     return out;
// }

QVector< QSharedPointer< fat::DirEntry > > fat::FatFileSystem::readDir(const QSharedPointer< DirEntry >& dir) const
{
	return readDirFromCluster(dir->firstCluster(), dir);
}

QByteArray fat::FatFileSystem::readFile(const QSharedPointer< DirEntry >& entry) const
{
	QByteArray out;
	const quint32 start = entry->firstCluster();
	const quint32 total = entry->fileSize();
	if (start < 2 || total == 0)
		return out;

	const QVector< quint32 > chain = fatTable.getClusterChain(start);
	if (chain.isEmpty())
		return out;

	const quint64 clusterSize = bootSector.bytesPerSector() * bootSector.sectorsPerCluster();
	out.reserve(total);

	quint64 copied = 0;
	for (quint32 cl : chain)
	{
		const quint64 off = clusterToOffset(cl);
		if (!imageFile.seek(off))
			break;

		QByteArray block = imageFile.read(clusterSize);
		if (block.isEmpty())
			break;

		if (copied + quint64(block.size()) > total)
			block.truncate(total - copied);

		out.append(block);
		copied += quint64(block.size());
		if (copied >= total)
			break;
	}
	return out;
}

QString fat::FatFileSystem::volumeLabel() const
{
	auto root = readRootDir();
	for (const auto& e : root)
		if (e->isVolumeLabel())
			return e->displayName().trimmed();
	return "NO NAME";
}

quint64 fat::FatFileSystem::totalSize() const
{
	quint64 dataSectors =
		bootSector.totalSectors() - bootSector.reservedSectors() - bootSector.numFATs() * bootSector.fatSectors() -
		bootSector.rootDirSectors();
	return dataSectors * bootSector.bytesPerSector();
}

quint64 fat::FatFileSystem::freeSize() const
{
	quint64 clusterSize = bootSector.bytesPerSector() * bootSector.sectorsPerCluster();
	quint64 freeClusters = 0;
	for (quint32 v : fatTable.entries())
		if (v == 0)
			++freeClusters;
	return freeClusters * clusterSize;
}

QSharedPointer< fat::DirEntry >
	fat::FatFileSystem::createEntry(const QString& name, const QSharedPointer< DirEntry >& parent, quint8 attr, quint32 firstCluster, quint32 fileSize)
{
	fat::FatEntry fe{};
	QByteArray base = toSafeBase(name.section('.', 0, 0)).leftJustified(8, ' ', true).toLatin1();
	QByteArray ext = toSafeExt(name.section('.', 1, 1)).leftJustified(3, ' ', true).toLatin1();
	memcpy(fe.name, base.constData(), 8);
	memcpy(fe.ext, ext.constData(), 3);
	fe.attr = attr;
	fe.firstClusterLow = quint16(firstCluster & 0xFFFF);
	fe.firstClusterHigh = quint16(firstCluster >> 16);
	fe.fileSize = fileSize;

	QDateTime now = QDateTime::currentDateTimeUtc();
	fe.createDate = toDosDate(now.date());
	fe.writeDate = toDosDate(now.date());
	fe.lastAccessDate = toDosDate(now.date());
	fe.createTime = toDosTime(now.time());
	fe.writeTime = toDosTime(now.time());

	auto newEntry = QSharedPointer< DirEntry >::create(fe, parent, name, 0);
	if (!parent.isNull())
		parent->appendChild(newEntry);
	return newEntry;
}

QSharedPointer< fat::DirEntry >
	fat::FatFileSystem::writeFile(const QByteArray* data, const QString& name, const QSharedPointer< DirEntry >& parent)
{
	if (mode == Mode::ReadOnly)
	{
		qWarning() << "Image is ReadOnly";
		return {};
	}

	const quint64 clusterSize = bootSector.bytesPerSector() * bootSector.sectorsPerCluster();
	const quint32 need = (data->size() + clusterSize - 1) / clusterSize;

	QVector< quint32 > chain = fatTable.allocateCluster(need);
	if (chain.isEmpty())
	{
		qWarning() << "Couldn't allocate clusters";
		return {};
	}

	qint64 pos = 0;
	for (auto cl : chain)
	{
		const quint64 off = clusterToOffset(cl);
		if (!imageFile.seek(off))
		{
			qWarning() << "Seek failed at cluster" << cl;
			fatTable.freeClusters(chain.first());
			return {};
		}
		QByteArray chunk = data->mid(pos, int(clusterSize));
		if (chunk.size() < int(clusterSize))
			chunk.append(int(clusterSize) - chunk.size(), '\0');

		if (imageFile.write(chunk) != chunk.size())
		{
			qWarning() << "Failed to write file data at cluster" << cl;
			fatTable.freeClusters(chain.first());
			return {};
		}

		pos += chunk.size();
		if (pos >= data->size())
			break;
	}

	return createEntry(name, parent, Attr::ARCHIVE, chain.first(), data->size());
}
QSharedPointer< fat::DirEntry > fat::FatFileSystem::makeDir(const QString& name, const QSharedPointer< DirEntry >& parent)
{
	if (mode == Mode::ReadOnly)
	{
		qWarning() << "Image is ReadOnly";
		return {};
	}

	QVector< quint32 > chain = fatTable.allocateCluster(1);
	if (chain.isEmpty())
	{
		qWarning() << "Failed to allocate cluster for dir";
		return {};
	}

	return createEntry(name, parent, Attr::DIRECTORY, chain.first(), 0);
}
void fat::FatFileSystem::deleteEntry(const QSharedPointer< DirEntry >& entry)
{
	if (mode == Mode::ReadOnly)
	{
		qWarning() << "Image is ReadOnly";
		return;
	}

	if (entry->firstCluster() >= 2)
		fatTable.freeClusters(entry->firstCluster());

	quint64 off = entry->dirOffset();
	if (!imageFile.seek(off))
	{
		qWarning() << "Seek failed in deleteEntry";
		return;
	}

	char marker = char(0xE5);
	imageFile.write(&marker, 1);

	// удаляем возможные LFN-слоты
	const int entrySize = sizeof(FatEntry);
	quint64 curOff = off - entrySize;
	while (curOff > 0)
	{
		if (!imageFile.seek(curOff))
			break;
		char buf[entrySize];
		if (imageFile.read(buf, entrySize) != entrySize)
			break;

		quint8 attr = static_cast< quint8 >(buf[11]);
		if (attr == 0x0F)
		{
			if (!imageFile.seek(curOff))
				break;
			imageFile.write(&marker, 1);
			curOff -= entrySize;
		}
		else
		{
			break;
		}
	}

	fatTable.write(imageFile, bootSector);
}
