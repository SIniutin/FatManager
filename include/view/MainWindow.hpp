#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include <QMainWindow>

class QHBoxLayout;
class QVBoxLayout;
class QWidget;
class ToolBar;
class MenuBar;
class PanelBase;
class LeftPanel;
class RightPanel;
class Factory;

class MainWindow : public QMainWindow
{
	Q_OBJECT

  public:
	explicit MainWindow(QWidget *parent = nullptr, const QString &title = "FatManager", int height = 480, int width = 854, Factory *factory = nullptr);
	~MainWindow() = default;

  private slots:
	void showAboutDialog();
	void mountFromDialog();
	void retranslate();

  private:
	void toggleFocus();
	void connectMenuBar();
	void connectToolBar();
	void connectPanels();

	PanelBase *activePanel() const;
	PanelBase *otherPanel() const;

  protected:
	bool eventFilter(QObject *obj, QEvent *event) override;

  private:
	MenuBar *menuBar;
	QWidget *mainWidget;
	QHBoxLayout *windowLayout;
	LeftPanel *left;
	RightPanel *right;
	ToolBar *toolbar;
	Factory *factory;
};

#endif
