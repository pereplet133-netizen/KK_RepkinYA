#pragma once
#include "Blog.h"
#include "Db.h"
#include "ImageStore.h"
#include "Post.h"

#include <QVector>
#include <optional>

class BlogRepository final {
public:
    BlogRepository(Db* db, ImageStore* images);

    QVector<Blog> listAll(QString* error = nullptr) const;
    std::optional<Blog> getById(const QString& id, QString* error = nullptr) const;

    bool upsert(Blog* blog, QString* error = nullptr);
    bool remove(const QString& id, QString* error = nullptr);

private:
    static QString keyFor(const QString& id) { return "blog:" + id; }

    Db* db_ = nullptr;
    ImageStore* images_ = nullptr;
};
