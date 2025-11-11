#include "model/fatparser/FatTable.hpp"

#include "model/fatparser/BootView.hpp"
#include "utils.hpp"

#include <QByteArray>
#include <QDebug>
#include <QFile>
#include <QSet>
#include <QVector>

namespace fat
{
	// private
	void FatTable::parseFat12(const QByteArray& data)
	{
		int entriesCount = (data.size() * 2) / 3;

		m_entries.clear();
		m_entries.reserve(entriesCount);

		for (int i = 0; i < entriesCount; i++)
		{
			int offset = (i * 3) / 2;
			if (offset + 2 >= data.size())
				break;

			quint16 word = quint8(data[offset]) | (quint16(quint8(data[offset + 1])) << 8);

			quint32 entry;
			if (i % 2 == 0)
				entry = (quint8(data[offset]) | (quint16(quint8(data[offset + 1])) << 8)) & 0x0FFF;
			else
				entry = (quint8(data[offset + 1]) >> 4 | (quint16(quint8(data[offset + 2])) << 4)) & 0x0FFF;

			m_entries.push_back(entry);
		}
	}

	void FatTable::parseFat16(const QByteArray& data)
	{
		m_entries.clear();
		m_entries.reserve(data.size() / 2);

		for (int offset = 0; offset + 1 < data.size(); offset += 2)
		{
			quint16 val = quint8(data[offset]) | (quint16(quint8(data[offset + 1])) << 8);
			m_entries.push_back(val);
		}
	}

	void FatTable::parseFat32(const QByteArray& data)
	{
		m_entries.clear();
		m_entries.reserve(data.size() / 4);

		for (int offset = 0; offset + 3 < data.size(); offset += 4)
		{
			quint32 val = quint8(data[offset]) | (quint32(quint8(data[offset + 1])) << 8) |
						  (quint32(quint8(data[offset + 2])) << 16) | (quint32(quint8(data[offset + 3])) << 24);

			m_entries.push_back(val & 0x0FFFFFFF);
		}
	}

	QByteArray FatTable::packFat12() const
	{
		QByteArray data;
		data.resize((m_entries.size() * 3 + 1) / 2);
		data.fill(0);

		for (int i = 0; i < m_entries.size(); i += 2)
		{
			bool hasSecond = i + 1 < m_entries.size();
			quint16 first = m_entries[i] & 0x0FFF;
			quint16 second = hasSecond ? (m_entries[i + 1] & 0x0FFF) : 0;

			int byteIndex = (i / 2) * 3;

			data[byteIndex] = first & 0xFF;
			data[byteIndex + 1] = ((first >> 8) & 0x0F) | ((second & 0x0F) << 4);

			if (hasSecond)
			{
				data[byteIndex + 2] = char((second >> 4) & 0xFF);
			}
		}
		return data;
	};
	QByteArray FatTable::packFat16() const
	{
		QByteArray data;
		data.resize(m_entries.size() * 2);

		for (int i = 0; i < m_entries.size(); i++)
		{
			quint16 val = m_entries[i] & 0xFFFF;
			data[i * 2] = val & 0xFF;
			data[i * 2 + 1] = (val >> 8) & 0xFF;
		}
		return data;
	}

	QByteArray FatTable::packFat32() const
	{
		QByteArray data;
		data.resize(m_entries.size() * 4);

		for (int i = 0; i < m_entries.size(); i++)
		{
			quint32 val = m_entries[i] & 0x0FFFFFFF;

			data[i * 4] = char(val & 0xFF);
			data[i * 4 + 1] = char((val >> 8) & 0xFF);
			data[i * 4 + 2] = char((val >> 16) & 0xFF);
			data[i * 4 + 3] = char((val >> 24) & 0xFF);
		}
		return data;
	}

	// public

	void FatTable::read(QFile& file, const BootView& boot)
	{
		const qint64 fatSizeBytes = boot.fatSectors() * boot.bytesPerSector();

		if (!file.seek(boot.fatOffset()))
		{
			qCritical() << "Failed to seek FAT offset:" << boot.fatOffset();
			return;
		}

		QByteArray buf = file.read(fatSizeBytes);
		if (buf.size() != fatSizeBytes)
		{
			qCritical() << "Failed to read FAT: expected" << fatSizeBytes << "bytes, got" << buf.size();
			return;
		}
		m_type = boot.fatType();
		m_lastFree = 2;

		switch (boot.fatType())
		{
		case Type::FAT12:
			parseFat12(buf);
			break;
		case Type::FAT16:
			parseFat16(buf);
			break;
		case Type::FAT32:
			parseFat32(buf);
			break;
		default:
			qWarning() << "Unknown FAT type";
			break;
		}
	}

