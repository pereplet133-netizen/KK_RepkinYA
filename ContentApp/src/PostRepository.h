#pragma once
#include "Db.h"
#include "ImageStore.h"
#include "Post.h"

#include <QVector>
#include <optional>

class PostRepository final {
public:
    PostRepository(Db* db, ImageStore* images);

    QVector<Post> listByBlog(const QString& blogId, QString* error = nullptr) const;
    std::optional<Post> getById(const QString& blogId, const QString& postId, QString* error = nullptr) const;

    bool upsert(Post* post, QString* error = nullptr);
    bool remove(const QString& blogId, const QString& postId, QString* error = nullptr);

private:
    static QString keyFor(const QString& blogId, const QString& postId) {
        return "post:" + blogId + ":" + postId;
    }
    static QString prefixFor(const QString& blogId) {
        return "post:" + blogId + ":";
    }

    Db* db_ = nullptr;
    ImageStore* images_ = nullptr;
};
