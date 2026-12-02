#include "GitStatusParser.h"

#include <QList>

// Parses `git status --porcelain=v2 -z`.
//
// The -z form is mandatory for correctness, not just convenience: without it
// git C-quotes any path containing non-ASCII bytes, so a Chinese filename
// arrives as "\344\270\255..." and is unusable, and a rename record packs both
// paths into one line separated by a tab. With -z every record is
// NUL-terminated, paths are raw UTF-8, and a rename/copy record is followed by
// a second NUL field holding the original path.
//
// Record shapes (all NUL terminated):
//   1 <XY> <sub> <mH> <mI> <mW> <hH> <hI> <path>               (8 fixed)
//   2 <XY> <sub> <mH> <mI> <mW> <hH> <hI> <X><score> <path>    (9 fixed)
//     ... and the NEXT NUL field is <origPath>
//   u <XY> <sub> <m1> <m2> <m3> <mW> <h1> <h2> <h3> <path>     (10 fixed)
//   ? <path>
//   ! <path>   (ignored, skipped)
//   # ...      (headers, skipped)
//
// The fixed-field count differs per record type, so the path starts after a
// type-specific offset and is re-joined with spaces: a path may itself contain
// spaces and must never be taken as "the last field".
GitSnapshot GitStatusParser::parse(const QByteArray &output) {
    GitSnapshot snap;
    QByteArray data = output;
    while (data.endsWith('\0')) {
        data.chop(1);
    }
    if (data.isEmpty()) {
        return snap;
    }

    const QList<QByteArray> fields = data.split('\0');
    for (int i = 0; i < fields.size(); ++i) {
        const QString record = QString::fromUtf8(fields.at(i));
        if (record.isEmpty()) {
            continue;
        }
        if (record.startsWith(QLatin1Char('#'))) {
            continue;  // header line
        }
        if (record.startsWith(QLatin1String("! "))) {
            continue;  // ignored
        }
        if (record.startsWith(QLatin1String("? "))) {
            FileEntry entry;
            entry.status = FileStatus::Untracked;
            entry.path = record.mid(2);
            if (!entry.path.isEmpty()) {
                snap.files.append(entry);
            }
            continue;
        }

        const QChar kind = record.at(0);
        const QStringList parts = record.split(QLatin1Char(' '));
        if (parts.size() < 2) {
            continue;
        }

        FileEntry entry;
        const QString xy = parts.at(1);
        entry.xy[0] = xy.size() > 0 ? xy.at(0).toLatin1() : ' ';
        entry.xy[1] = xy.size() > 1 ? xy.at(1).toLatin1() : ' ';

        if (kind == QLatin1Char('2')) {
            // Rename or copy. The original path is the next NUL field, which
            // this loop must consume so it is not mistaken for a record.
            entry.status =
                (entry.xy[0] == 'C') ? FileStatus::Modified : FileStatus::Renamed;
            entry.path = parts.mid(9).join(QLatin1Char(' '));
            if (i + 1 < fields.size()) {
                entry.oldPath = QString::fromUtf8(fields.at(++i));
            }
        } else if (kind == QLatin1Char('u')) {
            // Unmerged. AA/DD/AU/UA/DU/UD all land here: the classification is
            // structural (record type) rather than inferred from which letter
            // appears first, so the "A before U" ordering bug cannot recur.
            entry.status = FileStatus::Conflict;
            entry.path = parts.mid(10).join(QLatin1Char(' '));
        } else if (kind == QLatin1Char('1')) {
            const char x = entry.xy[0];
            const char y = entry.xy[1];
            if (x == 'A' || y == 'A') {
                entry.status = FileStatus::Added;
            } else if (x == 'D' || y == 'D') {
                entry.status = FileStatus::Deleted;
            } else {
                entry.status = FileStatus::Modified;
            }
            entry.path = parts.mid(8).join(QLatin1Char(' '));
        } else {
            continue;  // unknown record type
        }

        if (!entry.path.isEmpty()) {
            snap.files.append(entry);
        }
    }
    return snap;
}
