#ifndef LEFTPANEL_HPP
#define LEFTPANEL_HPP

#include "PanelBase.hpp"

#include <QTableView>

class QFileSystemModel;

class LeftPanel : public QTableView, public PanelBase
{
	Q_OBJECT

  public:
	explicit LeftPanel(QWidget *parent = nullptr);
	~LeftPanel();

	void retranslate();
	void changeEvent(QEvent *event) override;

	void makeDir() override;
	void moveSelectionTo(PanelBase *target) override;
	void copySelectionTo(PanelBase *target) override;
	void deleteSelection() override;
	void mountSelectedFile() override;
	void calculateSize() override;

	void openImage(const QString &path) override { Q_UNUSED(path); }

	virtual QVector< FileInfo > collectSelection() const override;
	virtual void receiveFiles(const QVector< FileInfo > &, bool move) override;
  signals:
	void fileSelected(const QString &path);

  private:
	QFileSystemModel *model;

  protected:
	void keyPressEvent(QKeyEvent *event) override;
};

#endif
