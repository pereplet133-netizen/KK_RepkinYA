#pragma once
#include <leveldb/db.h>

#include <QByteArray>
#include <QPair>
#include <QString>
#include <QVector>
#include <memory>
#include <optional>

class Db final {
public:
    bool open(const QString& folderPath, QString* error = nullptr);

    bool put(const QString& key, const QByteArray& value, QString* error = nullptr);
    std::optional<QByteArray> get(const QString& key, QString* error = nullptr) const;
    bool del(const QString& key, QString* error = nullptr);

    QVector<QPair<QString, QByteArray>> scanPrefix(const QString& prefix, QString* error = nullptr) const;

private:
    std::unique_ptr<leveldb::DB> db_;
};