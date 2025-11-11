#ifndef FATPARSER_FATTABLE_HPP
#define FATPARSER_FATTABLE_HPP

#include <QByteArray>
#include <QFile>
#include <QVector>

namespace fat
{
	class BootView;
	enum class Type : quint8;
	class FatTable
	{
	  public:
		FatTable() = default;

		void read(QFile& file, const BootView& boot);
		void write(QFile& file, const BootView& boot);

		quint32 getNextCluster(quint32 cluster) const;
		bool isEOF(quint32 val) const;

		QVector< quint32 > getClusterChain(quint32 startCluster) const;

		QVector< quint32 > allocateCluster(size_t count);
		void freeClusters(quint32 startCluster);
		const QVector< quint32 >& entries() const { return m_entries; }

	  private:
		QVector< quint32 > m_entries = {};
		Type m_type;

		int m_lastFree = 2;

		void parseFat12(const QByteArray& data);
		void parseFat16(const QByteArray& data);
		void parseFat32(const QByteArray& data);

		QByteArray packFat12() const;
		QByteArray packFat16() const;
		QByteArray packFat32() const;
	};
}	 // namespace fat

#endif
