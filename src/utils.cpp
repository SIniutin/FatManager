#include "utils.hpp"

#include <QDebug>
#include <QMessageBox>

bool handleError(bool predicate, QString message)
{
	if (predicate)
	{
		qWarning() << message;
		QMessageBox::warning(nullptr, "Error occured: ", message);
		return true;
	}
	return false;
}
