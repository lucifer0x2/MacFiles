#pragma once

#include <QObject>
#include <QSize>
#include <QStringList>

#include <atomic>
#include <functional>
#include <memory>

namespace core {

// What a Properties window says about one item or about several: name, kind,
// size, where it is, dates and access. The content of folders is counted in
// the background; `busy` is true until that is done.
class ItemProperties : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList paths READ paths WRITE setPaths NOTIFY changed FINAL)
    Q_PROPERTY(QString title READ title NOTIFY changed FINAL)       // the name, or "3 items"
    Q_PROPERTY(QString iconName READ iconName NOTIFY changed FINAL) // empty for several items
    Q_PROPERTY(QString thumbnail READ thumbnail NOTIFY changed FINAL) // as FolderModel's role; empty when there is none
    Q_PROPERTY(QString kind READ kind NOTIFY changed FINAL)
    Q_PROPERTY(QString size READ size NOTIFY changed FINAL)
    Q_PROPERTY(QString contents READ contents NOTIFY changed FINAL) // of folders: "12 items"; else empty, also for a package
    Q_PROPERTY(QString location READ location NOTIFY changed FINAL) // the folder it is in
    Q_PROPERTY(QString modified READ modified NOTIFY changed FINAL)
    Q_PROPERTY(QString created READ created NOTIFY changed FINAL)
    Q_PROPERTY(QString accessed READ accessed NOTIFY changed FINAL)
    Q_PROPERTY(QString access READ access NOTIFY changed FINAL) // what the user may do with it
    Q_PROPERTY(QString imageWidth READ imageWidth NOTIFY changed FINAL) // of one image: "3840 pixels"; else empty
    Q_PROPERTY(QString imageHeight READ imageHeight NOTIFY changed FINAL)
    Q_PROPERTY(bool busy READ isBusy NOTIFY changed FINAL)

public:
    explicit ItemProperties(QObject *parent = nullptr);
    ~ItemProperties() override;

    QStringList paths() const { return m_paths; }
    void setPaths(const QStringList &paths);

    QString title() const { return m_title; }
    QString iconName() const { return m_iconName; }
    QString thumbnail() const { return m_thumbnail; }
    QString kind() const { return m_kind; }
    QString size() const;
    QString contents() const;
    QString location() const { return m_location; }
    QString modified() const { return m_modified; }
    QString created() const { return m_created; }
    QString accessed() const { return m_accessed; }
    QString access() const { return m_access; }
    QString imageWidth() const;
    QString imageHeight() const;
    bool isBusy() const { return m_busy; }

    // Stops a running count and leaves every field as it is, "Calculating…"
    // and `busy` included, so a closing window does not blank out while it
    // fades. Setting `paths` starts over.
    Q_INVOKABLE void cancel();

    // Reads the pixel size of an image file. The app sets the platform's,
    // which reads only the file's header; without one, images show no size.
    using ImageSizeFunction = std::function<QSize(const QString &path)>;
    static void setImageSizeFunction(ImageSizeFunction function);

signals:
    void changed();

private:
    void count(const QStringList &folders, const QStringList &packages);

    QStringList m_paths;
    QString m_title, m_iconName, m_thumbnail, m_kind, m_location, m_modified, m_created, m_accessed, m_access;
    qint64 m_bytes = 0;  // of the files named directly, plus what was counted in folders
    qint64 m_inside = 0; // items found inside folders
    QSize m_imageSize; // of one image file; invalid otherwise
    bool m_hasFolders = false; // folders other than packages are selected: Contents counts their items
    bool m_package = false; // one item, an application or alike: its content is not counted as items
    bool m_busy = false;
    // The running count watches its own flag; a newer request raises it.
    std::shared_ptr<std::atomic<bool>> m_cancel;
};

} // namespace core
