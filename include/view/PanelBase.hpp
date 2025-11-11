#ifndef PANELBASE_HPP
#define PANELBASE_HPP

#include <QByteArray>
#include <QString>
#include <QVector>

struct FileInfo
{
	QString name;
	QByteArray data;
	bool isDir = false;
	QVector< FileInfo > children;
};

class PanelBase
{
  public:
	virtual ~PanelBase() = default;

	virtual void mountSelectedFile() = 0;
	virtual void openImage(const QString &path) = 0;
	virtual void copySelectionTo(PanelBase *target) = 0;
	virtual void moveSelectionTo(PanelBase *target) = 0;
	virtual void makeDir() = 0;
	virtual void deleteSelection() = 0;
	virtual void calculateSize() = 0;

	virtual QVector< FileInfo > collectSelection() const = 0;
	virtual void receiveFiles(const QVector< FileInfo > &, bool move) = 0;
};

#endif
