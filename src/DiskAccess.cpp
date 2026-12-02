#include "DiskAccess.h"

#include "platform/macos/FullDiskAccess.h"

#include <QSettings>

namespace {
const QString kGuideKey = QStringLiteral("access/fullDiskAccessGuideAtStart");
}

DiskAccess::DiskAccess(QSettings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_check(platform::hasFullDiskAccess)
    , m_open(platform::openFullDiskAccessSettings)
{
    if (m_settings)
        m_guideAtStart = m_settings->value(kGuideKey, true).toBool();
}

void DiskAccess::setCheckFunction(CheckFunction function)
{
    m_check = std::move(function);
}

void DiskAccess::setOpenFunction(OpenFunction function)
{
    m_open = std::move(function);
}

void DiskAccess::setGuideAtStart(bool show)
{
    if (show == m_guideAtStart)
        return;
    m_guideAtStart = show;
    if (m_settings)
        m_settings->setValue(kGuideKey, show);
    emit guideAtStartChanged();
}

void DiskAccess::check()
{
    const bool granted = !m_check || m_check();
    if (granted == m_granted)
        return;
    m_granted = granted;
    emit fullDiskAccessChanged();
}

void DiskAccess::openSettings()
{
    if (m_open)
        m_open();
}

bool DiskAccess::takeStartupGuide()
{
    if (m_guideOffered || m_granted || !m_guideAtStart)
        return false;
    m_guideOffered = true;
    return true;
}
