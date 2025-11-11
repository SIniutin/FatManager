#ifndef RIGHTPANEL_HPP
#define RIGHTPANEL_HPP

#include "PanelBase.hpp"
#include "controller/FatFileSystemModel.hpp"

#include <QSharedPointer>
#include <QTableView>

namespace fat
{
	class FatFileSystem;
	class DirEntry;
}	 // namespace fat

class RightPanel : public QTableView, public PanelBase
{
	Q_OBJECT

  public:
	explicit RightPanel(QWidget *parent = nullptr);
	explicit RightPanel(const QString &imagePath, QWidget *parent = nullptr);
	~RightPanel() override;

	void openImage(const QString &path);

	void makeDir();
	void copySelectionTo(PanelBase *target) override;
	void moveSelectionTo(PanelBase *target) override;
	void deleteSelection() override;
	void mountSelectedFile() override;
	void calculateSize() override;

	const QSharedPointer< fat::DirEntry > entryAt(const QModelIndex &viewIdx) const;

  protected:
	void keyPressEvent(QKeyEvent *event) override;

  private:
	void navigateTo(const QModelIndex &idx);

	QVector< FileInfo > collectSelection() const override;
	void receiveFiles(const QVector< FileInfo > &files, bool move) override;

	FatFileSystemModel *model = nullptr;
	fat::FatFileSystem *fat = nullptr;
};

#endif
