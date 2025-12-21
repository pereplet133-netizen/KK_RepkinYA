#pragma once
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>

struct Post {
    QString id;
    QString blogId;

    QString title;
    QString content;

    QStringList tags;
    QStringList images; // относительные пути: "images/xxx.png"

    QDateTime createdAt;
    QDateTime updatedAt;

    QJsonObject toJson() const {
        QJsonObject o;
        o["id"] = id;
        o["blogId"] = blogId;
        o["title"] = title;
        o["content"] = content;

        QJsonArray t;
        for (const auto& x : tags) t.push_back(x);
        o["tags"] = t;

        QJsonArray imgs;
        for (const auto& x : images) imgs.push_back(x);
        o["images"] = imgs;

        o["createdAt"] = createdAt.isValid() ? createdAt.toString(Qt::ISODate) : "";
        o["updatedAt"] = updatedAt.isValid() ? updatedAt.toString(Qt::ISODate) : "";
        return o;
    }

    static Post fromJson(const QJsonObject& o) {
        Post p;
        p.id = o.value("id").toString();
        p.blogId = o.value("blogId").toString();
        p.title = o.value("title").toString();
        p.content = o.value("content").toString();

        for (auto v : o.value("tags").toArray()) p.tags.push_back(v.toString());
        for (auto v : o.value("images").toArray()) p.images.push_back(v.toString());

        const auto c = o.value("createdAt").toString();
        const auto u = o.value("updatedAt").toString();
        p.createdAt = c.isEmpty() ? QDateTime() : QDateTime::fromString(c, Qt::ISODate);
        p.updatedAt = u.isEmpty() ? QDateTime() : QDateTime::fromString(u, Qt::ISODate);
        return p;
    }

    QByteArray toBytes() const {
        return QJsonDocument(toJson()).toJson(QJsonDocument::Compact);
    }

    static Post fromBytes(const QByteArray& bytes) {
        const auto doc = QJsonDocument::fromJson(bytes);
        return fromJson(doc.object());
    }
};