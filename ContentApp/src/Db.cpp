#include "Db.h"

#include <QDir>

static std::string toStd(const QString& s) { return s.toUtf8().toStdString(); }

bool Db::open(const QString& folderPath, QString* error) {
    QDir().mkpath(folderPath);

    leveldb::Options opt;
    opt.create_if_missing = true;

    leveldb::DB* raw = nullptr;
    auto st = leveldb::DB::Open(opt, toStd(folderPath), &raw);
    if (!st.ok()) {
        if (error) *error = QString::fromStdString(st.ToString());
        return false;
    }
    db_.reset(raw);
    return true;
}

bool Db::put(const QString& key, const QByteArray& value, QString* error) {
    if (!db_) { if (error) *error = "DB is not open"; return false; }
    auto st = db_->Put(leveldb::WriteOptions{}, toStd(key), leveldb::Slice(value.constData(), value.size()));
    if (!st.ok()) { if (error) *error = QString::fromStdString(st.ToString()); return false; }
    return true;
}

std::optional<QByteArray> Db::get(const QString& key, QString* error) const {
    if (!db_) { if (error) *error = "DB is not open"; return std::nullopt; }
    std::string out;
    auto st = db_->Get(leveldb::ReadOptions{}, toStd(key), &out);
    if (st.IsNotFound()) return std::nullopt;
    if (!st.ok()) { if (error) *error = QString::fromStdString(st.ToString()); return std::nullopt; }
    return QByteArray(out.data(), (int)out.size());
}

bool Db::del(const QString& key, QString* error) {
    if (!db_) { if (error) *error = "DB is not open"; return false; }
    auto st = db_->Delete(leveldb::WriteOptions{}, toStd(key));
    if (!st.ok()) { if (error) *error = QString::fromStdString(st.ToString()); return false; }
    return true;
}

QVector<QPair<QString, QByteArray>> Db::scanPrefix(const QString& prefix, QString* error) const {
    QVector<QPair<QString, QByteArray>> res;
    if (!db_) { if (error) *error = "DB is not open"; return res; }

    const std::string p = toStd(prefix);
    auto it = std::unique_ptr<leveldb::Iterator>(db_->NewIterator(leveldb::ReadOptions{}));

    for (it->Seek(p); it->Valid(); it->Next()) {
        const auto k = it->key().ToString();
        if (k.rfind(p, 0) != 0) break; // вышли за prefix
        const auto v = it->value().ToString();
        res.push_back({ QString::fromUtf8(k.c_str(), (int)k.size()),
                        QByteArray(v.data(), (int)v.size()) });
    }
    if (!it->status().ok()) {
        if (error) *error = QString::fromStdString(it->status().ToString());
    }
    return res;
}
