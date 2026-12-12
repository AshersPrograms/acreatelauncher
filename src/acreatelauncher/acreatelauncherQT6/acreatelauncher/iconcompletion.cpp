#include "iconcompletion.h"

#include <QAbstractItemView>
#include <QCompleter>
#include <QDirIterator>
#include <QLineEdit>
#include <QStandardItemModel>
#include <QTimer>

#include <algorithm>

namespace {

const QString pixmapsDirectory = QStringLiteral("/usr/share/pixmaps");
constexpr int FileNameRole = Qt::UserRole + 1;
constexpr int FilePathRole = Qt::UserRole + 2;

QString directoryForPath(const QString &text)
{
    return QDir::cleanPath(resolveIconPath(text.left(text.lastIndexOf(u'/') + 1)));
}

QFileInfoList pixmaps()
{
    const QDir root(pixmapsDirectory);
    QFileInfoList entries = root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::IgnoreCase);
    QFileInfoList images;
    QDirIterator files(pixmapsDirectory, iconImageNameFilters(), QDir::Files, QDirIterator::Subdirectories);
    while (files.hasNext()) {
        files.next();
        images.append(files.fileInfo());
    }
    std::sort(images.begin(), images.end(), [](const QFileInfo &left, const QFileInfo &right) {
        const int compare = QString::compare(left.fileName(), right.fileName(), Qt::CaseInsensitive);
        return compare < 0 || (compare == 0 && left.absoluteFilePath() < right.absoluteFilePath());
    });
    entries += images;
    return entries;
}

class IconCompletion : public QCompleter
{
public:
    explicit IconCompletion(QLineEdit *lineEdit)
        : QCompleter(lineEdit), field(lineEdit), entries(new QStandardItemModel(this))
    {
        setModel(entries);
        setCompletionRole(FileNameRole);
        setCaseSensitivity(Qt::CaseInsensitive);
        setMaxVisibleItems(12);
        field->setCompleter(this);

        connect(field, &QLineEdit::textEdited, this, [this](const QString &text) { refresh(text); });
        connect(this, qOverload<const QString &>(&QCompleter::activated), this, [this](const QString &path) {
            if (path.endsWith(u'/'))
                QTimer::singleShot(0, this, [this] { refresh(field->text()); });
        });
    }

protected:
    QStringList splitPath(const QString &path) const override
    {
        return {path.section(u'/', -1)};
    }

    QString pathFromIndex(const QModelIndex &index) const override
    {
        return index.data(FilePathRole).toString();
    }

private:
    void refresh(const QString &text)
    {
        if (text.isEmpty()) {
            popup()->hide();
            return;
        }

        const bool isPath = text.contains(u'/');
        const QString directory = isPath ? directoryForPath(text) : QString{};
        const bool showHidden = isPath && text.section(u'/', -1).startsWith(u'.');
        if (!loaded || directory != currentDirectory || showHidden != hiddenEntries) {
            load(directory, showHidden);
            currentDirectory = directory;
            hiddenEntries = showHidden;
            loaded = true;
        }

        setFilterMode(isPath ? Qt::MatchStartsWith : Qt::MatchContains);
        setCompletionPrefix(text);
        if (setCurrentRow(0) && field->hasFocus())
            complete();
        else
            popup()->hide();
    }

    void load(const QString &directory, bool showHidden)
    {
        const bool searchPixmaps = directory.isEmpty();
        QDir::Filters filters = QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot;
        if (showHidden)
            filters |= QDir::Hidden;
        const auto files = searchPixmaps ? pixmaps() : QDir(directory).entryInfoList(
            iconImageNameFilters(), filters, QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);

        entries->clear();
        for (const QFileInfo &file : files) {
            QString name = file.fileName();
            QString path = file.absoluteFilePath();
            if (file.isDir()) {
                name += u'/';
                path += u'/';
            }
            QString label = name;
            if (searchPixmaps && file.absolutePath() != pixmapsDirectory)
                label += QStringLiteral("  (%1)").arg(QDir(pixmapsDirectory).relativeFilePath(file.absolutePath()));

            auto *item = new QStandardItem(label);
            item->setData(name, FileNameRole);
            item->setData(path, FilePathRole);
            item->setToolTip(path);
            entries->appendRow(item);
        }
    }

    QLineEdit *field;
    QStandardItemModel *entries;
    QString currentDirectory;
    bool loaded = false;
    bool hiddenEntries = false;
};

} // namespace

QStringList iconImageNameFilters()
{
    return {QStringLiteral("*.png"), QStringLiteral("*.svg"), QStringLiteral("*.svgz"),
            QStringLiteral("*.xpm"), QStringLiteral("*.ico"), QStringLiteral("*.jpg"),
            QStringLiteral("*.jpeg"), QStringLiteral("*.webp"), QStringLiteral("*.gif"),
            QStringLiteral("*.bmp")};
}

QString resolveIconPath(const QString &text)
{
    if (QDir::isAbsolutePath(text) || !text.contains(u'/'))
        return text;
    if (text.startsWith(QStringLiteral("~/")))
        return QDir::cleanPath(QDir::homePath() + text.sliced(1));
    return QDir::cleanPath(QDir(pixmapsDirectory).absoluteFilePath(text));
}

void installIconCompletion(QLineEdit *field)
{
    new IconCompletion(field);
}
