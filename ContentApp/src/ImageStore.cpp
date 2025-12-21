#include "ImageStore.h"

#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QUuid>

ImageStore::ImageStore(QString baseFolder) : baseFolder_(std::move(baseFolder)) {}

void ImageStore::setBaseFolder(const QString& baseFolder) { baseFolder_ = baseFolder; }
QString ImageStore::baseFolder() const { return baseFolder_; }

QString ImageStore::absolutePath(const QString& relativePath) const {
    return QDir(baseFolder_).filePath(relativePath);
}

QString ImageStore::importImageFile(const QString& sourceFilePath, QString* error) {
    if (baseFolder_.isEmpty()) { if (error) *error = "ImageStore baseFolder is empty"; return {}; }

    QImageReader reader(sourceFilePath);
    reader.setAutoTransform(true);
    const QImage img = reader.read();
    if (img.isNull()) {
        if (error) *error = "Не удалось прочитать изображение (проверь PNG/JPG).";
        return {};
    }

    QDir(baseFolder_).mkpath("images");
    const QString fileName = QUuid::createUuid().toString(QUuid::WithoutBraces) + ".png";
    const QString rel = "images/" + fileName;
    const QString abs = absolutePath(rel);

    if (!img.save(abs, "PNG")) {
        if (error) *error = "Не удалось сохранить PNG в папку приложения.";
        return {};
    }
    return rel;
}

bool ImageStore::removeRelative(const QString& relativePath, QString* error) {
    const QString abs = absolutePath(relativePath);
    if (!QFile::exists(abs)) return true;
    if (!QFile::remove(abs)) { if (error) *error = "Не удалось удалить файл изображения."; return false; }
    return true;
}

QPixmap ImageStore::loadPixmap(const QString& relativePath) const {
    QPixmap p;
    p.load(absolutePath(relativePath));
    return p;
}