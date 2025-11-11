#include "view/MainWindow.hpp"

#include "Factory.hpp"
#include "view/LeftPanel.hpp"
#include "view/MenuBar.hpp"
#include "view/RightPanel.hpp"
#include "view/ToolBar.hpp"

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QVector>

MainWindow::MainWindow(QWidget *parent, const QString &title, int height, int width, Factory *guifactory) :
	QMainWindow(parent), factory{ guifactory }
{
	qApp->installEventFilter(this);
	setWindowTitle(title);
	resize(width, height);

	mainWidget = new QWidget(this);
	setCentralWidget(mainWidget);

	windowLayout = new QHBoxLayout();

	const QStringList args = qApp->arguments();
	right = (args.size() > 1) ? new RightPanel(args.at(1), mainWidget) : new RightPanel(mainWidget);
	left = new LeftPanel(mainWidget);

	left->setFocusPolicy(Qt::NoFocus);
	right->setFocusPolicy(Qt::NoFocus);
	setFocusPolicy(Qt::NoFocus);

	windowLayout->addWidget(left);
	windowLayout->addWidget(right);

	menuBar = new MenuBar(factory, this);
	setMenuBar(menuBar);

	toolbar = new ToolBar(this);

	auto *vbox = new QVBoxLayout;
	vbox->addLayout(windowLayout);
	vbox->addWidget(toolbar);
	mainWidget->setLayout(vbox);

	connectMenuBar();
	connectToolBar();
	connectPanels();
}

void MainWindow::toggleFocus()
{
	if (left->hasFocus() || left->isAncestorOf(QApplication::focusWidget()))
		right->setFocus();
	else
		left->setFocus();
}

void MainWindow::showAboutDialog()
{
	static const QString text =
		tr("Two windowed manager to work with FAT\n"
		   "Author: github.com@SInuytin\n"
		   "Version: 0.1.4 • Qt 5.12.2 • C++17\n");
	QMessageBox::about(this, tr("About program"), text);
}

void MainWindow::mountFromDialog()
{
	const QString imagePath =
		QFileDialog::getOpenFileName(this, tr("Choose ISO/Image"), QDir::currentPath(), tr("Binary images (*.bin);;All files (*)"));
	if (!imagePath.isEmpty())
		right->openImage(imagePath);
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
	if (event->type() != QEvent::KeyPress)
		return QMainWindow::eventFilter(obj, event);

	const auto *keyEvent = static_cast< const QKeyEvent * >(event);
	const int key = keyEvent->key();

	switch (key)
	{
	case Qt::Key_Tab:
		toggleFocus();
		return true;
	case Qt::Key_F1:
		showAboutDialog();
		return true;
	case Qt::Key_F2:
		if (activePanel() == left)
			left->mountSelectedFile();
		return true;
	case Qt::Key_F3:
		activePanel()->calculateSize();
		return true;
	case Qt::Key_F4:
		mountFromDialog();
		return true;
	case Qt::Key_F5:
		activePanel()->copySelectionTo(otherPanel());
		return true;
	case Qt::Key_F6:
		activePanel()->moveSelectionTo(otherPanel());
		return true;
	case Qt::Key_F7:
		activePanel()->makeDir();
		return true;
	case Qt::Key_F8:
		activePanel()->deleteSelection();
		return true;
	case Qt::Key_F10:
		close();
		return true;
	default:
		break;
	}
	return QMainWindow::eventFilter(obj, event);
}

void MainWindow::connectPanels()
{
	connect(left, &LeftPanel::fileSelected, right, &RightPanel::openImage);
}

void MainWindow::connectToolBar()
{
	connect(toolbar, &ToolBar::aboutRequested, this, &MainWindow::showAboutDialog);
	connect(toolbar, &ToolBar::mountDialogRequested, this, &MainWindow::mountFromDialog);

	connect(toolbar, &ToolBar::mountRequested, this, [this]() { activePanel()->mountSelectedFile(); });
	connect(toolbar, &ToolBar::calculateSizeRequested, this, [this]() { activePanel()->calculateSize(); });
	connect(toolbar, &ToolBar::copyRequested, this, [this]() { activePanel()->copySelectionTo(otherPanel()); });
	connect(toolbar, &ToolBar::moveRequested, this, [this]() { activePanel()->moveSelectionTo(otherPanel()); });
	connect(toolbar, &ToolBar::mkdirRequested, this, [this]() { activePanel()->makeDir(); });
	connect(toolbar, &ToolBar::deleteRequested, this, [this]() { activePanel()->deleteSelection(); });
	connect(toolbar, &ToolBar::exitRequested, this, &MainWindow::close);
}
void MainWindow::connectMenuBar()
{
	connect(menuBar, &MenuBar::aboutRequested, this, &MainWindow::showAboutDialog);
	connect(menuBar, &MenuBar::languageChanged, this, &MainWindow::retranslate);
}

void MainWindow::retranslate()
{
	menuBar->retranslate();
}
PanelBase *MainWindow::activePanel() const
{
	QWidget *focused = QApplication::focusWidget();
	if (left->hasFocus() || left->isAncestorOf(focused))
		return left;
	if (right->hasFocus() || right->isAncestorOf(focused))
		return right;
	return left;
}

PanelBase *MainWindow::otherPanel() const
{
	return (activePanel() == left) ? static_cast< PanelBase * >(right) : static_cast< PanelBase * >(left);
}
