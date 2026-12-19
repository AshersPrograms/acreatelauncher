#ifndef ICONCOMPLETION_H
#define ICONCOMPLETION_H

#include <QStringList>

class QLineEdit;

QStringList iconImageNameFilters();
QString resolveIconPath(const QString &text);
void installIconCompletion(QLineEdit *field);

#endif