	void FatTable::write(QFile& file, const BootView& boot)
	{
		if (!(file.openMode() & QIODevice::ReadWrite))
		{
			qCritical() << "File not opened in ReadWrite mode";
			return;
		}

		QByteArray buf;
		switch (boot.fatType())
		{
		case Type::FAT12:
			buf = packFat12();
			break;
		case Type::FAT16:
			buf = packFat16();
			break;
		case Type::FAT32:
			buf = packFat32();
			break;
		default:
			qWarning() << "Unknown FAT type";
			return;
		}
		const qint64 fatSizeBytes = boot.fatSectors() * boot.bytesPerSector();
		if (buf.size() != fatSizeBytes)
		{
			qWarning() << "FAT buffer size mismatch: expected" << fatSizeBytes << "got" << buf.size();
		}

		for (quint32 i = 0; i < boot.numFATs(); ++i)
		{
			qint64 offset = boot.fatOffset() + i * boot.fatSectors() * boot.bytesPerSector();
			if (!file.seek(offset))
			{
				qCritical() << "Failed to seek FAT offset:" << offset;
				continue;
			}
			if (file.write(buf) != buf.size())
			{
				qCritical() << "Failed to write FAT copy" << i;
			}
		}
	}

	quint32 FatTable::getNextCluster(quint32 cluster) const
	{
		if (cluster >= static_cast< quint32 >(m_entries.size()))
		{
			qWarning() << "Cluster index out of range:" << cluster;
			return cluster;
		}
		return m_entries[cluster];
	}

	bool FatTable::isEOF(quint32 val) const
	{
		switch (m_type)
		{
		case Type::FAT12:
			return val >= 0x0FF8;
		case Type::FAT16:
			return val >= 0xFFF8;
		case Type::FAT32:
			return val >= 0x0FFFFFF8;
		default:
			return false;
		}
	}
	QVector< quint32 > FatTable::getClusterChain(quint32 startCluster) const
	{
		QVector< quint32 > chain;
		QSet< quint32 > visited;

		quint32 current = startCluster;
		while (current != 0 && current < static_cast< quint32 >(m_entries.size()))
		{
			if (visited.contains(current))
			{
				qWarning() << "Cycle detected in FAT chain at cluster" << current;
				break;
			}
			visited.insert(current);
			chain.push_back(current);

			quint32 next = getNextCluster(current);
			if (isEOF(next))
				break;
			current = next;
		}
		return chain;
	}
	QVector< quint32 > FatTable::allocateCluster(size_t count)
	{
		QVector< quint32 > allocated;
		allocated.reserve(static_cast< int >(count));

		quint32 prev = 0;
		for (size_t i = 0; i < count; ++i)
		{
			int freeIdx = -1;

			for (int j = m_lastFree; j < m_entries.size(); ++j)
			{
				if (m_entries[j] == 0)
				{
					freeIdx = j;
					m_lastFree = j + 1;
					break;
				}
			}
			if (freeIdx == -1)
			{
				for (int j = 2; j < m_lastFree; ++j)
				{
					if (m_entries[j] == 0)
					{
						freeIdx = j;
						m_lastFree = j + 1;
						break;
					}
				}
			}

			if (freeIdx == -1)
			{
				qCritical() << "No free clusters available";
				break;
			}

			allocated.push_back(freeIdx);

			if (prev != 0)
				m_entries[prev] = freeIdx;
			prev = freeIdx;
		}

		if (prev != 0)
		{
			switch (m_type)
			{
			case Type::FAT12:
				m_entries[prev] = 0x0FFF;
				break;
			case Type::FAT16:
				m_entries[prev] = 0xFFFF;
				break;
			case Type::FAT32:
				m_entries[prev] = 0x0FFFFFFF;
				break;
			}
		}
		return allocated;
	}
	void FatTable::freeClusters(quint32 startCluster)
	{
		QSet< quint32 > visited;
		quint32 current = startCluster;

		while (current != 0 && current < static_cast< quint32 >(m_entries.size()))
		{
			if (visited.contains(current))
			{
				qWarning() << "Cycle detected while freeing chain at cluster" << current;
				break;
			}
			visited.insert(current);

			quint32 next = getNextCluster(current);
			m_entries[current] = 0;
			if (current < static_cast< quint32 >(m_lastFree))
				m_lastFree = int(current);

			if (isEOF(next))
				break;
			current = next;
		}
	}

}	 // namespace fat
