#include "OpenPanel.h"

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

namespace platform {

QString chooseFileOrFolder(const QString &message, const QString &prompt, const QStringList &extensions)
{
    @autoreleasepool {
        NSOpenPanel *panel = [NSOpenPanel openPanel];
        panel.canChooseFiles = YES;
        panel.canChooseDirectories = YES;
        panel.allowsMultipleSelection = NO;
        panel.canCreateDirectories = NO;
        panel.message = message.toNSString();
        panel.prompt = prompt.toNSString();
        NSMutableArray<UTType *> *types = [NSMutableArray arrayWithObject:UTTypeFolder];
        for (const QString &extension : extensions) {
            if (UTType *type = [UTType typeWithFilenameExtension:extension.toNSString()])
                [types addObject:type];
        }
        panel.allowedContentTypes = types;
        if ([panel runModal] != NSModalResponseOK || !panel.URL)
            return {};
        return QString::fromNSString(panel.URL.path);
    }
}

} // namespace platform
