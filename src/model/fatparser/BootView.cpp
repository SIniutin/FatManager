#include "model/fatparser/BootView.hpp"

#include "model/fatparser/ondisk.hpp"

#include <QByteArray>
#include <QString>
#include <QtEndian>
#include <QtGlobal>

namespace fat
{

	void BootView::loadBoot(const QByteArray& buffer)
	{
		Q_ASSERT(buffer.size() >= static_cast< int >(sizeof(BootSector)));

		memcpy(&boot, buffer.constData(), sizeof(BootSector));

		loaded = true;

		const quint8* sig = reinterpret_cast< const quint8* >(buffer.constData());
		signedOk = (sig[510] == 0x55 && sig[511] == 0xAA);
	}

	Type BootView::fatType() const noexcept
	{
		quint32 clusters = clusterCount();
		if (clusters < Consts::FAT12_MAX_CLUSTERS)
			return Type::FAT12;
		else if (clusters < Consts::FAT16_MAX_CLUSTERS)
			return Type::FAT16;
		else
			return Type::FAT32;
	}

}	 // namespace fat
