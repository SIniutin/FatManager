#ifndef FACTORY_H
#define FACTORY_H

#include <QAction>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QToolBar>
#include <QVector>
#include <QWidget>
#include <functional>

class Factory
{
  public:
	QMenu *createMenu(const QString &title, const QVector< QAction * > &actions = {}, QWidget *parent = nullptr);
	QMenuBar *createMenuBar(const QVector< QMenu * > &menus = {}, QWidget *parent = nullptr);
	QAction *createAction(const QString &title, std::function< void() > action = nullptr, const QKeySequence &shortcut = {});
	QPushButton *createPushButton(const QString &text, std::function< void() > onPush = nullptr, QWidget *parent = nullptr);
	QPushButton *createPushButton(const QString &text, std::function< void() > onPush, const QKeySequence &shortcut, QWidget *parent);
	QToolBar *createToolBar(QWidget *parent = nullptr);
};

#endif
