#include <QtTest>
#include "GitStatusParser.h"
#include "GitDiffParser.h"
#include "GitBranchParser.h"

class TestParsers : public QObject {
    Q_OBJECT
private slots:
    void testStatusParserModified();
    void testStatusParserAdded();
    void testStatusParserDeleted();
    void testStatusParserRenamed();
    void testStatusParserConflict();
    void testStatusParserUntracked();
    void testStatusParserChinesePath();
    void testStatusParserPathWithSpaces();
    void testStatusParserRenameWithSpaces();
    void testStatusParserUnmergedAAandDD();
    void testDiffParserAdd();
    void testDiffParserDelete();
    void testDiffParserRename();
    void testDiffParserEmpty();
    void testBranchParserNormal();
    void testBranchParserDetached();
    void testBranchParserTracking();
};

void TestParsers::testStatusParserModified() {
    QByteArray input("1 .M N... 100644 100644 100644 abc123 def456 file.txt");
    input.append('\0');
    GitSnapshot snap = GitStatusParser::parse(input);
    QCOMPARE(snap.files.size(), 1);
    QCOMPARE(snap.files[0].status, FileStatus::Modified);
    QCOMPARE(snap.files[0].path, QString("file.txt"));
}

void TestParsers::testStatusParserAdded() {
    QByteArray input("1 A. N... 000000 100644 100000 abc123 def456 new.txt");
    input.append('\0');
    GitSnapshot snap = GitStatusParser::parse(input);
    QCOMPARE(snap.files.size(), 1);
    QCOMPARE(snap.files[0].status, FileStatus::Added);
    QCOMPARE(snap.files[0].path, QString("new.txt"));
}

void TestParsers::testStatusParserDeleted() {
    QByteArray input("1 D. N... 100644 000000 000000 abc123 000000 old.txt");
    input.append('\0');
    GitSnapshot snap = GitStatusParser::parse(input);
    QCOMPARE(snap.files.size(), 1);
    QCOMPARE(snap.files[0].status, FileStatus::Deleted);
    QCOMPARE(snap.files[0].path, QString("old.txt"));
}

void TestParsers::testStatusParserRenamed() {
    QByteArray input;
    input.append("2 R. N... 100644 100644 100644 abc123 def456 R100 new.txt");
    input.append('\0');
    input.append("old.txt");
    input.append('\0');
    GitSnapshot snap = GitStatusParser::parse(input);
    QCOMPARE(snap.files.size(), 1);
    QCOMPARE(snap.files[0].status, FileStatus::Renamed);
    QCOMPARE(snap.files[0].path, QString("new.txt"));
    QCOMPARE(snap.files[0].oldPath, QString("old.txt"));
}

void TestParsers::testStatusParserConflict() {
    QByteArray input("u UU N... 100644 100644 100644 100644 abc123 def456 ghi789 conflict.txt");
    input.append('\0');
    GitSnapshot snap = GitStatusParser::parse(input);
    QCOMPARE(snap.files.size(), 1);
    QCOMPARE(snap.files[0].status, FileStatus::Conflict);
    QCOMPARE(snap.files[0].path, QString("conflict.txt"));
}

void TestParsers::testStatusParserUntracked() {
    QByteArray input("? untracked.txt");
    input.append('\0');
    GitSnapshot snap = GitStatusParser::parse(input);
    QCOMPARE(snap.files.size(), 1);
    QCOMPARE(snap.files[0].status, FileStatus::Untracked);
    QCOMPARE(snap.files[0].path, QString("untracked.txt"));
}

// A non-ASCII path arrives as raw UTF-8 under -z. Without -z git C-quotes it
// to "\344\270\255..." and the entry is unusable.
void TestParsers::testStatusParserChinesePath() {
    QByteArray input("? ");
    input.append(QString::fromUtf8("\xe4\xb8\xad\xe6\x96\x87\xe6\x96\x87\xe4\xbb\xb6.txt").toUtf8());
    input.append('\0');
    GitSnapshot snap = GitStatusParser::parse(input);
    QCOMPARE(snap.files.size(), 1);
    QCOMPARE(snap.files[0].status, FileStatus::Untracked);
    QCOMPARE(snap.files[0].path, QString::fromUtf8("\xe4\xb8\xad\xe6\x96\x87\xe6\x96\x87\xe4\xbb\xb6.txt"));
}

// A path may contain spaces, so it must be read from its fixed offset and
// re-joined, never taken as the last whitespace-separated field.
void TestParsers::testStatusParserPathWithSpaces() {
    QByteArray input("1 .M N... 100644 100644 100644 abc123 def456 my file.txt");
    input.append('\0');
    GitSnapshot snap = GitStatusParser::parse(input);
    QCOMPARE(snap.files.size(), 1);
    QCOMPARE(snap.files[0].path, QString("my file.txt"));
}

