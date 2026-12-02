#pragma once

#include <QFutureWatcher>
#include <QList>
#include <QObject>
#include <QStringList>
#include <QTimer>

#include <atomic>
#include <functional>
#include <utility>

namespace core {

// File operations with undo and redo.
//
// Every operation is a plan of primitive steps. Running a plan yields the
// list of steps that actually happened; undo runs the inverse of that list,
// which in turn yields the list redo inverts. Nothing is ever deleted: what
// an operation removes or replaces goes to the Trash, so every step has an
// inverse. The one removal is a move across volumes, which removes the
// original only after its copy at the destination is complete.
class FileOperations : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ isBusy NOTIFY stateChanged FINAL)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged FINAL)
    Q_PROPERTY(QString status READ status NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString undoLabel READ undoLabel NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString redoLabel READ redoLabel NOTIFY stateChanged FINAL)

public:
    enum ConflictPolicy { Skip = 0, Replace = 1, KeepBoth = 2 };
    Q_ENUM(ConflictPolicy)

    // Moves a path to the Trash and reports where it went. Replaceable so
    // tests do not touch the real Trash.
    using TrashFunction = std::function<bool(const QString &path, QString *pathInTrash)>;

    explicit FileOperations(QObject *parent = nullptr);
    ~FileOperations() override;

    void setTrashFunction(TrashFunction function);

    bool isBusy() const { return m_busy; }
    double progress() const;
    QString status() const { return m_status; }
    bool canUndo() const { return !m_busy && !m_undo.isEmpty(); }
    bool canRedo() const { return !m_busy && !m_redo.isEmpty(); }
    QString undoLabel() const { return m_undo.isEmpty() ? QString() : m_undo.last().label; }
    QString redoLabel() const { return m_redo.isEmpty() ? QString() : m_redo.last().label; }

    // Empty when `name` can be used as a file name, otherwise the reason.
    Q_INVOKABLE QString validateName(const QString &name) const;

    // Both return an empty string on success, otherwise the reason.
    Q_INVOKABLE QString createFolder(const QString &directory, const QString &name);
    Q_INVOKABLE QString rename(const QString &path, const QString &newName);

    // Names in `directory` that copying or moving `sources` there would hit.
    Q_INVOKABLE QStringList conflicts(const QStringList &sources, const QString &directory) const;

    Q_INVOKABLE void copy(const QStringList &sources, const QString &directory, int policy);
    Q_INVOKABLE void move(const QStringList &sources, const QString &directory, int policy);
    Q_INVOKABLE void trash(const QStringList &paths);
    // Moves each `from` to exactly `to`, e.g. out of the Trash to where an
    // item came from. Undoable like any move.
    void relocate(const QList<std::pair<QString, QString>> &moves, const QString &label, const QString &message);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

signals:
    void stateChanged();
    void progressChanged();
    // `message` says what was done; `undoable` says whether Undo can revert it.
    void finished(const QString &message, bool undoable);
    void failed(const QString &message);
    // Items went to the Trash: where each was, and where it is now.
    void trashed(const QStringList &originals, const QStringList &pathsInTrash);

private:
    struct Step {
        enum Kind { Move, Copy, MakeDir, RemoveDir, Trash };
        Kind kind;
        QString from;
        QString to;
    };
    struct Record {
        QString label;
        QList<Step> done;
    };
    struct Outcome {
        QList<Step> done;
        QList<Step> trashed; // from: where it was, to: where it is in the Trash
        QStringList errors;
    };
    enum class Stack { Undo, Redo };

    QList<Step> planTransfer(Step::Kind kind, const QStringList &sources, const QString &directory,
                             int policy, QStringList *errors) const;
    static QList<Step> inverse(const QList<Step> &done);
    Outcome execute(const QList<Step> &plan);
    void setAsideRemnant(const QString &original, Outcome *outcome, QString *error) const;
    void start(const QString &label, const QString &message, const QList<Step> &plan, Stack target,
               bool clearRedo);
    void complete(const QString &label, const QString &message, const Outcome &outcome, Stack target,
                  bool clearRedo);

    TrashFunction m_trash;
    QList<Record> m_undo;
    QList<Record> m_redo;
    QFutureWatcher<Outcome> m_watcher;
    QTimer m_progressTimer;
    std::atomic<int> m_stepsDone{0};
    int m_stepsTotal = 0;
    bool m_busy = false;
    QString m_status;
};

} // namespace core
