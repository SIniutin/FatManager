#include "model/fatparser/DirEntry.hpp"

#include <QByteArray>
#include <QTimeZone>
#include <QtEndian>

using namespace fat;

static inline quint16 le16at(const quint16 byte)
{
	return qFromLittleEndian< quint16 >(byte);
}

static inline quint32 le32at(const quint32 byte)
{
	return qFromLittleEndian< quint32 >(byte);
}

static inline QDateTime utcDateTime(const QDate& date, const QTime& time)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	return QDateTime(date, time, QTimeZone::UTC);
#else
	return QDateTime(date, time, Qt::UTC);
#endif
}

DirEntry::DirEntry(const FatEntry& entry, WeakPtr parent_, const QString& lfn, quint64 offset_) :
	raw(entry), parent(parent_), offset(offset_)
{
	const quint8 attrByte = entry.attr;
	attrs = Attrs(QFlag(attrByte));

	shortName = makeShort83(raw);
	buildNames(lfn);

	QString parentPath;
	if (auto p = parent_.lock())
	{
		parentPath = p->path();
	}
	else
	{
		parentPath = "/";
	}

	QString dn = name.isEmpty() ? shortName : name;

	if (parentPath == "/" || parentPath.isEmpty())
		fullPath = "/" + dn;
	else if (parentPath.endsWith('/'))
		fullPath = parentPath + dn;
	else
		fullPath = parentPath + '/' + dn;

	initTimesFromRaw();
}

DirEntry::~DirEntry()
{
	children.clear();
}

bool DirEntry::isDeleted() const noexcept
{
	return raw.name[0] == 0xE5;
}

QString DirEntry::makeShort83(const FatEntry& e)
{
	auto trim = [](const quint8* p, int n)
	{
		int end = n;
		while (end > 0 && p[end - 1] == ' ')
			end--;
		return QByteArray(reinterpret_cast< const char* >(p), end);
	};
	auto safeLatin = [](const QByteArray& b)
	{
		QByteArray out = b;
		for (auto& ch : out)
			if (uchar(ch) < 0x20)
				ch = '_';
		return out;
	};
	QByteArray base = safeLatin(trim(e.name, 8));
	QByteArray ext = safeLatin(trim(e.ext, 3));

	if (!base.isEmpty() && e.name[0] == 0x05)
	{
		base[0] = char(0xE5);
	}

	return ext.isEmpty() ? QString::fromLatin1(base) : QString::fromLatin1(base) + "." + QString::fromLatin1(ext);
}

void DirEntry::buildNames(const QString& lfn)
{
	if (!lfn.isEmpty())
		name = lfn;
	else
		name.clear();
}

QDateTime DirEntry::dosDateTime(quint16 date, quint16 time, int tenths100)
{
	auto d = dosDate(date);

	int hour = (time >> 11) & 0x1F;
	int minute = (time >> 5) & 0x3F;
	int second = (time & 0x1F) * 2;

	int ms = (tenths100 % 100) * 10;
	second += (tenths100 / 100);

	if (second > 59)
		second = 59;

	QTime t(hour, minute, second, ms);
	return utcDateTime(d, t);
}

QDate DirEntry::dosDate(quint16 date)
{
	int year = ((date >> 9) & 0x7F) + 1980;
	int month = (date >> 5) & 0x0F;
	int day = (date & 0x1F);
	return QDate(year, month, day);
}

void DirEntry::initTimesFromRaw()
{
	auto crtDate = le16at(raw.createDate);
	auto wrtDate = le16at(raw.writeDate);
	auto accDate = le16at(raw.lastAccessDate);

	createdUTC = crtDate ? dosDateTime(crtDate, le16at(raw.createTime), raw.createTimeTenth) : QDateTime();
	modifiedUTC = wrtDate ? dosDateTime(wrtDate, le16at(raw.writeTime)) : QDateTime();

	if (accDate != 0)
	{
		QDate d = dosDate(accDate);
		accessedUTC = utcDateTime(d, QTime(0, 0, 0));
	}
	else
	{
		accessedUTC = QDateTime();
	}
}