// Both paths of a rename can contain spaces; the second comes from its own
// NUL field and must not be swallowed as a record.
void TestParsers::testStatusParserRenameWithSpaces() {
    QByteArray input;
    input.append("2 R. N... 100644 100644 100644 abc123 def456 R100 renamed base.txt");
    input.append('\0');
    input.append("base.txt");
    input.append('\0');
    input.append("? untouched.txt");
    input.append('\0');
    GitSnapshot snap = GitStatusParser::parse(input);
    QCOMPARE(snap.files.size(), 2);
    QCOMPARE(snap.files[0].status, FileStatus::Renamed);
    QCOMPARE(snap.files[0].path, QString("renamed base.txt"));
    QCOMPARE(snap.files[0].oldPath, QString("base.txt"));
    QCOMPARE(snap.files[1].path, QString("untouched.txt"));
}

// AA (both added) and DD (both deleted) are unmerged states. They must be
// recognised as conflicts via the record type, not by comparing XY letters in
// an order where 'A' or 'D' can win before 'U'.
void TestParsers::testStatusParserUnmergedAAandDD() {
    QByteArray input;
    input.append("u AA N... 100644 100644 100644 100644 abc123 def456 ghi789 both added.txt");
    input.append('\0');
    input.append("u DD N... 100644 100644 100644 100644 abc123 def456 ghi789 both deleted.txt");
    input.append('\0');
    GitSnapshot snap = GitStatusParser::parse(input);
    QCOMPARE(snap.files.size(), 2);
    QCOMPARE(snap.files[0].status, FileStatus::Conflict);
    QCOMPARE(snap.files[0].path, QString("both added.txt"));
    QCOMPARE(snap.files[1].status, FileStatus::Conflict);
    QCOMPARE(snap.files[1].path, QString("both deleted.txt"));
}


void TestParsers::testDiffParserAdd() {
    QByteArray input = "5\t0\tfile.txt\n";
    GitSnapshot snap = GitDiffParser::parse(input);
    QCOMPARE(snap.diffs.size(), 1);
    QCOMPARE(snap.diffs[0].type, DiffEntry::Type::Add);
    QCOMPARE(snap.diffs[0].newPath, QString("file.txt"));
    QCOMPARE(snap.diffs[0].additions, 5);
}

void TestParsers::testDiffParserDelete() {
    QByteArray input = "0\t3\told.txt\n";
    GitSnapshot snap = GitDiffParser::parse(input);
    QCOMPARE(snap.diffs.size(), 1);
    QCOMPARE(snap.diffs[0].type, DiffEntry::Type::Delete);
    QCOMPARE(snap.diffs[0].oldPath, QString("old.txt"));
    QCOMPARE(snap.diffs[0].deletions, 3);
}

void TestParsers::testDiffParserRename() {
    QByteArray input = "2\t1\told.txt\tnew.txt\n";
    GitSnapshot snap = GitDiffParser::parse(input);
    QCOMPARE(snap.diffs.size(), 1);
    QCOMPARE(snap.diffs[0].type, DiffEntry::Type::Rename);
    QCOMPARE(snap.diffs[0].oldPath, QString("old.txt"));
    QCOMPARE(snap.diffs[0].newPath, QString("new.txt"));
}

void TestParsers::testDiffParserEmpty() {
    QByteArray input = "";
    GitSnapshot snap = GitDiffParser::parse(input);
    QCOMPARE(snap.diffs.size(), 0);
}

void TestParsers::testBranchParserNormal() {
    QByteArray input = "refs/heads/main\tabc123\trefs/heads/main\t\t\t*\n";
    GitSnapshot snap = GitBranchParser::parse(input);
    QCOMPARE(snap.branches.size(), 1);
    QCOMPARE(snap.branches[0].name, QString("refs/heads/main"));
    QCOMPARE(snap.branches[0].isCurrent, true);
}

void TestParsers::testBranchParserDetached() {
    QByteArray input = "HEAD\tabc123\tHEAD\t\t\t \n";
    GitSnapshot snap = GitBranchParser::parse(input);
    QCOMPARE(snap.branches.size(), 1);
    QCOMPARE(snap.branches[0].name, QString("HEAD"));
}

void TestParsers::testBranchParserTracking() {
    QByteArray input = "refs/heads/feature\tabc123\trefs/heads/feature\torigin/feature\tahead 3, behind 1\t \n";
    GitSnapshot snap = GitBranchParser::parse(input);
    QCOMPARE(snap.branches.size(), 1);
    QCOMPARE(snap.branches[0].name, QString("refs/heads/feature"));
    QCOMPARE(snap.branches[0].upstream, QString("origin/feature"));
    QCOMPARE(snap.branches[0].ahead, 3);
    QCOMPARE(snap.branches[0].behind, 1);
}

QTEST_MAIN(TestParsers)
#include "test_parsers.moc"
