#ifndef TOOLBAR_H
#define TOOLBAR_H

#include <QHBoxLayout>
#include <QPushButton>
#include <QToolBar>
#include <QWidget>

class ToolBar : public QWidget
{
	Q_OBJECT

  public:
	explicit ToolBar(QWidget *parent = nullptr);

  signals:
	void aboutRequested();
	void mountRequested();
	void mountDialogRequested();
	void calculateSizeRequested();
	void copyRequested();
	void moveRequested();
	void mkdirRequested();
	void deleteRequested();
	void exitRequested();
};

#endif
