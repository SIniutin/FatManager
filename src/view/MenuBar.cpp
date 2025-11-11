#include "view/MenuBar.hpp"

#include "Factory.hpp"

#include <QApplication>
#include <QMessageBox>
#include <QSettings>

MenuBar::MenuBar(Factory *factory, QWidget *parent) : QMenuBar(parent), factory(factory)
{
	createMenus();
	connectSignals();
	retranslate();
}

void MenuBar::createMenus()
{
	fileMenu = addMenu("");
	viewMenu = addMenu("");
	optionsMenu = addMenu("");
	helpMenu = addMenu("");
	languageMenu = new QMenu(this);

	// FILE
	mountAction = new QAction(this);
	dismountAction = new QAction(this);
	exitAction = new QAction(this);

	fileMenu->addAction(mountAction);
	fileMenu->addAction(dismountAction);
	fileMenu->addSeparator();
	fileMenu->addAction(exitAction);

	// VIEW
	refreshAction = new QAction(this);
	showHiddenAction = new QAction(this);
	sortByAction = new QAction(this);

	viewMenu->addAction(refreshAction);
	viewMenu->addAction(showHiddenAction);
	viewMenu->addAction(sortByAction);

	// OPTIONS
	preferencesAction = new QAction(this);
	shortcutsAction = new QAction(this);
	langRuAction = new QAction(this);
	langEnAction = new QAction(this);

	languageMenu->addAction(langRuAction);
	languageMenu->addAction(langEnAction);

	optionsMenu->addAction(preferencesAction);
	optionsMenu->addMenu(languageMenu);
	optionsMenu->addAction(shortcutsAction);

	// HELP
	infoAction = new QAction(this);
	checkUpdatesAction = new QAction(this);
	aboutAction = new QAction(this);

	helpMenu->addAction(infoAction);
	helpMenu->addAction(checkUpdatesAction);
	helpMenu->addSeparator();
	helpMenu->addAction(aboutAction);
}

void MenuBar::connectSignals()
{
	connect(aboutAction, &QAction::triggered, this, &MenuBar::aboutRequested);

	connect(langRuAction, &QAction::triggered, this, [this] { setLanguage("ru"); });
	connect(langEnAction, &QAction::triggered, this, [this] { setLanguage("en"); });

	connect(exitAction, &QAction::triggered, qApp, &QApplication::quit);
}

void MenuBar::retranslate()
{
	fileMenu->setTitle(tr("File"));
	viewMenu->setTitle(tr("View"));
	optionsMenu->setTitle(tr("Options"));
	helpMenu->setTitle(tr("Help"));
	languageMenu->setTitle(tr("Language"));

	mountAction->setText(tr("Mount image..."));
	dismountAction->setText(tr("Dismount"));
	exitAction->setText(tr("Exit"));
	exitAction->setShortcut(Qt::Key_F10);

	refreshAction->setText(tr("Refresh"));
	showHiddenAction->setText(tr("Show hidden files"));
	sortByAction->setText(tr("Sort by..."));

	preferencesAction->setText(tr("Preferences..."));
	shortcutsAction->setText(tr("Shortcuts"));

	langRuAction->setText(tr("Русский"));
	langEnAction->setText(tr("English"));

	infoAction->setText(tr("Info"));
	checkUpdatesAction->setText(tr("Check for updates..."));
	aboutAction->setText(tr("About"));
	aboutAction->setShortcut(Qt::Key_F1);
}

void MenuBar::setLanguage(const QString &code)
{
	qApp->removeTranslator(&translator);
	if (translator.load(":/translations/" + code + ".qm"))
	{
		qApp->installTranslator(&translator);
		QSettings().setValue("language", code);
		emit languageChanged();
	}
	else
	{
		QMessageBox::warning(this, tr("Error"), tr("Failed to load translation."));
	}
}

void MenuBar::changeEvent(QEvent *event)
{
	if (event->type() == QEvent::LanguageChange)
	{
		retranslate();
	}
	QMenuBar::changeEvent(event);
}
