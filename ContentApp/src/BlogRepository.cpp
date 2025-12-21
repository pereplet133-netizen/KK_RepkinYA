#include "BlogRepository.h"

#include <QDateTime>
#include <QUuid>
#include <algorithm>

BlogRepository::BlogRepository(Db* db, ImageStore* images) : db_(db), images_(images) {}

QVector<Blog> BlogRepository::listAll(QString* error) const {
    QVector<Blog> out;
    const auto rows = db_->scanPrefix("blog:", error);
    for (const auto& kv : rows) {
        out.push_back(Blog::fromBytes(kv.second));
    }

    std::sort(out.begin(), out.end(), [](const Blog& a, const Blog& b) {
        return a.title.toLower() < b.title.toLower();
    });
    return out;
}

std::optional<Blog> BlogRepository::getById(const QString& id, QString* error) const {
    const auto bytes = db_->get(keyFor(id), error);
    if (!bytes) return std::nullopt;
    return Blog::fromBytes(*bytes);
}

bool BlogRepository::upsert(Blog* blog, QString* error) {
    if (!blog) return false;

    const auto now = QDateTime::currentDateTimeUtc();
    if (blog->id.trimmed().isEmpty()) {
        blog->id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        blog->createdAt = now;
    }
    blog->updatedAt = now;

    return db_->put(keyFor(blog->id), blog->toBytes(), error);
}

bool BlogRepository::remove(const QString& id, QString* error) {
    // 1) удалить изображения блога
    const auto b = getById(id);
    if (b && images_) {
        for (const auto& rel : b->images) images_->removeRelative(rel);
    }

    // 2) удалить все посты блога + их изображения
    const QString postPrefix = "post:" + id + ":";
    const auto posts = db_->scanPrefix(postPrefix, error);
    for (const auto& kv : posts) {
        // kv.first — ключ, kv.second — JSON поста
        auto p = Post::fromBytes(kv.second);
        if (images_) {
            for (const auto& rel : p.images) images_->removeRelative(rel);
        }
        db_->del(kv.first, error);
    }

    // 3) удалить сам блог
    return db_->del(keyFor(id), error);
}
