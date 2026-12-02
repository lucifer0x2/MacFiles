#pragma once

#include <QObject>

#include <functional>

class QSettings;

// Whether the app has Full Disk Access, and the guide that helps the user turn
// it on. macOS has no way to ask for it: without it, Desktop, Documents,
// Downloads, other disks and the Trash are each asked for, or refused. The
// guide is offered when the app starts, until the user says not to; that
// choice is remembered when a QSettings is given.
class DiskAccess : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool fullDiskAccess READ hasFullDiskAccess NOTIFY fullDiskAccessChanged FINAL)
    Q_PROPERTY(bool guideAtStart READ guideAtStart WRITE setGuideAtStart NOTIFY guideAtStartChanged FINAL)

public:
    // Both replaceable, so tests neither depend on the Mac's grants nor open System Settings.
    using CheckFunction = std::function<bool()>;
    using OpenFunction = std::function<void()>;

    explicit DiskAccess(QSettings *settings = nullptr, QObject *parent = nullptr);

    void setCheckFunction(CheckFunction function);
    void setOpenFunction(OpenFunction function);

    // Taken as granted until check() first runs.
    bool hasFullDiskAccess() const { return m_granted; }
    bool guideAtStart() const { return m_guideAtStart; }
    void setGuideAtStart(bool show);

    Q_INVOKABLE void check();
    Q_INVOKABLE void openSettings(); // Privacy & Security ▸ Full Disk Access
    // True the first time it is called in a run while access is missing and
    // the guide is wanted; false from then on.
    Q_INVOKABLE bool takeStartupGuide();

signals:
    void fullDiskAccessChanged();
    void guideAtStartChanged();

private:
    QSettings *m_settings;
    CheckFunction m_check;
    OpenFunction m_open;
    bool m_granted = true;
    bool m_guideAtStart = true;
    bool m_guideOffered = false;
};
