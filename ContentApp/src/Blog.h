#pragma once
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>

struct Blog {
    QString id;

    QString title;
    QString description;
    QString content;

    QString category;
    QStringList tags;

    QStringList images; 
    QDateTime createdAt;
    QDateTime updatedAt;

    QJsonObject toJson() const {
        QJsonObject o;
        o["id"] = id;
        o["title"] = title;
        o["description"] = description;
        o["content"] = content;
        o["category"] = category;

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

    static Blog fromJson(const QJsonObject& o) {
        Blog b;
        b.id = o.value("id").toString();
        b.title = o.value("title").toString();
        b.description = o.value("description").toString();
        b.content = o.value("content").toString();
        b.category = o.value("category").toString();

        for (auto v : o.value("tags").toArray()) b.tags.push_back(v.toString());
        for (auto v : o.value("images").toArray()) b.images.push_back(v.toString());

        const auto c = o.value("createdAt").toString();
        const auto u = o.value("updatedAt").toString();
        b.createdAt = c.isEmpty() ? QDateTime() : QDateTime::fromString(c, Qt::ISODate);
        b.updatedAt = u.isEmpty() ? QDateTime() : QDateTime::fromString(u, Qt::ISODate);
        return b;
    }

    QByteArray toBytes() const {
        return QJsonDocument(toJson()).toJson(QJsonDocument::Compact);
    }

    static Blog fromBytes(const QByteArray& bytes) {
        const auto doc = QJsonDocument::fromJson(bytes);
        return fromJson(doc.object());
    }
};