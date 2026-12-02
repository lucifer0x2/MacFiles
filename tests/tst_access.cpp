// DiskAccess: when the Full Disk Access guide is offered and what is remembered.
// The check and System Settings are fakes; the settings file is temporary.
#include "DiskAccess.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class AccessTest : public QObject
{
    Q_OBJECT

private slots:
    void grantedUntilChecked()
    {
        DiskAccess access;
        int checks = 0;
        access.setCheckFunction([&checks] { ++checks; return false; });
        QVERIFY(access.hasFullDiskAccess());
        QCOMPARE(checks, 0);
        QSignalSpy changed(&access, &DiskAccess::fullDiskAccessChanged);
        access.check();
        QCOMPARE(checks, 1);
        QVERIFY(!access.hasFullDiskAccess());
        QCOMPARE(changed.count(), 1);
        access.check(); // the same answer: no signal
        QCOMPARE(changed.count(), 1);
    }

    void guideOfferedOnceAndOnlyWithoutAccess()
    {
        bool granted = true;
        DiskAccess access;
        access.setCheckFunction([&granted] { return granted; });
        access.check();
        QVERIFY(!access.takeStartupGuide()); // nothing to guide to

        granted = false;
        access.check();
        QVERIFY(access.takeStartupGuide());
        QVERIFY(!access.takeStartupGuide()); // once a run
    }

    void dontShowAgainIsRemembered()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QSettings settings(dir.filePath("settings.ini"), QSettings::IniFormat);
        {
            DiskAccess access(&settings);
            QVERIFY(access.guideAtStart());
            QSignalSpy changed(&access, &DiskAccess::guideAtStartChanged);
            access.setGuideAtStart(false);
            QCOMPARE(changed.count(), 1);
        }
        settings.sync();

        QSettings reread(dir.filePath("settings.ini"), QSettings::IniFormat);
        DiskAccess access(&reread);
        access.setCheckFunction([] { return false; });
        access.check();
        QVERIFY(!access.guideAtStart());
        QVERIFY(!access.takeStartupGuide());
        access.setGuideAtStart(true);
        QVERIFY(access.takeStartupGuide());
    }

    void opensSettingsThroughTheGivenFunction()
    {
        DiskAccess access;
        int opened = 0;
        access.setOpenFunction([&opened] { ++opened; });
        access.openSettings();
        QCOMPARE(opened, 1);
    }
};

QTEST_GUILESS_MAIN(AccessTest)
#include "tst_access.moc"
