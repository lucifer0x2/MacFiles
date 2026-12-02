#include "FileOperations.h"

#include "FileSystem.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QtConcurrentRun>

namespace core {

namespace {

// `paths` must be normalized: "/a/b/" has no file name, and duplicates would
// be counted twice.
QString describe(const QStringList &paths)
{
    return paths.size() == 1 ? QStringLiteral("\"%1\"").arg(QFileInfo(paths.first()).fileName())
                             : QStringLiteral("%1 items").arg(paths.size());
}

} // namespace

FileOperations::FileOperations(QObject *parent) : QObject(parent)
{
    m_trash = [](const QString &path, QString *pathInTrash) { return QFile::moveToTrash(path, pathInTrash); };
    m_progressTimer.setInterval(100);
    connect(&m_progressTimer, &QTimer::timeout, this, &FileOperations::progressChanged);
}

FileOperations::~FileOperations()
{
    m_watcher.waitForFinished();
}

void FileOperations::setTrashFunction(TrashFunction function)
{
    m_trash = std::move(function);
}

double FileOperations::progress() const
{
    return m_stepsTotal > 0 ? double(m_stepsDone.load()) / m_stepsTotal : 0.0;
}

QString FileOperations::validateName(const QString &name) const
{
    if (name.trimmed().isEmpty())
        return QStringLiteral("A name is required.");
    if (name.contains(QLatin1Char('/')))
        return QStringLiteral("Names cannot contain \"/\".");
    if (name == QLatin1String(".") || name == QLatin1String(".."))
        return QStringLiteral("\"%1\" is not a valid name.").arg(name);
    if (name.toUtf8().size() > 255)
        return QStringLiteral("The name is too long.");
    return {};
}

QString FileOperations::createFolder(const QString &directory, const QString &name)
{
    if (const QString problem = validateName(name); !problem.isEmpty())
        return problem;
    const QString path = QDir(directory).filePath(name);
    if (fs::exists(path))
        return QStringLiteral("\"%1\" already exists.").arg(name);
    if (m_busy)
        return QStringLiteral("Another file operation is still running.");

    const Outcome outcome = execute({{Step::MakeDir, {}, path}});
    if (outcome.done.isEmpty())
        return QStringLiteral("The folder could not be created.");
    m_undo.append({QStringLiteral("New Folder"), outcome.done});
    m_redo.clear();
    emit stateChanged();
    return {};
}

QString FileOperations::rename(const QString &path, const QString &newName)
{
    if (const QString problem = validateName(newName); !problem.isEmpty())
        return problem;
    const QFileInfo info(path);
    if (newName == info.fileName())
        return {};
    const QString target = info.dir().filePath(newName);
    // A change of letter case names the same file on a case-insensitive volume.
    const bool caseOnly = newName.compare(info.fileName(), Qt::CaseInsensitive) == 0;
    if (!caseOnly && fs::exists(target))
        return QStringLiteral("\"%1\" already exists.").arg(newName);
    if (m_busy)
        return QStringLiteral("Another file operation is still running.");

    if (!QFile::rename(path, target))
        return QStringLiteral("\"%1\" could not be renamed.").arg(info.fileName());
    m_undo.append({QStringLiteral("Rename"), {{Step::Move, path, target}}});
    m_redo.clear();
    emit stateChanged();
    return {};
}

QStringList FileOperations::conflicts(const QStringList &sources, const QString &directory) const
{
    QStringList names;
    const QString destination = QDir::cleanPath(directory);
    for (const QString &source : fs::normalized(sources)) {
        const QFileInfo info(source);
        if (fs::isSameDirectory(info.absolutePath(), destination))
            continue;
        if (fs::exists(QDir(destination).filePath(info.fileName())))
            names.append(info.fileName());
    }
    return names;
}

QList<FileOperations::Step> FileOperations::planTransfer(Step::Kind kind, const QStringList &sources,
                                                        const QString &directory, int policy,
                                                        QStringList *errors) const
{
    QList<Step> plan;
    const QString destination = QDir::cleanPath(directory);
    for (const QString &source : fs::normalized(sources)) {
        const QFileInfo info(source);
        if (!fs::exists(source)) {
            errors->append(QStringLiteral("\"%1\" no longer exists.").arg(info.fileName()));
            continue;
        }
        // Both checks compare folders on disk: through an alias or another
        // letter case, a string compare would let a folder be copied into
        // its own output, or Replace trash the source as a conflict.
        if (info.isDir() && !info.isSymLink() && fs::isInsideOnDisk(destination, source)) {
            errors->append(QStringLiteral("\"%1\" cannot be put inside itself.").arg(info.fileName()));
            continue;
        }

        QString target = QDir(destination).filePath(info.fileName());
        const bool sameFolder = fs::isSameDirectory(info.absolutePath(), destination);
        if (sameFolder && kind == Step::Move)
            continue;
        if (sameFolder) {
            target = fs::uniqueSibling(target);
        } else if (fs::exists(target)) {
            if (policy == Skip)
                continue;
            if (policy == Replace)
                plan.append({Step::Trash, target, {}});
            else
                target = fs::uniqueSibling(target);
        }
        plan.append({kind, source, target});
    }
    return plan;
}

void FileOperations::copy(const QStringList &sources, const QString &directory, int policy)
{
    QStringList errors;
    const QStringList items = fs::normalized(sources);
    const QList<Step> plan = planTransfer(Step::Copy, items, directory, policy, &errors);
    if (!errors.isEmpty())
        emit failed(errors.first());
    start(QStringLiteral("Copy"), QStringLiteral("%1 copied").arg(describe(items)), plan, Stack::Undo, true);
}

void FileOperations::move(const QStringList &sources, const QString &directory, int policy)
{
    QStringList errors;
    const QStringList items = fs::normalized(sources);
    const QList<Step> plan = planTransfer(Step::Move, items, directory, policy, &errors);
    if (!errors.isEmpty())
        emit failed(errors.first());
    start(QStringLiteral("Move"), QStringLiteral("%1 moved").arg(describe(items)), plan, Stack::Undo, true);
}

void FileOperations::trash(const QStringList &paths)
{
    QList<Step> plan;
    const QStringList items = fs::normalized(paths);
    for (const QString &path : items)
        plan.append({Step::Trash, path, {}});
    start(QStringLiteral("Move to Trash"), QStringLiteral("%1 moved to Trash").arg(describe(items)), plan,
          Stack::Undo, true);
}

void FileOperations::relocate(const QList<std::pair<QString, QString>> &moves, const QString &label,
                              const QString &message)
{
    QList<Step> plan;
    for (const auto &[from, to] : moves)
        plan.append({Step::Move, from, to});
    start(label, message, plan, Stack::Undo, true);
}

void FileOperations::undo()
{
    if (!canUndo())
        return;
    const Record record = m_undo.takeLast();
    start(record.label, QStringLiteral("Undid: %1").arg(record.label), inverse(record.done), Stack::Redo, false);
}

void FileOperations::redo()
{
    if (!canRedo())
        return;
    const Record record = m_redo.takeLast();
    start(record.label, QStringLiteral("Redid: %1").arg(record.label), inverse(record.done), Stack::Undo, false);
}

QList<FileOperations::Step> FileOperations::inverse(const QList<Step> &done)
{
    QList<Step> plan;
    for (auto it = done.crbegin(); it != done.crend(); ++it) {
        switch (it->kind) {
        case Step::Move:
            plan.append({Step::Move, it->to, it->from});
            break;
        case Step::Copy:
            plan.append({Step::Trash, it->to, {}});
            break;
        case Step::MakeDir:
            plan.append({Step::RemoveDir, {}, it->to});
            break;
        case Step::RemoveDir:
            plan.append({Step::MakeDir, {}, it->to});
            break;
        case Step::Trash:
            break; // never recorded: a trashed path is recorded as a Move
        }
    }
    return plan;
}

// Runs on a worker thread for long plans. Touches only m_trash and the
// atomic step counter.
FileOperations::Outcome FileOperations::execute(const QList<Step> &plan)
{
    Outcome outcome;
    const auto trash = [this, &outcome](const QString &path) {
        QString pathInTrash;
        if (!m_trash(path, &pathInTrash)) {
            outcome.errors.append(
                QStringLiteral("\"%1\" could not be moved to Trash.").arg(QFileInfo(path).fileName()));
            return false;
        }
        if (!pathInTrash.isEmpty()) {
            outcome.done.append({Step::Move, path, pathInTrash});
            outcome.trashed.append({Step::Move, path, pathInTrash});
        }
        return true;
    };

    for (const Step &step : plan) {
        QString error;
        switch (step.kind) {
        case Step::Move:
        case Step::Copy: {
            if (fs::exists(step.to)) {
                error = QStringLiteral("\"%1\" already exists.").arg(QFileInfo(step.to).fileName());
                break;
            }
            if (step.kind == Step::Copy) {
                if (fs::copyRecursively(step.from, step.to, &error))
                    outcome.done.append(step);
                break;
            }
            const fs::MoveResult moved = fs::movePath(step.from, step.to, &error);
            if (moved != fs::MoveResult::Failed)
                outcome.done.append(step); // the destination is complete either way
            if (moved == fs::MoveResult::OriginalLeft)
                setAsideRemnant(step.from, &outcome, &error);
            break;
        }
        case Step::MakeDir:
            if (QDir().mkdir(step.to))
                outcome.done.append(step);
            else
                error = QStringLiteral("\"%1\" could not be created.").arg(QFileInfo(step.to).fileName());
            break;
        case Step::RemoveDir:
            // An empty folder is simply removed; one that gained content goes to the Trash.
            if (QDir().rmdir(step.to))
                outcome.done.append(step);
            else
                trash(step.to);
            break;
        case Step::Trash:
            trash(step.from);
            break;
        }
        if (!error.isEmpty())
            outcome.errors.append(error);
        ++m_stepsDone;
    }
    return outcome;
}

// A move across volumes copied everything but could not remove all of the
// original. What is left goes to the Trash, so that Undo can move the item
// back to where it was; it is not recorded as a step of its own, since undoing
// that would put the remnant back in the way.
void FileOperations::setAsideRemnant(const QString &original, Outcome *outcome, QString *error) const
{
    const QString name = QFileInfo(original).fileName();
    QString pathInTrash;
    if (!m_trash(original, &pathInTrash))
        return; // `error` already says the original could not be fully removed
    if (!pathInTrash.isEmpty())
        outcome->trashed.append({Step::Move, original, pathInTrash});
    *error = QStringLiteral("\"%1\" was moved, but part of the original could not be removed; it is in the Trash.")
                 .arg(name);
}

void FileOperations::start(const QString &label, const QString &message, const QList<Step> &plan, Stack target,
                           bool clearRedo)
{
    if (plan.isEmpty())
        return;
    if (m_busy) {
        emit failed(QStringLiteral("Another file operation is still running."));
        return;
    }
    m_busy = true;
    m_status = label;
    m_stepsTotal = static_cast<int>(plan.size());
    m_stepsDone = 0;
    m_progressTimer.start();
    emit stateChanged();
    emit progressChanged();

    disconnect(&m_watcher, nullptr, this, nullptr);
    connect(&m_watcher, &QFutureWatcher<Outcome>::finished, this, [this, label, message, target, clearRedo] {
        complete(label, message, m_watcher.result(), target, clearRedo);
    });
    m_watcher.setFuture(QtConcurrent::run([this, plan] { return execute(plan); }));
}

void FileOperations::complete(const QString &label, const QString &message, const Outcome &outcome, Stack target,
                              bool clearRedo)
{
    m_progressTimer.stop();
    m_busy = false;
    m_status.clear();
    if (!outcome.done.isEmpty())
        (target == Stack::Undo ? m_undo : m_redo).append({label, outcome.done});
    if (clearRedo)
        m_redo.clear();
    emit progressChanged();
    emit stateChanged();
    if (!outcome.trashed.isEmpty()) {
        QStringList originals, pathsInTrash;
        for (const Step &step : outcome.trashed) {
            originals.append(step.from);
            pathsInTrash.append(step.to);
        }
        emit trashed(originals, pathsInTrash);
    }

    if (!outcome.errors.isEmpty()) {
        const qsizetype more = outcome.errors.size() - 1;
        emit failed(more > 0 ? QStringLiteral("%1 (and %2 more)").arg(outcome.errors.first()).arg(more)
                             : outcome.errors.first());
    } else if (!outcome.done.isEmpty()) {
        emit finished(message, clearRedo && canUndo());
    }
}

} // namespace core
