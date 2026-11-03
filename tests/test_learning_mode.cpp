// v4-P6-5 Learning Mode MVP tests:
//   1. topic table integrity (3 groups, 10 topics, unique ids)
//   2. topic content non-empty and teaching-relevant
//   3. selectTopic shows content (currentTopicTitle reflects selection)
//   4. unknown id is rejected
//   5. entry restored in MainWindow (learnButton exists + connected)
#include <QtTest>
#include "test_settings_isolation.h"
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QTextBrowser>
#include <QTextDocumentFragment>
#include <QLineEdit>
#include <QLabel>
#include <QDialog>
#include <QPushButton>
#include "LearningWidget.h"
#include "MainWindow.h"

// Plain text of a topic body: searching must see what the reader sees, not
// HTML attribute names like "style=".
static QString learningPlainOf(const QString &html) {
    return QTextDocumentFragment::fromHtml(html).toPlainText().toLower();
}

class TestLearningMode : public QObject {
    Q_OBJECT
private:
    int groupCount(QTreeWidget *tree) const {
        int count = 0;
        for (int i = 0; i < tree->topLevelItemCount(); ++i) {
            if (tree->topLevelItem(i)->childCount() > 0) ++count;
        }
        return count;
    }

private slots:
    void initTestCase() { isolateTestSettings(); }
    void contentMatchesCurrentBranchGraphUI() {
        // v4-P6-21 ISSUE-15: the learning content must describe the
        // CURRENT product (recent-30 default, 查看关系图 entry).
        const QList<LearningTopic> &topics = LearningWidget::topics();
        QString allText;
        for (const auto &t : topics) {
            allText += t.title + QLatin1Char('\n') + t.contentHtml
                       + QLatin1Char('\n');
        }
        QVERIFY2(!allText.contains(QStringLiteral("最近 60")),
                 "stale '最近 60' still present in learning content");
        QVERIFY2(!allText.contains(QStringLiteral("适应窗口")),
                 "stale '适应窗口' still present in learning content");
        QVERIFY2(!allText.contains(QStringLiteral("按前缀分组")),
                 "stale '按前缀分组' still present in learning content");
        QVERIFY2(allText.contains(QStringLiteral("最近 30")),
                 "missing current '最近 30' in learning content");
        QVERIFY2(allText.contains(QStringLiteral("查看关系图")),
                 "missing current '查看关系图' in learning content");
        QVERIFY2(allText.contains(QStringLiteral("不会按名称前缀")),
                 "missing current no-prefix-grouping contract");
        QVERIFY2(allText.contains(QStringLiteral("搜索（说明/Hash/作者）")),
                 "missing documented search fields in learning content");
    }
    void topicTableIntegrity() {
        const QList<LearningTopic> &topics = LearningWidget::topics();
        // v4-P6-9: expanded to 10 groups / 75 topics covering every
        // aspect; v4-P6-18: +3 usage-tutorial groups (远程协作/高级…)
        // -> 13 groups / 83 topics.
        QVERIFY2(topics.size() >= 70,
                 qPrintable(QString("expected >=70 topics, got %1")
                                .arg(topics.size())));

        QStringList groups;
        QSet<QString> ids;
        for (const LearningTopic &topic : topics) {
            QVERIFY(!topic.id.isEmpty());
            QVERIFY(!topic.title.isEmpty());
            QVERIFY(!topic.group.isEmpty());
            QVERIFY(!topic.contentHtml.isEmpty());
            QVERIFY(!ids.contains(topic.id));
            ids.insert(topic.id);
            if (!groups.contains(topic.group)) groups.append(topic.group);
        }
        // The ten required groups.
        const QStringList required = {
            QStringLiteral("Git基础"),
            QStringLiteral("仓库操作"),
            QStringLiteral("文件与提交"),
            QStringLiteral("分支工作流"),
            QStringLiteral("高级历史操作"),
            QStringLiteral("临时工作与版本标记"),
            QStringLiteral("Remote 与同步"),
            QStringLiteral("Commit Graph"),
            QStringLiteral("GitHub"),
            QStringLiteral("冲突处理")};
        for (const QString &group : required) {
            QVERIFY2(groups.contains(group),
                     qPrintable(QStringLiteral("missing group: %1").arg(group)));
        }
        QCOMPARE(groups.size(), 13);

        // Core topics that must exist.
        const QStringList mustHave = {
            QStringLiteral("git-what-is"), QStringLiteral("repository"),
            QStringLiteral("worktree"), QStringLiteral("index"),
            QStringLiteral("head"), QStringLiteral("commit"),
            QStringLiteral("branch"), QStringLiteral("tag"),
            QStringLiteral("open-repo"), QStringLiteral("init-repo"),
            QStringLiteral("clone-repo"), QStringLiteral("env-detect"),
            QStringLiteral("file-changes"), QStringLiteral("diff"),
            QStringLiteral("stage"), QStringLiteral("unstage"),
            QStringLiteral("commit-op"), QStringLiteral("create-branch"),
            QStringLiteral("switch-branch"), QStringLiteral("delete-branch"),
            QStringLiteral("merge"), QStringLiteral("merge-conflict"),
            QStringLiteral("cherry-pick"), QStringLiteral("rebase"),
            QStringLiteral("rebase-continue"), QStringLiteral("rebase-abort"),
            QStringLiteral("bisect"), QStringLiteral("stash"),
            QStringLiteral("stash-apply"), QStringLiteral("stash-pop"),
            QStringLiteral("stash-drop"), QStringLiteral("remote"),
            QStringLiteral("origin"), QStringLiteral("fetch"),
            QStringLiteral("pull"), QStringLiteral("push"),
            QStringLiteral("read-graph"), QStringLiteral("merge-commit"),
            QStringLiteral("github-optional"), QStringLiteral("pat"),
            QStringLiteral("github-release"), QStringLiteral("release-notes"),
            QStringLiteral("release-assets"), QStringLiteral("what-conflict"),
            QStringLiteral("conflict-markers"), QStringLiteral("manual-resolve")};
        for (const QString &id : mustHave) {
            QVERIFY2(ids.contains(id),
                     qPrintable(QStringLiteral("missing topic: %1").arg(id)));
        }
    }

