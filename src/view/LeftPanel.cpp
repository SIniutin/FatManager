#include "view/LeftPanel.hpp"

#include "controller/LocalFileSystemModel.hpp"
#include "utils.hpp"

#include <QDebug>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMessageBox>
#include <QModelIndexList>
#include <QSet>
#include <QStack>
#include <QTreeView>

LeftPanel::LeftPanel(QWidget *parent) : QTableView(parent), PanelBase()
{
	setShowGrid(false);
	horizontalHeader()->setVisible(true);
	verticalHeader()->setVisible(false);
	setSelectionBehavior(QAbstractItemView::SelectRows);

	model = new FileSystem(this);
	model->setRootPath(QDir::rootPath());

	model->setFilter(QDir::AllEntries | QDir::Hidden | QDir::System);

	setModel(model);
	setRootIndex(model->index(QDir::currentPath()));

	connect(
		this,
		&QTableView::doubleClicked,
		this,
		[this](const QModelIndex &idx)
		{
			if (!idx.isValid())
				return;
			QFileInfo info = model->fileInfo(idx);
			if (info.isDir())
				setRootIndex(model->index(info.absoluteFilePath()));
			else
			{
				QString path = model->filePath(idx);
				QDesktopServices::openUrl(QUrl::fromLocalFile(path));
			}
		});
}
LeftPanel::~LeftPanel() {}

void LeftPanel::makeDir()
{
	QString name = QInputDialog::getText(this, tr("Create folder"), tr("New folder name :"));
	if (name.isEmpty())
		return;

	QModelIndex current = currentIndex();
	QString dirPath = model->filePath(current);
	QFileInfo fi(dirPath);
	if (!fi.isDir())
		dirPath = fi.dir().path();

	QDir dir(dirPath);
	handleError(!dir.mkdir(name), tr("Failed to create directory"));
}

void LeftPanel::copySelectionTo(PanelBase *target)
{
	auto files = collectSelection();
	target->receiveFiles(files, false);
}

void LeftPanel::moveSelectionTo(PanelBase *target)
{
	auto files = collectSelection();
	target->receiveFiles(files, true);
	deleteSelection();
}
void LeftPanel::deleteSelection()
{
	QModelIndexList indexes = selectionModel()->selectedRows();
	int deleted = 0;

	for (const QModelIndex &index : indexes)
	{
		QString path = model->filePath(index);
		QFileInfo info(path);
		if (info.isDir())
		{
			QDir dir(path);
			if (dir.removeRecursively())
				++deleted;
		}
		else
		{
			if (QFile::remove(path))
				++deleted;
		}
	}

	if (deleted > 0)
		QMessageBox::information(this, tr("Deletion"), tr("Deleted:") + " " + QString::number(deleted) + " " + tr("file(s)"));
}

void LeftPanel::mountSelectedFile()
{
	QString path = model->filePath(currentIndex());
	QFileInfo info(path);
	if (!info.isFile())
		return;

	emit fileSelected(path);
}

void LeftPanel::calculateSize()
{
	QModelIndexList indexes = selectionModel()->selectedRows();
	quint64 totalSize = 0;

	std::function< quint64(const QString &) > computeDirSize;
	computeDirSize = [&](const QString &dirPath) -> quint64
	{
		quint64 size = 0;
		QDir dir(dirPath);
		for (const QFileInfo &entry : dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot))
		{
			if (entry.isDir())
			{
				size += computeDirSize(entry.absoluteFilePath());
			}
			else
			{
				size += entry.size();
			}
		}
		return size;
	};

	for (const QModelIndex &index : indexes)
	{
		QString path = model->filePath(index);
		QFileInfo info(path);

		if (info.isDir())
		{
			totalSize += computeDirSize(path);
		}
		else if (info.isFile())
		{
			totalSize += info.size();
		}
	}

	QMessageBox::information(this, tr("Size"), tr("Total size:") + " " + QString::number(totalSize) + " " + tr("bytes"));
}

void LeftPanel::keyPressEvent(QKeyEvent *event)
{
	switch (event->key())
	{
	case Qt::Key_Return:
	case Qt::Key_Enter:
	case Qt::Key_Space:
	{
		QModelIndex idx = currentIndex();
		if (!idx.isValid())
			return;

		QFileInfo info = model->fileInfo(idx);
		if (info.isDir())
		{
			setRootIndex(model->index(info.absoluteFilePath()));
		}
		else
		{
			QString path = model->filePath(idx);
			QDesktopServices::openUrl(QUrl::fromLocalFile(path));
		}
		break;
	}
	case Qt::Key_Backspace:
	case Qt::Key_Left:
	{
		QString currentPath = model->filePath(rootIndex());
		QDir dir(currentPath);
		if (dir.cdUp())
		{
			QModelIndex parentIdx = model->index(dir.absolutePath());
			setRootIndex(parentIdx);
			auto sm = selectionModel();
			if (sm)
				sm->clear();

			if (model->rowCount(rootIndex()) > 0)
				setCurrentIndex(model->index(0, 0, rootIndex()));
		}
		break;
	}

	default:
		QTableView::keyPressEvent(event);
	}
}

void LeftPanel::retranslate()
{
	horizontalHeader()->setVisible(true);
	model->setHeaderData(0, Qt::Horizontal, tr("Name"));
	model->setHeaderData(1, Qt::Horizontal, tr("Size"));
	model->setHeaderData(2, Qt::Horizontal, tr("Type"));
	model->setHeaderData(3, Qt::Horizontal, tr("Date Modified"));
}
void LeftPanel::changeEvent(QEvent *event)
{
	if (event->type() == QEvent::LanguageChange)
	{
		retranslate();
	}
	QTableView::changeEvent(event);
}

QVector< FileInfo > LeftPanel::collectSelection() const
{
	QVector< FileInfo > files;
	if (!model)
		return files;

	auto rows = selectionModel()->selectedRows(0);
	for (const QModelIndex &idx : rows)
	{
		QString path = model->filePath(idx);
		QFileInfo info(path);

		std::function< FileInfo(const QFileInfo &) > collect = [&](const QFileInfo &entry) -> FileInfo
		{
			FileInfo fi;
			fi.name = entry.fileName();
			fi.isDir = entry.isDir();

			if (entry.isDir())
			{
				QDir dir(entry.absoluteFilePath());
				for (const QFileInfo &ch : dir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries))
				{
					fi.children.append(collect(ch));
				}
			}
			else
			{
				QFile f(entry.absoluteFilePath());
				if (f.open(QIODevice::ReadOnly))
					fi.data = f.readAll();
			}
			return fi;
		};

		files.append(collect(info));
	}
	return files;
}

void LeftPanel::receiveFiles(const QVector< FileInfo > &files, bool move)
{
	Q_UNUSED(move)

	QString targetDir = model->filePath(currentIndex());
	if (!QFileInfo(targetDir).isDir())
		targetDir = QFileInfo(targetDir).absolutePath();

	std::function< void(const QVector< FileInfo > &, const QString &) > saveRecursive;
	saveRecursive = [&](const QVector< FileInfo > &list, const QString &basePath)
	{
		for (const auto &f : list)
		{
			QString outPath = basePath + "/" + f.name;
			if (f.isDir)
			{
				QDir().mkdir(outPath);
				saveRecursive(f.children, outPath);
			}
			else
			{
				QFile out(outPath);
				if (out.open(QIODevice::WriteOnly))
					out.write(f.data);
			}
		}
	};

	saveRecursive(files, targetDir);

	model->setRootPath(model->rootPath());
}
