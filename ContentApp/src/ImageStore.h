#pragma once
#include <QPixmap>
#include <QString>

class ImageStore final {
public:
    explicit ImageStore(QString baseFolder = "");

    void setBaseFolder(const QString& baseFolder);
    QString baseFolder() const;

    // Импортирует файл -> конвертирует в PNG -> кладёт в images/
    // Возвращает относительный путь "images/<uuid>.png"
    QString importImageFile(const QString& sourceFilePath, QString* error = nullptr);

    // Возвращает полный путь по относительному ("images/xxx.png")
    QString absolutePath(const QString& relativePath) const;

    bool removeRelative(const QString& relativePath, QString* error = nullptr);

    QPixmap loadPixmap(const QString& relativePath) const;

private:
    QString baseFolder_;
};