    void teachingContent() {
        const QList<LearningTopic> &topics = LearningWidget::topics();
        // Content must carry real teaching text, not placeholders.
        for (const LearningTopic &topic : topics) {
            QVERIFY2(topic.contentHtml.contains(QStringLiteral("用途"))
                         || topic.contentHtml.contains(QStringLiteral("Git")),
                     qPrintable(topic.id + " content is not teaching text"));
            // v4-P6-9: every topic must include the required teaching
            // parts (what / steps / notes / risks).
            QVERIFY2(topic.contentHtml.contains(QStringLiteral("基本步骤")),
                     qPrintable(topic.id + " missing 步骤"));
            QVERIFY2(topic.contentHtml.contains(QStringLiteral("注意事项")),
                     qPrintable(topic.id + " missing 注意"));
            QVERIFY2(topic.contentHtml.contains(QStringLiteral("常见风险")),
                     qPrintable(topic.id + " missing 风险"));
            QVERIFY(topic.contentHtml.contains(QStringLiteral("QtGitStudio"))
                    || topic.id == QStringLiteral("git-what-is"));
        }
    }

    void selectTopicShowsContent() {
        LearningWidget widget;
        QVERIFY(widget.selectTopic(QStringLiteral("stash")));
        QCOMPARE(widget.currentTopicTitle(), QString("Stash 暂存"));
        QTextBrowser *content = widget.findChild<QTextBrowser *>("learningContent");
        QVERIFY(content != nullptr);
        QVERIFY(!content->toPlainText().isEmpty());
        QVERIFY(content->toPlainText().contains(QStringLiteral("Stash")));
        QVERIFY(content->toPlainText().contains(QStringLiteral("QtGitStudio")));
        QVERIFY(content->toPlainText().contains(QStringLiteral("基本步骤")));

        // Switching topic updates the content area.
        QVERIFY(widget.selectTopic(QStringLiteral("rebase")));
        QCOMPARE(widget.currentTopicTitle(), QString("Rebase 变基"));
        QVERIFY(content->toPlainText().contains(QStringLiteral("Rebase")));
        QVERIFY(content->toPlainText().contains(QStringLiteral("Hash")));

        // Back and forth between groups works.
        QVERIFY(widget.selectTopic(QStringLiteral("git-what-is")));
        QCOMPARE(widget.currentTopicTitle(), QString("Git是什么"));
        QVERIFY(widget.selectTopic(QStringLiteral("github-release")));
        QCOMPARE(widget.currentTopicTitle(), QString("GitHub Release"));
    }

