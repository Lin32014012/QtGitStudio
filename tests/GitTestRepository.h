#pragma once
#include <QTemporaryDir>
#include <QString>
#include <memory>

class GitTestRepository {
public:
    GitTestRepository();
    ~GitTestRepository();
    QString path() const { return m_dir->path(); }
    bool isValid() const { return m_dir && m_dir->isValid(); }
    // Exposed so a case can build a specific history (e.g. an unresolved
    // merge) on top of the default one-commit repository.
    bool runGit(const QStringList &args);
private:
    std::unique_ptr<QTemporaryDir> m_dir;
};
