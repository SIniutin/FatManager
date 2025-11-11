#include "Factory.hpp"
#include "view/MainWindow.hpp"

#include <QApplication>
#include <QDebug>
#include <QMessageBox>
#include <QSettings>
#include <QTranslator>

int main(int argc, char *argv[])
{
	QString title = QObject::tr("fatmanager");
	if (argc > 2)
	{
		qWarning() << "Too many arguments too call";
		return 1;
	}
	QApplication app(argc, argv);
	QSettings settings;

	QString langCode = settings.value("language", "ru").toString();	   // "ru", "en"
	QTranslator translator;
	if (!translator.load(":/translations/" + langCode + ".qm"))
	{
		QString message = "Translation for language didn't build up: " + langCode;
		qWarning() << message;
		QMessageBox::critical(nullptr, "Loading error", message);
	}

	app.installTranslator(&translator);

	Factory *factory = new Factory();

	MainWindow w(nullptr, title, 480, 854, factory);
	w.show();

	return app.exec();
}