    void unknownTopicRejected() {
        LearningWidget widget;
        // v4-P6-10: the widget auto-selects the first topic on open, so
        // the title is non-empty by design; an unknown id is rejected
        // and the current topic stays.
        QVERIFY(!widget.currentTopicTitle().isEmpty());
        const QString before = widget.currentTopicTitle();
        QVERIFY(!widget.selectTopic(QStringLiteral("no-such-topic")));
        QCOMPARE(widget.currentTopicTitle(), before);
    }

    // v4-P6-10: opening the widget must not show a blank content page -
    // the first topic is selected automatically.
    void opensWithFirstTopicSelected() {
        LearningWidget widget;
        QTextBrowser *content =
            widget.findChild<QTextBrowser *>("learningContent");
        QVERIFY(content != nullptr);
        QVERIFY(!content->toPlainText().isEmpty());
        QCOMPARE(widget.currentTopicTitle(), QString("Git是什么"));
    }

    void topicTreeGroups() {
        LearningWidget widget;
        QTreeWidget *tree = widget.findChild<QTreeWidget *>("learningTopicTree");
        QVERIFY(tree != nullptr);
        // v4-P6-9: ten groups.
        QCOMPARE(groupCount(tree), 13);
        // Every topic is present as a leaf item.
        int leaves = 0;
        for (int i = 0; i < tree->topLevelItemCount(); ++i) {
            leaves += tree->topLevelItem(i)->childCount();
        }
        QVERIFY2(leaves >= 70,
                 qPrintable(QString("expected >=70 leaves, got %1").arg(leaves)));
    }

    void searchFiltersByTitle() {
        LearningWidget widget;
        const int total = widget.visibleTopicCount();
        QVERIFY2(total > 10, qPrintable(QStringLiteral("only %1 topics").arg(total)));

        widget.setSearchQuery(QStringLiteral("rebase"));
        const QStringList ids = widget.visibleTopicIds();
        QVERIFY(!ids.isEmpty());
        QVERIFY2(ids.size() < total, "search did not narrow the list");

        // Survivors must genuinely contain the needle; dropped ones must not.
        for (const LearningTopic &topic : LearningWidget::topics()) {
            const bool hit = topic.title.contains(QStringLiteral("rebase"), Qt::CaseInsensitive)
                || topic.group.contains(QStringLiteral("rebase"), Qt::CaseInsensitive)
                || learningPlainOf(topic.contentHtml).contains(QStringLiteral("rebase"));
            if (ids.contains(topic.id)) {
                QVERIFY2(hit, qPrintable(topic.id + " kept but does not contain the query"));
            } else {
                QVERIFY2(!hit, qPrintable(topic.id + " matches but was filtered out"));
            }
        }
    }

    void searchMatchesBodyText() {
        LearningWidget widget;
        // "三方" only occurs in the body of the three-way comparison topic, so
        // a title-only implementation fails here.
        widget.setSearchQuery(QStringLiteral("三方"));
        QVERIFY2(widget.visibleTopicIds().contains(QStringLiteral("conflict-three-way")),
                 qPrintable(widget.visibleTopicIds().join(QLatin1Char(','))));

        // HTML attributes must not be searchable: "style=" appears in the tags
        // of nearly every topic, so a raw-HTML search would return everything.
        LearningWidget raw;
        raw.setSearchQuery(QStringLiteral("style="));
        LearningWidget reference;
        QVERIFY2(raw.visibleTopicCount() < reference.visibleTopicCount(),
                 "search matched raw HTML attributes instead of visible text");
    }

    void searchIsCaseInsensitive() {
        LearningWidget widget;
        widget.setSearchQuery(QStringLiteral("REBASE"));
        const int upper = widget.visibleTopicCount();
        QVERIFY(upper > 0);
        widget.setSearchQuery(QStringLiteral("rebase"));
        QCOMPARE(widget.visibleTopicCount(), upper);
    }

