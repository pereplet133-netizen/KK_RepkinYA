#include "MainWindow.h"

#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTextBrowser>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QFileDialog>

static QString appDataRoot() {
    const auto root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(root);
    return root;
}

static QStringList splitTags(const QString& s) {
    QStringList out;
    for (auto part : s.split(',', Qt::SkipEmptyParts)) {
        part = part.trimmed();
        if (!part.isEmpty()) out.push_back(part);
    }
    out.removeDuplicates();
    return out;
}
static QString joinTags(const QStringList& tags) { return tags.join(", "); }

static QPixmap placeholderThumb(int w, int h) {
    QPixmap p(w, h);
    p.fill(QColor("#e9ecf3"));
    return p;
}

static void setPreview(QLabel* lbl, const QPixmap& px, const QString& emptyText) {
    if (!lbl) return;
    if (px.isNull()) {
        lbl->setPixmap(QPixmap());
        lbl->setText(emptyText);
        return;
    }
    lbl->setText("");
    lbl->setPixmap(px.scaled(lbl->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    initStorage();
    buildUi();
    reloadBlogList(false);
    switchPage(Page::View);

    setStyleSheet(R"(
        QMainWindow { background: #f6f7fb; }
        QLineEdit, QTextEdit, QTextBrowser, QComboBox { background: white; border: 1px solid #d8dde6; border-radius: 8px; padding: 6px; }
        QListWidget { background: white; border: 1px solid #d8dde6; border-radius: 10px; padding: 4px; }
        QPushButton { background: white; border: 1px solid #d8dde6; border-radius: 10px; padding: 8px 10px; }
        QPushButton:hover { background: #f0f3ff; }
        QPushButton:disabled { background: #f3f4f6; color: #9aa3b2; }
        QLabel.h1 { font-size: 24px; font-weight: 900; }
        QLabel.meta { color: #4b5563; }
    )");
}

void MainWindow::initStorage() {
    const QString root = appDataRoot();
    QString err;
    if (!db_.open(QDir(root).filePath("leveldb"), &err)) {
        QMessageBox::critical(this, "DB error", err);
    }
    images_.setBaseFolder(root);
}

void MainWindow::buildUi() {
    auto* splitter = new QSplitter(this);
    splitter->setChildrenCollapsible(false);
    setCentralWidget(splitter);

    // ---------------- LEFT ----------------
    auto* left = new QWidget();
    splitter->addWidget(left);

    auto* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(12, 12, 12, 12);
    leftLayout->setSpacing(10);

    auto* header = new QLabel("Blog Reference", left);
    header->setStyleSheet("font-size: 18px; font-weight: 900;");
    leftLayout->addWidget(header);

    searchEdit_ = new QLineEdit(left);
    searchEdit_->setPlaceholderText("Поиск по блогам…");
    leftLayout->addWidget(searchEdit_);

    categoryFilter_ = new QComboBox(left);
    categoryFilter_->addItem("Все категории");
    leftLayout->addWidget(categoryFilter_);

    tagFilter_ = new QLineEdit(left);
    tagFilter_->setPlaceholderText("Фильтр по тегу (один)");
    leftLayout->addWidget(tagFilter_);

    blogList_ = new QListWidget(left);
    leftLayout->addWidget(blogList_, 1);

    auto* btnRow = new QHBoxLayout();
    createBlogBtnLeft_ = new QPushButton("＋ Создать", left);
    deleteBlogBtnLeft_ = new QPushButton("🗑 Удалить", left);
    btnRow->addWidget(createBlogBtnLeft_);
    btnRow->addWidget(deleteBlogBtnLeft_);
    leftLayout->addLayout(btnRow);

    // ---------------- RIGHT: scroll + stacked pages ----------------
    auto* rightScroll = new QScrollArea();
    rightScroll->setWidgetResizable(true);
    rightScroll->setFrameShape(QFrame::NoFrame);
    splitter->addWidget(rightScroll);

    pages_ = new QStackedWidget();
    rightScroll->setWidget(pages_);

    // ===== VIEW PAGE =====
    viewPage_ = new QWidget();
    pages_->addWidget(viewPage_);

    auto* vLayout = new QVBoxLayout(viewPage_);
    vLayout->setContentsMargins(16, 16, 16, 16);
    vLayout->setSpacing(10);

    auto* vTop = new QHBoxLayout();
    vCreateBtn_ = new QPushButton("＋ Создать блог", viewPage_);
    vEditBtn_   = new QPushButton("✏️ Редактировать", viewPage_);
    vTop->addWidget(vCreateBtn_);
    vTop->addStretch(1);
    vTop->addWidget(vEditBtn_);
    vLayout->addLayout(vTop);

    vTitle_ = new QLabel("Выберите блог слева", viewPage_);
    vTitle_->setProperty("class", "h1");
    vTitle_->setStyleSheet("font-size: 24px; font-weight: 900;");
    vTitle_->setWordWrap(true);
    vLayout->addWidget(vTitle_);

    vMeta_ = new QLabel("", viewPage_);
    vMeta_->setProperty("class", "meta");
    vMeta_->setStyleSheet("color:#4b5563;");
    vMeta_->setWordWrap(true);
    vLayout->addWidget(vMeta_);

    vDesc_ = new QTextBrowser(viewPage_);
    vDesc_->setPlaceholderText("Описание");
    vDesc_->setFixedHeight(80);
    vLayout->addWidget(vDesc_);

    vContent_ = new QTextBrowser(viewPage_);
    vContent_->setPlaceholderText("Контент");
    vContent_->setFixedHeight(120);
    vLayout->addWidget(vContent_);

    vCover_ = new QLabel(viewPage_);
    vCover_->setMinimumHeight(170);
    vCover_->setAlignment(Qt::AlignCenter);
    vCover_->setStyleSheet("background:white;border:1px solid #d8dde6;border-radius:14px;");
    vCover_->setText("Обложка");
    vLayout->addWidget(vCover_);

    vBlogImages_ = new QListWidget(viewPage_);
    vBlogImages_->setViewMode(QListView::IconMode);
    vBlogImages_->setResizeMode(QListView::Adjust);
    vBlogImages_->setIconSize(QSize(72, 72));
    vBlogImages_->setMovement(QListView::Static);
    vBlogImages_->setFixedHeight(100);
    vLayout->addWidget(vBlogImages_);

    auto* vPostsLabel = new QLabel("Записи", viewPage_);
    vPostsLabel->setStyleSheet("font-weight:900;color:#3a3f4b;");
    vLayout->addWidget(vPostsLabel);

    auto* vPostsSplit = new QSplitter(Qt::Horizontal, viewPage_);
    vPostsSplit->setChildrenCollapsible(false);
    vLayout->addWidget(vPostsSplit, 1);

    // left: list
    vPostList_ = new QListWidget(viewPage_);
    vPostsSplit->addWidget(vPostList_);

    // right: viewer
    auto* vPostRight = new QWidget(viewPage_);
    vPostsSplit->addWidget(vPostRight);

    auto* vPostRightLayout = new QVBoxLayout(vPostRight);
    vPostRightLayout->setContentsMargins(0,0,0,0);
    vPostRightLayout->setSpacing(8);

    vPostTitle_ = new QLabel("Выберите запись", viewPage_);
    vPostTitle_->setStyleSheet("font-size:16px;font-weight:900;");
    vPostTitle_->setWordWrap(true);
    vPostRightLayout->addWidget(vPostTitle_);

    vPostMeta_ = new QLabel("", viewPage_);
    vPostMeta_->setStyleSheet("color:#4b5563;");
    vPostMeta_->setWordWrap(true);
    vPostRightLayout->addWidget(vPostMeta_);

    vPostImage_ = new QLabel(viewPage_);
    vPostImage_->setMinimumHeight(150);
    vPostImage_->setAlignment(Qt::AlignCenter);
    vPostImage_->setStyleSheet("background:white;border:1px solid #d8dde6;border-radius:14px;");
    vPostImage_->setText("Изображение записи");
    vPostRightLayout->addWidget(vPostImage_);

    vPostImages_ = new QListWidget(viewPage_);
    vPostImages_->setViewMode(QListView::IconMode);
    vPostImages_->setResizeMode(QListView::Adjust);
    vPostImages_->setIconSize(QSize(72, 72));
    vPostImages_->setMovement(QListView::Static);
    vPostImages_->setFixedHeight(100);
    vPostRightLayout->addWidget(vPostImages_);

    vPostContent_ = new QTextBrowser(viewPage_);
    vPostContent_->setPlaceholderText("Текст записи");
    vPostRightLayout->addWidget(vPostContent_, 1);

    vPostsSplit->setSizes({260, 520});

    // ===== EDIT PAGE =====
    editPage_ = new QWidget();
    pages_->addWidget(editPage_);

    auto* eLayout = new QVBoxLayout(editPage_);
    eLayout->setContentsMargins(16, 16, 16, 16);
    eLayout->setSpacing(10);

    auto* eTop = new QHBoxLayout();
    backBtn_ = new QPushButton("← Просмотр", editPage_);
    saveBtn_ = new QPushButton("💾 Сохранить", editPage_);
    saveBtn_->setStyleSheet("font-weight:900;");
    eTop->addWidget(backBtn_);
    eTop->addStretch(1);
    eTop->addWidget(saveBtn_);
    eLayout->addLayout(eTop);

    eBlogTitle_ = new QLineEdit(editPage_);
    eBlogTitle_->setPlaceholderText("Название блога");
    eBlogTitle_->setStyleSheet("font-size:22px;font-weight:900;padding:10px;border-radius:12px;");
    eLayout->addWidget(eBlogTitle_);

    auto* eMeta = new QFormLayout();
    eMeta->setHorizontalSpacing(12);
    eMeta->setVerticalSpacing(8);

    eBlogCategory_ = new QLineEdit(editPage_);
    eBlogCategory_->setPlaceholderText("Категория");

    eBlogTags_ = new QLineEdit(editPage_);
    eBlogTags_->setPlaceholderText("Теги (через запятую)");

    eMeta->addRow("Категория:", eBlogCategory_);
    eMeta->addRow("Теги:", eBlogTags_);
    eLayout->addLayout(eMeta);

    eBlogDesc_ = new QTextEdit(editPage_);
    eBlogDesc_->setPlaceholderText("Короткое описание");
    eBlogDesc_->setFixedHeight(70);
    eLayout->addWidget(eBlogDesc_);

    eBlogContent_ = new QTextEdit(editPage_);
    eBlogContent_->setPlaceholderText("О блоге / контент");
    eBlogContent_->setFixedHeight(100);
    eLayout->addWidget(eBlogContent_);

    eBlogCover_ = new QLabel(editPage_);
    eBlogCover_->setMinimumHeight(150);
    eBlogCover_->setAlignment(Qt::AlignCenter);
    eBlogCover_->setStyleSheet("background:white;border:1px solid #d8dde6;border-radius:14px;");
    eBlogCover_->setText("Обложка блога");
    eLayout->addWidget(eBlogCover_);

    eBlogImages_ = new QListWidget(editPage_);
    eBlogImages_->setViewMode(QListView::IconMode);
    eBlogImages_->setResizeMode(QListView::Adjust);
    eBlogImages_->setIconSize(QSize(72, 72));
    eBlogImages_->setMovement(QListView::Static);
    eBlogImages_->setFixedHeight(100);
    eLayout->addWidget(eBlogImages_);

    auto* eBlogImgRow = new QHBoxLayout();
    eAddBlogImgBtn_ = new QPushButton("＋ Обложка", editPage_);
    eRmBlogImgBtn_  = new QPushButton("－ Удалить", editPage_);
    eBlogImgRow->addWidget(eAddBlogImgBtn_);
    eBlogImgRow->addWidget(eRmBlogImgBtn_);
    eLayout->addLayout(eBlogImgRow);

    auto* ePostsLabel = new QLabel("Записи (редактирование)", editPage_);
    ePostsLabel->setStyleSheet("font-weight:900;color:#3a3f4b;");
    eLayout->addWidget(ePostsLabel);

    auto* ePostsSplit = new QSplitter(Qt::Horizontal, editPage_);
    ePostsSplit->setChildrenCollapsible(false);
    eLayout->addWidget(ePostsSplit, 1);

    // left: list + buttons
    auto* ePostsLeft = new QWidget(editPage_);
    ePostsSplit->addWidget(ePostsLeft);
    auto* ePostsLeftLayout = new QVBoxLayout(ePostsLeft);
    ePostsLeftLayout->setContentsMargins(0,0,0,0);
    ePostsLeftLayout->setSpacing(8);

    ePostList_ = new QListWidget(editPage_);
    ePostsLeftLayout->addWidget(ePostList_, 1);

    auto* ePostBtns = new QHBoxLayout();
    eCreatePostBtn_ = new QPushButton("＋ Запись", editPage_);
    eDeletePostBtn_ = new QPushButton("🗑", editPage_);
    ePostBtns->addWidget(eCreatePostBtn_);
    ePostBtns->addWidget(eDeletePostBtn_);
    ePostsLeftLayout->addLayout(ePostBtns);

    // right: editor
    auto* ePostsRight = new QWidget(editPage_);
    ePostsSplit->addWidget(ePostsRight);
    auto* ePostsRightLayout = new QVBoxLayout(ePostsRight);
    ePostsRightLayout->setContentsMargins(0,0,0,0);
    ePostsRightLayout->setSpacing(8);

    ePostTitle_ = new QLineEdit(editPage_);
    ePostTitle_->setPlaceholderText("Заголовок записи");
    ePostsRightLayout->addWidget(ePostTitle_);

    ePostTags_ = new QLineEdit(editPage_);
    ePostTags_->setPlaceholderText("Теги записи (через запятую)");
    ePostsRightLayout->addWidget(ePostTags_);

    ePostImage_ = new QLabel(editPage_);
    ePostImage_->setMinimumHeight(150);
    ePostImage_->setAlignment(Qt::AlignCenter);
    ePostImage_->setStyleSheet("background:white;border:1px solid #d8dde6;border-radius:14px;");
    ePostImage_->setText("Изображение записи");
    ePostsRightLayout->addWidget(ePostImage_);

    ePostImages_ = new QListWidget(editPage_);
    ePostImages_->setViewMode(QListView::IconMode);
    ePostImages_->setResizeMode(QListView::Adjust);
    ePostImages_->setIconSize(QSize(72, 72));
    ePostImages_->setMovement(QListView::Static);
    ePostImages_->setFixedHeight(100);
    ePostsRightLayout->addWidget(ePostImages_);

    auto* ePostImgRow = new QHBoxLayout();
    eAddPostImgBtn_ = new QPushButton("＋ Изобр.", editPage_);
    eRmPostImgBtn_  = new QPushButton("－ Удалить", editPage_);
    ePostImgRow->addWidget(eAddPostImgBtn_);
    ePostImgRow->addWidget(eRmPostImgBtn_);
    ePostsRightLayout->addLayout(ePostImgRow);

    ePostContent_ = new QTextEdit(editPage_);
    ePostContent_->setPlaceholderText("Текст записи…");
    ePostsRightLayout->addWidget(ePostContent_, 1);

    ePostsSplit->setSizes({260, 520});

    splitter->setSizes({320, 780});

    // ---------------- connections ----------------
    connect(blogList_, &QListWidget::itemSelectionChanged, this, &MainWindow::onBlogClicked);

    connect(searchEdit_, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(categoryFilter_, &QComboBox::currentTextChanged, this, &MainWindow::onFilterChanged);
    connect(tagFilter_, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);

    connect(createBlogBtnLeft_, &QPushButton::clicked, this, &MainWindow::onCreateBlog);
    connect(deleteBlogBtnLeft_, &QPushButton::clicked, this, &MainWindow::onDeleteBlog);

    connect(vCreateBtn_, &QPushButton::clicked, this, &MainWindow::onCreateBlog);
    connect(vEditBtn_,   &QPushButton::clicked, this, &MainWindow::onEnterEdit);

    connect(backBtn_, &QPushButton::clicked, this, &MainWindow::onBackToView);
    connect(saveBtn_, &QPushButton::clicked, this, &MainWindow::onSave);

    // view interactions
    connect(vBlogImages_, &QListWidget::itemSelectionChanged, this, &MainWindow::onViewBlogImageThumbChanged);
    connect(vPostList_,   &QListWidget::itemSelectionChanged, this, &MainWindow::onViewPostSelectionChanged);
    connect(vPostImages_, &QListWidget::itemSelectionChanged, this, &MainWindow::onViewPostImageThumbChanged);

    // edit interactions
    connect(eAddBlogImgBtn_, &QPushButton::clicked, this, &MainWindow::onAddBlogImage);
    connect(eRmBlogImgBtn_,  &QPushButton::clicked, this, &MainWindow::onRemoveBlogImage);
    connect(eBlogImages_,    &QListWidget::itemSelectionChanged, this, &MainWindow::onEditBlogImageThumbChanged);

    connect(eCreatePostBtn_, &QPushButton::clicked, this, &MainWindow::onCreatePost);
    connect(eDeletePostBtn_, &QPushButton::clicked, this, &MainWindow::onDeletePost);
    connect(ePostList_,      &QListWidget::itemSelectionChanged, this, &MainWindow::onEditPostSelectionChanged);

    connect(eAddPostImgBtn_, &QPushButton::clicked, this, &MainWindow::onAddPostImage);
    connect(eRmPostImgBtn_,  &QPushButton::clicked, this, &MainWindow::onRemovePostImage);
    connect(ePostImages_,    &QListWidget::itemSelectionChanged, this, &MainWindow::onEditPostImageThumbChanged);

    // dirty tracking ONLY for edit widgets
    auto markDirty = [this]() {
        if (loading_ || page_ != Page::Edit) return;
        setDirty(true);
    };
    connect(eBlogTitle_, &QLineEdit::textChanged, this, markDirty);
    connect(eBlogCategory_, &QLineEdit::textChanged, this, markDirty);
    connect(eBlogTags_, &QLineEdit::textChanged, this, markDirty);
    connect(eBlogDesc_, &QTextEdit::textChanged, this, markDirty);
    connect(eBlogContent_, &QTextEdit::textChanged, this, markDirty);

    connect(ePostTitle_, &QLineEdit::textChanged, this, markDirty);
    connect(ePostTags_, &QLineEdit::textChanged, this, markDirty);
    connect(ePostContent_, &QTextEdit::textChanged, this, markDirty);

    setDirty(false);
}

void MainWindow::switchPage(Page p) {
    page_ = p;
    pages_->setCurrentIndex(p == Page::View ? 0 : 1);
    if (p == Page::View) setDirty(false);
}

void MainWindow::setDirty(bool v) {
    dirty_ = v;
    saveBtn_->setEnabled(v && page_ == Page::Edit);
}

bool MainWindow::maybeSaveIfDirty() {
    if (page_ != Page::Edit) return true;
    if (!dirty_) return true;
    if (savePromptActive_) return false;

    savePromptActive_ = true;
    const auto r = QMessageBox::question(
        this,
        "Несохранённые изменения",
        "Есть несохранённые изменения. Сохранить?",
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel
    );
    savePromptActive_ = false;

    if (r == QMessageBox::Cancel) return false;
    if (r == QMessageBox::No) {
        discardEdits();
        return true;
    }
    // Yes
    QString err;
    if (!saveInternal(&err)) {
        QMessageBox::warning(this, "Сохранение", err.isEmpty() ? "Не удалось сохранить." : err);
        return false;
    }
    return true;
}

void MainWindow::discardEdits() {
    if (!hasBlog_) { setDirty(false); return; }

    // если блог был сохранён — перезагрузим из БД
    if (!currentBlog_.id.isEmpty()) {
        QString err;
        auto b = blogRepo_.getById(currentBlog_.id, &err);
        if (b) currentBlog_ = *b;

        if (hasEditPost_ && !editPost_.id.isEmpty()) {
            auto p = postRepo_.getById(currentBlog_.id, editPost_.id, &err);
            if (p) editPost_ = *p; else clearEditPost();
        }
    } else {
        // новый блог без id: просто сбросим форму
        clearEditPost();
    }
    showEditBlog();
    reloadEditPosts();
    setDirty(false);
}

void MainWindow::reloadBlogList(bool keepSelection) {
    QString err;
    const auto all = blogRepo_.listAll(&err);
    if (!err.isEmpty()) {
        QMessageBox::warning(this, "DB", err);
        return;
    }

    const QString keepId = (keepSelection && hasBlog_) ? currentBlog_.id : QString();

    // categories
    const QString currentCat = categoryFilter_->currentText();
    categoryFilter_->blockSignals(true);
    categoryFilter_->clear();
    categoryFilter_->addItem("Все категории");

    QSet<QString> cats;
    for (const auto& b : all) if (!b.category.trimmed().isEmpty()) cats.insert(b.category.trimmed());
    for (const auto& c : cats.values()) categoryFilter_->addItem(c);
    categoryFilter_->setCurrentText(currentCat.isEmpty() ? "Все категории" : currentCat);
    categoryFilter_->blockSignals(false);

    const QString q = searchEdit_->text().trimmed().toLower();
    const QString catFilter = categoryFilter_->currentText();
    const QString tag = tagFilter_->text().trimmed().toLower();

    QSignalBlocker blockList(blogList_);
    blogList_->clear();

    QString firstId;
    int keepRow = -1;
    int row = 0;

    for (const auto& b : all) {
        if (catFilter != "Все категории" && b.category != catFilter) continue;

        if (!tag.isEmpty()) {
            bool ok = false;
            for (const auto& t : b.tags) if (t.toLower() == tag) { ok = true; break; }
            if (!ok) continue;
        }

        if (!q.isEmpty()) {
            const auto hay = (b.title + " " + b.description + " " + joinTags(b.tags)).toLower();
            if (!hay.contains(q)) continue;
        }

        auto* item = new QListWidgetItem(b.title.isEmpty() ? "(без названия)" : b.title, blogList_);
        item->setData(Qt::UserRole, b.id);
        item->setToolTip(b.description);

        if (firstId.isEmpty()) firstId = b.id;
        if (!keepId.isEmpty() && b.id == keepId) keepRow = row;
        row++;
    }

    if (blogList_->count() > 0) {
        blogList_->setCurrentRow(keepRow >= 0 ? keepRow : 0);
    } else {
        clearCurrent();
        showViewBlog();
    }

    // вручную загрузим выбранный блог (сигнал был заблокирован)
    if (page_ == Page::View && blogList_->currentItem()) {
        const QString id = blogList_->currentItem()->data(Qt::UserRole).toString();
        if (!id.isEmpty()) loadBlogById(id);
        showViewBlog();
    }
}

bool MainWindow::loadBlogById(const QString& blogId) {
    QString err;
    const auto b = blogRepo_.getById(blogId, &err);
    if (!err.isEmpty()) {
        QMessageBox::warning(this, "DB", err);
        return false;
    }
    if (!b) return false;

    currentBlog_ = *b;
    hasBlog_ = true;

    // сбросим выбранный пост просмотра
    viewSelectedPostId_.clear();

    // при выборе блога — по требованию пользователя показываем просмотр
    switchPage(Page::View);
    return true;
}

void MainWindow::clearCurrent() {
    hasBlog_ = false;
    currentBlog_ = Blog{};
    viewSelectedPostId_.clear();
    clearViewPost();
    clearEditPost();
    setDirty(false);
}

void MainWindow::onFilterChanged() { reloadBlogList(true); }

void MainWindow::onBlogClicked() {
    if (page_ == Page::Edit) {
        // пытаемся уйти со страницы редактирования/поменять блог
        if (!maybeSaveIfDirty()) {
            // вернём выделение на текущий сохранённый блог (если есть)
            if (!currentBlog_.id.isEmpty()) {
                QSignalBlocker b(blogList_);
                for (int i = 0; i < blogList_->count(); ++i) {
                    if (blogList_->item(i)->data(Qt::UserRole).toString() == currentBlog_.id) {
                        blogList_->setCurrentRow(i);
                        break;
                    }
                }
            }
            return;
        }
    }

    auto items = blogList_->selectedItems();
    if (items.isEmpty()) return;

    const QString id = items.first()->data(Qt::UserRole).toString();
    if (id.isEmpty()) return;

    if (loadBlogById(id)) {
        showViewBlog();
    }
}

void MainWindow::showViewBlog() {
    loading_ = true;
    QSignalBlocker b1(vBlogImages_);
    QSignalBlocker b2(vPostList_);
    QSignalBlocker b3(vPostImages_);

    vBlogImages_->clear();
    vPostList_->clear();
    vPostImages_->clear();

    if (!hasBlog_) {
        vTitle_->setText("Выберите блог слева");
        vMeta_->setText("");
        vDesc_->setText("");
        vContent_->setText("");
        setPreview(vCover_, QPixmap(), "Обложка");
        clearViewPost();
        vEditBtn_->setEnabled(false);
        loading_ = false;
        return;
    }

    vEditBtn_->setEnabled(true);

    vTitle_->setText(currentBlog_.title.isEmpty() ? "(без названия)" : currentBlog_.title);

    const QString meta = QString("Категория: %1   |   Теги: %2")
        .arg(currentBlog_.category.isEmpty() ? "—" : currentBlog_.category,
             currentBlog_.tags.isEmpty() ? "—" : joinTags(currentBlog_.tags));
    vMeta_->setText(meta);

    vDesc_->setText(currentBlog_.description);
    vContent_->setText(currentBlog_.content);

    // blog images
    for (const auto& rel : currentBlog_.images) {
        QPixmap px = images_.loadPixmap(rel);
        auto* it = new QListWidgetItem();
        it->setData(Qt::UserRole, rel);
        it->setIcon(QIcon(px.isNull() ? placeholderThumb(72,72) : px.scaled(72,72, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        it->setToolTip(rel);
        vBlogImages_->addItem(it);
    }
    if (!currentBlog_.images.isEmpty()) {
        vBlogImages_->setCurrentRow(0);
        setPreview(vCover_, images_.loadPixmap(currentBlog_.images.first()), "Обложка");
    } else {
        setPreview(vCover_, QPixmap(), "Обложка");
    }

    reloadViewPosts();
    loading_ = false;
}

void MainWindow::reloadViewPosts() {
    clearViewPost();
    vPostList_->clear();

    if (!hasBlog_ || currentBlog_.id.isEmpty()) return;

    QString err;
    const auto posts = postRepo_.listByBlog(currentBlog_.id, &err);
    if (!err.isEmpty()) {
        QMessageBox::warning(this, "DB", err);
        return;
    }

    for (const auto& p : posts) {
        auto* it = new QListWidgetItem(p.title.isEmpty() ? "(без названия)" : p.title, vPostList_);
        it->setData(Qt::UserRole, p.id);
    }

    if (vPostList_->count() > 0) {
        vPostList_->setCurrentRow(0);
        viewSelectedPostId_ = vPostList_->currentItem()->data(Qt::UserRole).toString();
        showViewPostById(viewSelectedPostId_);
    } else {
        vPostTitle_->setText("Записей пока нет");
        vPostMeta_->setText("");
        vPostContent_->setText("");
        setPreview(vPostImage_, QPixmap(), "Изображение записи");
        vPostImages_->clear();
    }
}

void MainWindow::clearViewPost() {
    vPostTitle_->setText("Выберите запись");
    vPostMeta_->setText("");
    vPostContent_->setText("");
    vPostImages_->clear();
    setPreview(vPostImage_, QPixmap(), "Изображение записи");
}

void MainWindow::showViewPostById(const QString& postId) {
    if (!hasBlog_ || currentBlog_.id.isEmpty() || postId.isEmpty()) return;

    QString err;
    const auto p = postRepo_.getById(currentBlog_.id, postId, &err);
    if (!err.isEmpty()) QMessageBox::warning(this, "DB", err);
    if (!p) return;

    vPostTitle_->setText(p->title.isEmpty() ? "(без названия)" : p->title);

    const QString meta = QString("Теги: %1   |   Обновлено: %2")
        .arg(p->tags.isEmpty() ? "—" : joinTags(p->tags),
             p->updatedAt.isValid() ? p->updatedAt.toLocalTime().toString("yyyy-MM-dd HH:mm") : "—");
    vPostMeta_->setText(meta);

    vPostContent_->setText(p->content);

    QSignalBlocker b(vPostImages_);
    vPostImages_->clear();
    for (const auto& rel : p->images) {
        QPixmap px = images_.loadPixmap(rel);
        auto* it = new QListWidgetItem();
        it->setData(Qt::UserRole, rel);
        it->setIcon(QIcon(px.isNull() ? placeholderThumb(72,72) : px.scaled(72,72, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        it->setToolTip(rel);
        vPostImages_->addItem(it);
    }

    if (!p->images.isEmpty()) {
        vPostImages_->setCurrentRow(0);
        setPreview(vPostImage_, images_.loadPixmap(p->images.first()), "Изображение записи");
    } else {
        setPreview(vPostImage_, QPixmap(), "Изображение записи");
    }
}

void MainWindow::onViewBlogImageThumbChanged() {
    if (loading_) return;
    auto items = vBlogImages_->selectedItems();
    if (items.isEmpty()) return;
    const QString rel = items.first()->data(Qt::UserRole).toString();
    setPreview(vCover_, images_.loadPixmap(rel), "Обложка");
}

void MainWindow::onViewPostSelectionChanged() {
    if (loading_) return;
    auto items = vPostList_->selectedItems();
    if (items.isEmpty()) return;
    viewSelectedPostId_ = items.first()->data(Qt::UserRole).toString();
    showViewPostById(viewSelectedPostId_);
}

void MainWindow::onViewPostImageThumbChanged() {
    if (loading_) return;
    auto items = vPostImages_->selectedItems();
    if (items.isEmpty()) return;
    const QString rel = items.first()->data(Qt::UserRole).toString();
    setPreview(vPostImage_, images_.loadPixmap(rel), "Изображение записи");
}

// ---------------- MODE buttons ----------------
void MainWindow::onEnterEdit() {
    if (!hasBlog_) {
        QMessageBox::information(this, "Нет блога", "Сначала выберите блог слева.");
        return;
    }
    enterEditModeForCurrent();
}

void MainWindow::onBackToView() {
    if (!maybeSaveIfDirty()) return;
    switchPage(Page::View);
    showViewBlog();
}

void MainWindow::enterEditModeForCurrent() {
    switchPage(Page::Edit);
    showEditBlog();
    reloadEditPosts();

    // если в просмотре был выбран пост — попробуем открыть его в редакторе
    if (!viewSelectedPostId_.isEmpty()) {
        showEditPostById(viewSelectedPostId_);
        // отметим в списке
        for (int i = 0; i < ePostList_->count(); ++i) {
            if (ePostList_->item(i)->data(Qt::UserRole).toString() == viewSelectedPostId_) {
                QSignalBlocker b(ePostList_);
                ePostList_->setCurrentRow(i);
                break;
            }
        }
    }
    setDirty(false);
}

// ---------------- CREATE/DELETE BLOG ----------------
void MainWindow::onCreateBlog() {
    if (page_ == Page::Edit && !maybeSaveIfDirty()) return;

    currentBlog_ = Blog{};
    currentBlog_.title = "Новый блог";
    hasBlog_ = true;
    viewSelectedPostId_.clear();

    clearEditPost();
    switchPage(Page::Edit);
    showEditBlog();
    reloadEditPosts();
    setDirty(true);
}

void MainWindow::onDeleteBlog() {
    if (!hasBlog_) {
        QMessageBox::information(this, "Нет блога", "Сначала выберите блог.");
        return;
    }

    const auto r = QMessageBox::question(this, "Удалить", "Удалить блог и все его записи?",
                                        QMessageBox::Yes | QMessageBox::No);
    if (r != QMessageBox::Yes) return;

    if (!currentBlog_.id.isEmpty()) {
        QString err;
        if (!blogRepo_.remove(currentBlog_.id, &err)) {
            QMessageBox::warning(this, "DB", err);
            return;
        }
    }

    clearCurrent();
    reloadBlogList(false);
    switchPage(Page::View);
    showViewBlog();
}

// ---------------- EDIT PAGE: show blog/post ----------------
void MainWindow::showEditBlog() {
    loading_ = true;

    QSignalBlocker b1(eBlogImages_);
    eBlogImages_->clear();

    // block edit controls signals while filling
    QSignalBlocker s1(eBlogTitle_);
    QSignalBlocker s2(eBlogCategory_);
    QSignalBlocker s3(eBlogTags_);
    QSignalBlocker s4(eBlogDesc_);
    QSignalBlocker s5(eBlogContent_);

    eBlogTitle_->setText(hasBlog_ ? currentBlog_.title : "");
    eBlogCategory_->setText(hasBlog_ ? currentBlog_.category : "");
    eBlogTags_->setText(hasBlog_ ? joinTags(currentBlog_.tags) : "");
    eBlogDesc_->setPlainText(hasBlog_ ? currentBlog_.description : "");
    eBlogContent_->setPlainText(hasBlog_ ? currentBlog_.content : "");

    if (hasBlog_) {
        for (const auto& rel : currentBlog_.images) {
            QPixmap px = images_.loadPixmap(rel);
            auto* it = new QListWidgetItem();
            it->setData(Qt::UserRole, rel);
            it->setIcon(QIcon(px.isNull() ? placeholderThumb(72,72) : px.scaled(72,72, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
            it->setToolTip(rel);
            eBlogImages_->addItem(it);
        }
        if (!currentBlog_.images.isEmpty()) {
            eBlogImages_->setCurrentRow(0);
            setPreview(eBlogCover_, images_.loadPixmap(currentBlog_.images.first()), "Обложка блога");
        } else {
            setPreview(eBlogCover_, QPixmap(), "Обложка блога");
        }
    } else {
        setPreview(eBlogCover_, QPixmap(), "Обложка блога");
    }

    loading_ = false;
}

void MainWindow::reloadEditPosts() {
    QSignalBlocker b(ePostList_);
    ePostList_->clear();
    clearEditPost();

    if (!hasBlog_ || currentBlog_.id.isEmpty()) return;

    QString err;
    const auto posts = postRepo_.listByBlog(currentBlog_.id, &err);
    if (!err.isEmpty()) {
        QMessageBox::warning(this, "DB", err);
        return;
    }

    for (const auto& p : posts) {
        auto* it = new QListWidgetItem(p.title.isEmpty() ? "(без названия)" : p.title, ePostList_);
        it->setData(Qt::UserRole, p.id);
    }
}

void MainWindow::showEditPostById(const QString& postId) {
    if (!hasBlog_ || currentBlog_.id.isEmpty() || postId.isEmpty()) return;

    QString err;
    const auto p = postRepo_.getById(currentBlog_.id, postId, &err);
    if (!err.isEmpty()) QMessageBox::warning(this, "DB", err);
    if (!p) return;

    editPost_ = *p;
    hasEditPost_ = true;

    loading_ = true;

    QSignalBlocker s1(ePostTitle_);
    QSignalBlocker s2(ePostTags_);
    QSignalBlocker s3(ePostContent_);
    QSignalBlocker bImgs(ePostImages_);

    ePostTitle_->setText(editPost_.title);
    ePostTags_->setText(joinTags(editPost_.tags));
    ePostContent_->setPlainText(editPost_.content);

    ePostImages_->clear();
    for (const auto& rel : editPost_.images) {
        QPixmap px = images_.loadPixmap(rel);
        auto* it = new QListWidgetItem();
        it->setData(Qt::UserRole, rel);
        it->setIcon(QIcon(px.isNull() ? placeholderThumb(72,72) : px.scaled(72,72, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        it->setToolTip(rel);
        ePostImages_->addItem(it);
    }

    if (!editPost_.images.isEmpty()) {
        ePostImages_->setCurrentRow(0);
        setPreview(ePostImage_, images_.loadPixmap(editPost_.images.first()), "Изображение записи");
    } else {
        setPreview(ePostImage_, QPixmap(), "Изображение записи");
    }

    loading_ = false;
}

void MainWindow::clearEditPost() {
    hasEditPost_ = false;
    editPost_ = Post{};

    QSignalBlocker s1(ePostTitle_);
    QSignalBlocker s2(ePostTags_);
    QSignalBlocker s3(ePostContent_);
    QSignalBlocker bImgs(ePostImages_);

    ePostTitle_->clear();
    ePostTags_->clear();
    ePostContent_->clear();
    ePostImages_->clear();
    setPreview(ePostImage_, QPixmap(), "Изображение записи");
}

void MainWindow::onEditPostSelectionChanged() {
    if (loading_) return;
    if (!maybeSaveIfDirty()) return;

    auto items = ePostList_->selectedItems();
    if (items.isEmpty()) { clearEditPost(); return; }

    const QString id = items.first()->data(Qt::UserRole).toString();
    showEditPostById(id);
    setDirty(false);
}

// ---------------- SAVE ----------------
bool MainWindow::saveInternal(QString* error) {
    if (!hasBlog_) { if (error) *error = "Нет блога."; return false; }

    Blog b = currentBlog_;
    b.title = eBlogTitle_->text().trimmed();
    b.category = eBlogCategory_->text().trimmed();
    b.tags = splitTags(eBlogTags_->text());
    b.description = eBlogDesc_->toPlainText().trimmed();
    b.content = eBlogContent_->toPlainText().trimmed();

    if (b.title.isEmpty()) { if (error) *error = "Название блога не может быть пустым."; return false; }

    QString err;
    if (!blogRepo_.upsert(&b, &err)) { if (error) *error = err; return false; }

    // если редактируем пост — сохраним его
    if (hasEditPost_) {
        Post p = editPost_;
        p.blogId = b.id;
        p.title = ePostTitle_->text().trimmed();
        p.tags = splitTags(ePostTags_->text());
        p.content = ePostContent_->toPlainText().trimmed();

        if (p.title.isEmpty()) { if (error) *error = "Заголовок записи не может быть пустым."; return false; }
        if (!postRepo_.upsert(&p, &err)) { if (error) *error = err; return false; }

        editPost_ = p;
        hasEditPost_ = true;
    }

    currentBlog_ = b;
    hasBlog_ = true;

    // обновим левый список без дергания выбора
    reloadBlogList(true);

    setDirty(false);
    return true;
}

void MainWindow::onSave() {
    QString err;
    if (!saveInternal(&err)) {
        QMessageBox::warning(this, "Сохранение", err.isEmpty() ? "Не удалось сохранить." : err);
        return;
    }
    // обновим view, если вернемся
    showEditBlog();
    reloadEditPosts();
}

// ---------------- ensure blog saved for post ----------------
bool MainWindow::ensureCurrentBlogSaved() {
    if (!hasBlog_) return false;
    if (!currentBlog_.id.isEmpty()) return true;

    // новый блог — сначала сохраним
    QString err;
    if (!saveInternal(&err)) {
        QMessageBox::warning(this, "Сохранение", err.isEmpty() ? "Сначала сохрани блог." : err);
        return false;
    }
    return true;
}

// ---------------- EDIT: blog images ----------------
void MainWindow::onAddBlogImage() {
    if (!hasBlog_) {
        QMessageBox::information(this, "Сначала блог", "Сначала создайте блог.");
        return;
    }

    QFileDialog dlg(this, "Выбрать обложки");
    dlg.setFileMode(QFileDialog::ExistingFiles);
    dlg.setNameFilter("Images (*.png *.jpg *.jpeg *.bmp *.gif);;All files (*.*)");
    dlg.setOption(QFileDialog::DontUseNativeDialog, true);   // <-- ВАЖНО
    dlg.setWindowModality(Qt::ApplicationModal);
    dlg.raise();
    dlg.activateWindow();

    if (dlg.exec() != QDialog::Accepted) return;

    const auto files = dlg.selectedFiles();
    if (files.isEmpty()) return;

    for (const auto& f : files) {
        QString err;
        const QString rel = images_.importImageFile(f, &err);
        if (rel.isEmpty()) { QMessageBox::warning(this, "Изображение", err); continue; }
        currentBlog_.images.push_back(rel);
    }

    showEditBlog();
    setDirty(true);
}


void MainWindow::onRemoveBlogImage() {
    if (!hasBlog_) { QMessageBox::information(this, "Сначала блог", "Сначала создайте/выберите блог."); return; }
    auto items = eBlogImages_->selectedItems();
    if (items.isEmpty()) { QMessageBox::information(this, "Нет выбора", "Выберите миниатюру для удаления."); return; }

    const QString rel = items.first()->data(Qt::UserRole).toString();
    currentBlog_.images.removeAll(rel);
    images_.removeRelative(rel);

    showEditBlog();
    setDirty(true);
}

void MainWindow::onEditBlogImageThumbChanged() {
    if (loading_) return;
    auto items = eBlogImages_->selectedItems();
    if (items.isEmpty()) return;
    const QString rel = items.first()->data(Qt::UserRole).toString();
    setPreview(eBlogCover_, images_.loadPixmap(rel), "Обложка блога");
}

// ---------------- EDIT: posts CRUD ----------------
void MainWindow::onCreatePost() {
    if (!hasBlog_) { QMessageBox::information(this, "Сначала блог", "Сначала создайте/выберите блог."); return; }
    if (!ensureCurrentBlogSaved()) return;
    if (!maybeSaveIfDirty()) return;

    editPost_ = Post{};
    editPost_.blogId = currentBlog_.id;
    editPost_.title = "Новая запись";
    hasEditPost_ = true;

    showEditPostById(QString()); // не грузим из БД
    // руками заполним UI
    loading_ = true;
    {
        QSignalBlocker s1(ePostTitle_);
        QSignalBlocker s2(ePostTags_);
        QSignalBlocker s3(ePostContent_);
        QSignalBlocker bImgs(ePostImages_);
        ePostTitle_->setText(editPost_.title);
        ePostTags_->clear();
        ePostContent_->clear();
        ePostImages_->clear();
        setPreview(ePostImage_, QPixmap(), "Изображение записи");
    }
    loading_ = false;

    setDirty(true);
}

void MainWindow::onDeletePost() {
    if (!hasEditPost_) { QMessageBox::information(this, "Нет записи", "Сначала выберите запись в списке."); return; }
    const auto r = QMessageBox::question(this, "Удалить", "Удалить текущую запись?",
                                        QMessageBox::Yes | QMessageBox::No);
    if (r != QMessageBox::Yes) return;

    if (!currentBlog_.id.isEmpty() && !editPost_.id.isEmpty()) {
        QString err;
        if (!postRepo_.remove(currentBlog_.id, editPost_.id, &err)) {
            QMessageBox::warning(this, "DB", err);
            return;
        }
    }
    clearEditPost();
    reloadEditPosts();
    setDirty(false);
}

// ---------------- EDIT: post images ----------------
void MainWindow::onAddPostImage() {
    if (!hasEditPost_) {
        QMessageBox::information(this, "Сначала запись", "Сначала создайте/выберите запись.");
        return;
    }

    QFileDialog dlg(this, "Выбрать изображения записи");
    dlg.setFileMode(QFileDialog::ExistingFiles);
    dlg.setNameFilter("Images (*.png *.jpg *.jpeg *.bmp *.gif);;All files (*.*)");
    dlg.setOption(QFileDialog::DontUseNativeDialog, true);   // <-- ВАЖНО
    dlg.setWindowModality(Qt::ApplicationModal);
    dlg.raise();
    dlg.activateWindow();

    if (dlg.exec() != QDialog::Accepted) return;

    const auto files = dlg.selectedFiles();
    if (files.isEmpty()) return;

    for (const auto& f : files) {
        QString err;
        const QString rel = images_.importImageFile(f, &err);
        if (rel.isEmpty()) { QMessageBox::warning(this, "Изображение", err); continue; }
        editPost_.images.push_back(rel);
    }

    // перерисуем миниатюры/превью из editPost_
    loading_ = true;
    {
        QSignalBlocker bImgs(ePostImages_);
        ePostImages_->clear();

        for (const auto& rel : editPost_.images) {
            QPixmap px = images_.loadPixmap(rel);
            auto* it = new QListWidgetItem();
            it->setData(Qt::UserRole, rel);
            it->setIcon(QIcon(px.isNull()
                ? placeholderThumb(72,72)
                : px.scaled(72,72, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
            it->setToolTip(rel);
            ePostImages_->addItem(it);
        }

        if (!editPost_.images.isEmpty()) {
            ePostImages_->setCurrentRow(0);
            setPreview(ePostImage_, images_.loadPixmap(editPost_.images.first()), "Изображение записи");
        } else {
            setPreview(ePostImage_, QPixmap(), "Изображение записи");
        }
    }
    loading_ = false;

    setDirty(true);
}


void MainWindow::onRemovePostImage() {
    if (!hasEditPost_) { QMessageBox::information(this, "Сначала запись", "Сначала создайте/выберите запись."); return; }
    auto items = ePostImages_->selectedItems();
    if (items.isEmpty()) { QMessageBox::information(this, "Нет выбора", "Выберите миниатюру для удаления."); return; }

    const QString rel = items.first()->data(Qt::UserRole).toString();
    editPost_.images.removeAll(rel);
    images_.removeRelative(rel);

    loading_ = true;
    {
        QSignalBlocker bImgs(ePostImages_);
        ePostImages_->clear();
        for (const auto& r : editPost_.images) {
            QPixmap px = images_.loadPixmap(r);
            auto* it = new QListWidgetItem();
            it->setData(Qt::UserRole, r);
            it->setIcon(QIcon(px.isNull() ? placeholderThumb(72,72) : px.scaled(72,72, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
            it->setToolTip(r);
            ePostImages_->addItem(it);
        }
        if (!editPost_.images.isEmpty()) {
            ePostImages_->setCurrentRow(0);
            setPreview(ePostImage_, images_.loadPixmap(editPost_.images.first()), "Изображение записи");
        } else {
            setPreview(ePostImage_, QPixmap(), "Изображение записи");
        }
    }
    loading_ = false;

    setDirty(true);
}

void MainWindow::onEditPostImageThumbChanged() {
    if (loading_) return;
    auto items = ePostImages_->selectedItems();
    if (items.isEmpty()) return;
    const QString rel = items.first()->data(Qt::UserRole).toString();
    setPreview(ePostImage_, images_.loadPixmap(rel), "Изображение записи");
}
