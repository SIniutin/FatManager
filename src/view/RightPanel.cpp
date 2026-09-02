#include "view/RightPanel.hpp"

#include "controller/FatFileSystemModel.hpp"
#include "model/fatparser/DirEntry.hpp"
#include "model/fatparser/FatFileSystem.hpp"
#include "utils.hpp"

#include <QDebug>
#include <QFileDialog>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMessageBox>

RightPanel::RightPanel(QWidget *parent) : QTableView(parent), model(nullptr), fat(nullptr)
{
	setSelectionMode(QAbstractItemView::ExtendedSelection);
	setEditTriggers(QAbstractItemView::NoEditTriggers);
	setShowGrid(false);
	horizontalHeader()->setVisible(true);
	verticalHeader()->setVisible(false);
	setSelectionBehavior(QAbstractItemView::SelectRows);
	setSortingEnabled(true);

	connect(this, &QTableView::doubleClicked, this, [this](const QModelIndex &idx) { navigateTo(idx); });
}

RightPanel::RightPanel(const QString &imagePath, QWidget *parent) : RightPanel(parent)
{
	openImage(imagePath);
}

RightPanel::~RightPanel()
{
	delete model;
	delete fat;
}

void RightPanel::navigateTo(const QModelIndex &idx)
{
	if (!idx.isValid() || !model)
		return;

	auto entry = model->fileEntry(idx);
	if (!entry)
		return;

	if (entry->isDir())
	{
		QString dn = entry->displayName();

		qDebug() << "going to " << dn;
		if (dn == ".")
			return;

		if (dn == "..")
		{
			auto parent = model->currentDir() ? model->currentDir()->parentDir() : nullptr;
			qDebug() << (model->currentDir()->parentDir().data() == nullptr ? "nullptr" : "1");
			// qDebug() << "parent is " <<  (model->currentDir() ? ) : "nullptr");
			model->setCurrentDir(parent);
		}
		else
		{
			model->setCurrentDir(entry);
		}

		selectionModel()->clear();
		if (model->rowCount() > 0)
			setCurrentIndex(model->index(0, 0));
	}
	else
	{
		QByteArray data = fat->readFile(entry);
		QMessageBox::information(this, tr("File Open"), tr("File '%1' opened, size %2 bytes.").arg(entry->displayName()).arg(data.size()));
	}
}

void RightPanel::openImage(const QString &path)
{
	delete model;
	model = nullptr;
	delete fat;
	fat = nullptr;

	if (handleError(!QFile::exists(path), tr("Selected path to image doesn't exist")))
		return;

	fat = new fat::FatFileSystem(path);
	model = new FatFileSystemModel(fat, this);

	if (!model)
	{
		handleError(true, tr("Model not created, FAT parsing failed"));
		return;
	}

	setModel(model);
	model->setCurrentDir(nullptr);
	sortByColumn(0, Qt::AscendingOrder);

	auto *hh = horizontalHeader();
	hh->setStretchLastSection(false);

	if (model->columnCount() > 2)
		hh->setSectionResizeMode(2, QHeaderView::ResizeToContents);
	if (model->columnCount() > 1)
		hh->setSectionResizeMode(1, QHeaderView::ResizeToContents);
	if (model->columnCount() > 0)
		hh->setSectionResizeMode(0, QHeaderView::Stretch);
}

void RightPanel::makeDir()
{
	if (!model || !fat)
		return;

	bool ok = false;
	QString dirName = QInputDialog::getText(this, tr("Create Directory"), tr("New dir name:"), QLineEdit::Normal, {}, &ok);

	if (!ok || dirName.isEmpty())
		return;

	model->createDir(dirName);
	model->setCurrentDir(model->currentDir());
}

void RightPanel::copySelectionTo(PanelBase *target)
{
	auto files = collectSelection();
	target->receiveFiles(files, false);
}

void RightPanel::moveSelectionTo(PanelBase *target)
{
	auto files = collectSelection();
	target->receiveFiles(files, true);
	deleteSelection();	  // только если move
}

