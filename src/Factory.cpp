#include "Factory.hpp"

#include <QHBoxLayout>
#include <QMenuBar>
#include <QPushButton>
#include <QString>
#include <QToolBar>
#include <QVector>

QMenu *Factory::createMenu(const QString &title, const QVector< QAction * > &actions, QWidget *parent)
{
	QMenu *menu = new QMenu(title, parent);
	for (QAction *act : actions)
		menu->addAction(act);
	return menu;
}

QMenuBar *Factory::createMenuBar(const QVector< QMenu * > &menus, QWidget *parent)
{
	QMenuBar *bar = new QMenuBar(parent);
	for (QMenu *menu : menus)
		bar->addMenu(menu);
	return bar;
}

QAction *Factory::createAction(const QString &title, std::function< void() > onTriggered, const QKeySequence &shortcut)
{
	QAction *action = new QAction(title);
	if (!shortcut.isEmpty())
		action->setShortcut(shortcut);
	if (onTriggered)
		QObject::connect(action, &QAction::triggered, std::move(onTriggered));
	return action;
}

QPushButton *Factory::createPushButton(const QString &text, std::function< void() > onPush, QWidget *parent)
{
	QPushButton *button = new QPushButton(text, parent);
	if (onPush)
		QObject::connect(button, &QPushButton::clicked, std::move(onPush));
	return button;
}
QPushButton *Factory::createPushButton(const QString &text, std::function< void() > onPush, const QKeySequence &shortcut, QWidget *parent)
{
	QPushButton *button = createPushButton(text, onPush, parent);

	if (!shortcut.isEmpty())
		button->setShortcut(shortcut);
	return button;
}

QToolBar *Factory::createToolBar(QWidget *parent)
{
	auto *layout = new QHBoxLayout(parent);

	layout->setContentsMargins(6, 4, 6, 4);
	layout->setSpacing(6);

	QToolBar *bar = new QToolBar("Windows Toolbar", parent);
	return bar;
}