    void clearingSearchRestoresEverything() {
        LearningWidget widget;
        const int total = widget.visibleTopicCount();
        widget.setSearchQuery(QStringLiteral("merge"));
        QVERIFY(widget.visibleTopicCount() < total);
        widget.setSearchQuery(QString());
        QCOMPARE(widget.visibleTopicCount(), total);
        QCOMPARE(widget.visibleTopicIds().size(), total);
        QVERIFY(!widget.searchHasNoResults());
    }

    void searchWithoutHitsShowsPlaceholder() {
        LearningWidget widget;
        widget.setSearchQuery(QStringLiteral("zzzz-no-such-topic-zzzz"));
        QCOMPARE(widget.visibleTopicCount(), 0);
        QVERIFY(widget.searchHasNoResults());

        auto *hint = widget.findChild<QLabel *>(QStringLiteral("learningNoResults"));
        QVERIFY(hint != nullptr);
        QVERIFY(!hint->isHidden());

        widget.setSearchQuery(QString());
        QVERIFY(!widget.searchHasNoResults());
        QVERIFY(hint->isHidden());
    }

    void searchHidesGroupsWithoutMatches() {
        LearningWidget widget;
        widget.setSearchQuery(QStringLiteral("rebase"));

        auto *tree = widget.findChild<QTreeWidget *>(QStringLiteral("learningTopicTree"));
        QVERIFY(tree != nullptr);

        int visibleGroups = 0;
        for (int i = 0; i < tree->topLevelItemCount(); ++i) {
            QTreeWidgetItem *group = tree->topLevelItem(i);
            if (group->isHidden()) {
                continue;
            }
            ++visibleGroups;
            int shown = 0;
            for (int j = 0; j < group->childCount(); ++j) {
                if (!group->child(j)->isHidden()) {
                    ++shown;
                }
            }
            QVERIFY2(shown > 0, qPrintable(QStringLiteral("empty group left visible: ")
                                           + group->text(0)));
        }
        QVERIFY(visibleGroups > 0);
    }

    void searchBoxIsWiredToFiltering() {
        LearningWidget widget;
        auto *box = widget.findChild<QLineEdit *>(QStringLiteral("learningSearch"));
        QVERIFY(box != nullptr);
        QVERIFY(!box->placeholderText().isEmpty());

        const int total = widget.visibleTopicCount();
        box->setText(QStringLiteral("rebase"));    // simulates typing
        QVERIFY(widget.visibleTopicCount() < total);
        QCOMPARE(widget.searchQuery(), QStringLiteral("rebase"));

        box->clear();
        QCOMPARE(widget.visibleTopicCount(), total);
    }

    void mainWindowEntryRestored() {
        MainWindow window;
        QPushButton *learnButton = window.findChild<QPushButton *>("learnButton");
        QVERIFY(learnButton != nullptr);
        // v4-P6-11: the button carries a light 🎓 icon.
        QVERIFY(learnButton->text().contains(QStringLiteral("学习模式")));
        QVERIFY(!learnButton->toolTip().isEmpty());
        // Button is enabled inside the workspace header (not disabled).
        QVERIFY(learnButton->isEnabled());
    }

    // v4-P6-11: expanded topics - GitHub connect flow and graph view
    // tools must exist with full teaching structure.
    void expandedTopicsPresent() {
        const QList<LearningTopic> &topics = LearningWidget::topics();
        QSet<QString> ids;
        for (const LearningTopic &topic : topics) {
            ids.insert(topic.id);
        }
        QVERIFY(ids.contains(QStringLiteral("github-connect")));
        QVERIFY(ids.contains(QStringLiteral("graph-view-tools")));
        for (const LearningTopic &topic : topics) {
            if (topic.id == QStringLiteral("github-connect")
                || topic.id == QStringLiteral("graph-view-tools")) {
                QVERIFY(topic.contentHtml.contains(QStringLiteral("基本步骤")));
                QVERIFY(topic.contentHtml.contains(QStringLiteral("注意事项")));
                QVERIFY(topic.contentHtml.contains(QStringLiteral("常见风险")));
            }
        }
    }
};

QTEST_MAIN(TestLearningMode)
#include "test_learning_mode.moc"