void RightPanel::deleteSelection()
{
	if (!model || !fat)
		return;

	const auto rows = selectionModel()->selectedRows(0);
	if (rows.isEmpty())
		return;

	if (QMessageBox::question(this, tr("Удаление"), tr("Удалить %1 элемент(ов)?").arg(rows.size())) != QMessageBox::Yes)
		return;

	for (const auto &idx : rows)
		model->removeFile(idx);

	model->setCurrentDir(model->currentDir());
}

void RightPanel::mountSelectedFile()
{
	QMessageBox::information(this, tr("Mount"), tr("Монтирование выбраного файла доступно только с левой панели."));
}

void RightPanel::calculateSize()
{
	if (!model || !fat)
		return;

	quint64 totalSize = 0;
	const auto rows = selectionModel()->selectedRows(0);

	std::function< void(QSharedPointer< fat::DirEntry >) > walk = [&](QSharedPointer< fat::DirEntry > entry)
	{
		if (!entry)
			return;

		if (entry->isDir())
		{
			auto children = fat->readDir(entry);
			for (auto ch : children)
			{
				walk(ch);
			}
		}
		else
		{
			totalSize += static_cast< quint64 >(entry->fileSize());
		}
	};

	if (rows.isEmpty())
	{
		for (int r = 0; r < model->rowCount(); ++r)
			walk(model->fileEntry(model->index(r, 0)));
	}
	else
	{
		for (const auto &idx : rows)
			walk(model->fileEntry(idx));
	}

	QMessageBox::information(this, tr("Размер"), tr("Итоговый размер: %1 байт").arg(totalSize));
}

void RightPanel::keyPressEvent(QKeyEvent *event)
{
	switch (event->key())
	{
	case Qt::Key_Return:
	case Qt::Key_Enter:
	case Qt::Key_Space:
		navigateTo(currentIndex());
		break;
	case Qt::Key_Backspace:
	case Qt::Key_Left:
		if (model)
		{
			auto parent = model->currentDir() ? model->currentDir()->parentDir() : nullptr;
			model->setCurrentDir(parent);
			selectionModel()->clear();
			if (model->rowCount() > 0)
				setCurrentIndex(model->index(0, 0));
		}
		break;
	default:
		QTableView::keyPressEvent(event);
	}
}

const QSharedPointer< fat::DirEntry > RightPanel::entryAt(const QModelIndex &viewIdx) const
{
	return model ? model->fileEntry(viewIdx) : QSharedPointer< fat::DirEntry >();
}

QVector< FileInfo > RightPanel::collectSelection() const
{
	QVector< FileInfo > files;
	if (!model || !fat)
		return files;

	std::function< FileInfo(QSharedPointer< fat::DirEntry >) > collect;
	collect = [&](QSharedPointer< fat::DirEntry > entry) -> FileInfo
	{
		FileInfo fi;
		fi.name = entry->displayName();
		fi.isDir = entry->isDir();

		if (entry->isDir())
		{
			auto children = fat->readDir(entry);
			for (auto ch : children)
			{
				fi.children.append(collect(ch));
			}
		}
		else
		{
			fi.data = fat->readFile(entry);
		}
		return fi;
	};

	for (const QModelIndex &idx : selectionModel()->selectedRows(0))
	{
		auto entry = model->fileEntry(idx);
		if (entry)
			files.append(collect(entry));
	}

	return files;
}

void RightPanel::receiveFiles(const QVector< FileInfo > &files, bool move)
{
	Q_UNUSED(move)

	if (!model || !fat)
		return;

	std::function< void(const QVector< FileInfo > &, QSharedPointer< fat::DirEntry >) > saveRecursive;
	saveRecursive = [&](const QVector< FileInfo > &list, QSharedPointer< fat::DirEntry > parent)
	{
		for (const auto &f : list)
		{
			if (f.isDir)
			{
				auto newDir = fat->makeDir(f.name, parent);
				if (newDir)
				{
					saveRecursive(f.children, newDir);
				}
			}
			else
			{
				fat->writeFile(&f.data, f.name, parent);
			}
		}
	};

	saveRecursive(files, model->currentDir());
	model->setCurrentDir(model->currentDir());
}
