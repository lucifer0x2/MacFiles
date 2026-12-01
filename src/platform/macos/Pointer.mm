#include "Pointer.h"

#import <AppKit/AppKit.h>

namespace platform {

bool isPrimaryButtonDown()
{
    return (NSEvent.pressedMouseButtons & 1) != 0;
}

} // namespace platform
