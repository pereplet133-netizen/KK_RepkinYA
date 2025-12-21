#include "PostRepository.h"

#include <QDateTime>
#include <QUuid>
#include <algorithm>

PostRepository::PostRepository(Db* db, ImageStore* images) : db_(db), images_(images) {}

QVector<Post> PostRepository::listByBlog(const QString& blogId, QString* error) const {
    QVector<Post> out;
    const auto rows = db_->scanPrefix(prefixFor(blogId), error);
    for (const auto& kv : rows) {
        out.push_back(Post::fromBytes(kv.second));
    }

    // по умолчанию — новые сверху
    std::sort(out.begin(), out.end(), [](const Post& a, const Post& b) {
        const auto da = a.createdAt.isValid() ? a.createdAt : a.updatedAt;
        const auto db = b.createdAt.isValid() ? b.createdAt : b.updatedAt;
        return da > db;
    });
    return out;
}

std::optional<Post> PostRepository::getById(const QString& blogId, const QString& postId, QString* error) const {
    const auto bytes = db_->get(keyFor(blogId, postId), error);
    if (!bytes) return std::nullopt;
    return Post::fromBytes(*bytes);
}

bool PostRepository::upsert(Post* post, QString* error) {
    if (!post) return false;
    if (post->blogId.trimmed().isEmpty()) { if (error) *error = "post.blogId is empty"; return false; }

    const auto now = QDateTime::currentDateTimeUtc();
    if (post->id.trimmed().isEmpty()) {
        post->id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        post->createdAt = now;
    }
    post->updatedAt = now;

    return db_->put(keyFor(post->blogId, post->id), post->toBytes(), error);
}

bool PostRepository::remove(const QString& blogId, const QString& postId, QString* error) {
    // удалим изображения поста
    const auto p = getById(blogId, postId);
    if (p && images_) {
        for (const auto& rel : p->images) images_->removeRelative(rel);
    }
    return db_->del(keyFor(blogId, postId), error);
}
