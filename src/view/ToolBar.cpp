#include "view/ToolBar.hpp"

#include <QHBoxLayout>
#include <QPushButton>
#include <QWidget>

ToolBar::ToolBar(QWidget *parent) : QWidget(parent)
{
	QHBoxLayout *layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);

	auto addButton = [&](const QString &text, auto signal)
	{
		QPushButton *btn = new QPushButton(text, this);
		connect(btn, &QPushButton::clicked, this, signal);
		layout->addWidget(btn);
	};

	addButton(tr("F1 About"), &ToolBar::aboutRequested);
	addButton(tr("F2 Mount"), &ToolBar::mountRequested);
	addButton(tr("F3 Size"), &ToolBar::calculateSizeRequested);
	addButton(tr("F4 Mount..."), &ToolBar::mountDialogRequested);
	addButton(tr("F5 Copy"), &ToolBar::copyRequested);
	addButton(tr("F6 Move"), &ToolBar::moveRequested);
	addButton(tr("F7 Mkdir"), &ToolBar::mkdirRequested);
	addButton(tr("F8 Delete"), &ToolBar::deleteRequested);
	addButton(tr("F10 Exit"), &ToolBar::exitRequested);
}
