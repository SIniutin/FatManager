#ifndef MENUBAR_HPP
#define MENUBAR_HPP

#include <QMenuBar>
#include <QTranslator>

class Factory;

class MenuBar : public QMenuBar
{
	Q_OBJECT

  public:
	explicit MenuBar(Factory *factory, QWidget *parent = nullptr);

	void retranslate();
	void changeEvent(QEvent *event) override;
	void setLanguage(const QString &code);

  signals:
	void aboutRequested();
	void languageChanged();

  private:
	Factory *factory;
	QTranslator translator;

	QMenu *fileMenu;
	QMenu *viewMenu;
	QMenu *optionsMenu;
	QMenu *helpMenu;
	QMenu *languageMenu;

	QAction *mountAction;
	QAction *dismountAction;
	QAction *exitAction;

	QAction *refreshAction;
	QAction *showHiddenAction;
	QAction *sortByAction;

	QAction *preferencesAction;
	QAction *shortcutsAction;
	QAction *langRuAction;
	QAction *langEnAction;

	QAction *infoAction;
	QAction *checkUpdatesAction;
	QAction *aboutAction;

	void createMenus();
	void connectSignals();
};

#endif	  // MENUBAR_HPP
