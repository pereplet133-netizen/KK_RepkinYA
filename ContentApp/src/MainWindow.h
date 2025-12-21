#pragma once

#include <QMainWindow>

#include "Db.h"
#include "ImageStore.h"
#include "BlogRepository.h"
#include "PostRepository.h"

class QListWidget;
class QLineEdit;
class QTextEdit;
class QComboBox;
class QLabel;
class QPushButton;
class QTextBrowser;
class QStackedWidget;

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    // left list
    void onBlogClicked();

    // modes
    void onEnterEdit();
    void onBackToView();

    // blog actions
    void onCreateBlog();
    void onDeleteBlog();
    void onSave();

    // edit: blog images
    void onAddBlogImage();
    void onRemoveBlogImage();
    void onEditBlogImageThumbChanged();

    // edit: posts
    void onCreatePost();
    void onDeletePost();
    void onEditPostSelectionChanged();

    // edit: post images
    void onAddPostImage();
    void onRemovePostImage();
    void onEditPostImageThumbChanged();

    // view page interactions
    void onViewBlogImageThumbChanged();
    void onViewPostSelectionChanged();
    void onViewPostImageThumbChanged();

    // filters
    void onFilterChanged();

private:
    enum class Page { View, Edit };

    void initStorage();
    void buildUi();

    // data load
    void reloadBlogList(bool keepSelection = true);
    bool loadBlogById(const QString& blogId);   // loads into currentBlog_
    void clearCurrent();

    // view page
    void showViewBlog();
    void reloadViewPosts();
    void showViewPostById(const QString& postId);
    void clearViewPost();

    // edit page
    void enterEditModeForCurrent();
    void showEditBlog();
    void reloadEditPosts();
    void showEditPostById(const QString& postId);
    void clearEditPost();

    // save/discard
    bool saveInternal(QString* error = nullptr);
    void discardEdits();

    bool maybeSaveIfDirty();
    void setDirty(bool v);

    bool ensureCurrentBlogSaved(); // for creating post
    void switchPage(Page p);

private:
    // storage
    Db db_;
    ImageStore images_;
    BlogRepository blogRepo_{&db_, &images_};
    PostRepository postRepo_{&db_, &images_};

    // state
    Page page_ = Page::View;
    bool dirty_ = false;
    bool loading_ = false;
    bool savePromptActive_ = false;

    Blog currentBlog_;
    bool hasBlog_ = false;

    Post editPost_;
    bool hasEditPost_ = false;

    QString viewSelectedPostId_;

    // left UI
    QLineEdit* searchEdit_ = nullptr;
    QComboBox* categoryFilter_ = nullptr;
    QLineEdit* tagFilter_ = nullptr;
    QListWidget* blogList_ = nullptr;

    QPushButton* createBlogBtnLeft_ = nullptr;
    QPushButton* deleteBlogBtnLeft_ = nullptr;

    // right pages
    QStackedWidget* pages_ = nullptr;

    // -------- VIEW page widgets --------
    QWidget* viewPage_ = nullptr;
    QLabel* vTitle_ = nullptr;
    QLabel* vMeta_ = nullptr;
    QTextBrowser* vDesc_ = nullptr;
    QTextBrowser* vContent_ = nullptr;

    QLabel* vCover_ = nullptr;
    QListWidget* vBlogImages_ = nullptr;

    QPushButton* vEditBtn_ = nullptr;
    QPushButton* vCreateBtn_ = nullptr;

    QListWidget* vPostList_ = nullptr;
    QLabel* vPostTitle_ = nullptr;
    QLabel* vPostMeta_ = nullptr;
    QTextBrowser* vPostContent_ = nullptr;

    QLabel* vPostImage_ = nullptr;
    QListWidget* vPostImages_ = nullptr;

    // -------- EDIT page widgets --------
    QWidget* editPage_ = nullptr;
    QPushButton* backBtn_ = nullptr;
    QPushButton* saveBtn_ = nullptr;

    QLineEdit* eBlogTitle_ = nullptr;
    QLineEdit* eBlogCategory_ = nullptr;
    QLineEdit* eBlogTags_ = nullptr;
    QTextEdit* eBlogDesc_ = nullptr;
    QTextEdit* eBlogContent_ = nullptr;

    QLabel* eBlogCover_ = nullptr;
    QListWidget* eBlogImages_ = nullptr;
    QPushButton* eAddBlogImgBtn_ = nullptr;
    QPushButton* eRmBlogImgBtn_ = nullptr;

    QListWidget* ePostList_ = nullptr;
    QPushButton* eCreatePostBtn_ = nullptr;
    QPushButton* eDeletePostBtn_ = nullptr;

    QLineEdit* ePostTitle_ = nullptr;
    QLineEdit* ePostTags_ = nullptr;
    QTextEdit* ePostContent_ = nullptr;

    QLabel* ePostImage_ = nullptr;
    QListWidget* ePostImages_ = nullptr;
    QPushButton* eAddPostImgBtn_ = nullptr;
    QPushButton* eRmPostImgBtn_ = nullptr;
};
