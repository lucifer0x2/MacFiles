#include "ThemeLoader.h"

#include "ThemeColor.h"
#include "ThemeTokens.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

namespace theme {

namespace {

constexpr qint64 kMaxFileSize = 256 * 1024;
constexpr int kMaxNameLength = 64;

void readColors(const QJsonObject &object, const QString &label, ThemeData *theme, QStringList *problems)
{
    const QStringList &known = colorTokens();
    for (auto it = object.begin(); it != object.end(); ++it) {
        if (!known.contains(it.key())) {
            problems->append(QStringLiteral("%1: unknown color \"%2\" ignored").arg(label, it.key()));
            continue;
        }
        const std::optional<QColor> color = it.value().isString() ? parseColor(it.value().toString())
                                                                  : std::nullopt;
        if (!color) {
            problems->append(
                QStringLiteral("%1: color \"%2\" is not a valid color, default used").arg(label, it.key()));
            continue;
        }
        theme->colors.insert(it.key(), *color);
    }
}

void readMetrics(const QJsonObject &object, const QString &label, ThemeData *theme, QStringList *problems)
{
    QStringList seen;
    for (const NumberToken &token : numberTokens()) {
        seen.append(token.name);
        if (!object.contains(token.name))
            continue;
        const QJsonValue value = object.value(token.name);
        if (!value.isDouble() || value.toDouble() < token.min || value.toDouble() > token.max) {
            problems->append(QStringLiteral("%1: metric \"%2\" must be a number from %3 to %4, default used")
                                 .arg(label, token.name)
                                 .arg(token.min)
                                 .arg(token.max));
            continue;
        }
        theme->metrics.insert(token.name, value.toDouble());
    }
    for (auto it = object.begin(); it != object.end(); ++it) {
        if (!seen.contains(it.key()))
            problems->append(QStringLiteral("%1: unknown metric \"%2\" ignored").arg(label, it.key()));
    }
}

// "iconTheme" arrived with format 2; a version 1 file keeps its old meaning.
void readIconTheme(const QJsonObject &root, int version, const QString &label, ThemeData *theme, QStringList *problems)
{
    const QJsonValue value = root.value(QStringLiteral("iconTheme"));
    if (value.isUndefined())
        return;
    if (version < 2) {
        problems->append(QStringLiteral("%1: \"iconTheme\" needs \"formatVersion\": 2, ignored").arg(label));
        return;
    }
    const QString name = value.toString().trimmed();
    if (!value.isString() || name.isEmpty() || name.size() > kMaxNameLength || name.contains(QLatin1Char('/'))) {
        problems->append(QStringLiteral("%1: \"iconTheme\" must be the name of an icon theme, ignored").arg(label));
        return;
    }
    theme->iconTheme = name;
}

} // namespace

QByteArray themeJson(const ThemeData &theme)
{
    QJsonObject colors;
    for (auto it = theme.colors.begin(); it != theme.colors.end(); ++it)
        colors.insert(it.key(), formatColor(it.value()));
    QJsonObject metrics;
    for (auto it = theme.metrics.begin(); it != theme.metrics.end(); ++it)
        metrics.insert(it.key(), it.value());

    QJsonObject root{
        {QStringLiteral("formatVersion"), kFormatVersion},
        {QStringLiteral("name"), theme.name},
        {QStringLiteral("appearance"), theme.dark ? QStringLiteral("dark") : QStringLiteral("light")},
    };
    if (!theme.author.isEmpty())
        root.insert(QStringLiteral("author"), theme.author);
    if (!theme.iconTheme.isEmpty())
        root.insert(QStringLiteral("iconTheme"), theme.iconTheme);
    if (!colors.isEmpty())
        root.insert(QStringLiteral("colors"), colors);
    if (!metrics.isEmpty())
        root.insert(QStringLiteral("metrics"), metrics);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

ParseResult parseTheme(const QByteArray &json, const QString &label)
{
    ParseResult result;
    const auto reject = [&result, &label](const QString &reason) {
        result.problems.append(QStringLiteral("%1: %2, theme skipped").arg(label, reason));
        return result;
    };

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError)
        return reject(QStringLiteral("invalid JSON (%1)").arg(error.errorString()));
    if (!document.isObject())
        return reject(QStringLiteral("top level must be an object"));

    const QJsonObject root = document.object();
    const int version = root.value(QStringLiteral("formatVersion")).toInt(-1);
    if (version < kOldestFormatVersion || version > kFormatVersion)
        return reject(QStringLiteral("\"formatVersion\" must be %1 to %2").arg(kOldestFormatVersion).arg(kFormatVersion));

    ThemeData theme;
    theme.name = root.value(QStringLiteral("name")).toString().trimmed();
    if (theme.name.isEmpty() || theme.name.size() > kMaxNameLength)
        return reject(QStringLiteral("\"name\" must have 1 to %1 characters").arg(kMaxNameLength));

    const QString appearance = root.value(QStringLiteral("appearance")).toString();
    if (appearance != QLatin1String("light") && appearance != QLatin1String("dark"))
        return reject(QStringLiteral("\"appearance\" must be \"light\" or \"dark\""));
    theme.dark = appearance == QLatin1String("dark");
    theme.author = root.value(QStringLiteral("author")).toString().trimmed();
    readIconTheme(root, version, label, &theme, &result.problems);

    readColors(root.value(QStringLiteral("colors")).toObject(), label, &theme, &result.problems);
    readMetrics(root.value(QStringLiteral("metrics")).toObject(), label, &theme, &result.problems);
    result.theme = theme;
    return result;
}

QList<ThemeData> loadDirectory(const QString &directory, bool user, QStringList *problems)
{
    QList<ThemeData> themes;
    const QDir dir(directory);
    if (!dir.exists())
        return themes;

    const QFileInfoList files = dir.entryInfoList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
    for (const QFileInfo &info : files) {
        QFile file(info.absoluteFilePath());
        if (info.size() > kMaxFileSize) {
            problems->append(QStringLiteral("%1: larger than 256 KB, theme skipped").arg(info.fileName()));
            continue;
        }
        if (!file.open(QIODevice::ReadOnly)) {
            problems->append(QStringLiteral("%1: cannot be read, theme skipped").arg(info.fileName()));
            continue;
        }
        ParseResult parsed = parseTheme(file.readAll(), info.fileName());
        problems->append(parsed.problems);
        if (!parsed.theme)
            continue;
        parsed.theme->user = user;
        parsed.theme->filePath = info.absoluteFilePath();
        themes.append(*parsed.theme);
    }
    return themes;
}

} // namespace theme
