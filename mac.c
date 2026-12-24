// What the toolkit does not offer on macOS: the light or dark setting, whether the window can be seen,
// how many images it keeps, and a pipe that any thread writes to when the window has something to do.
#include <CoreFoundation/CoreFoundation.h>
#include <fcntl.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdatomic.h>
#include <stdint.h>
#include <unistd.h>

static int ends[2] = {-1, -1};
static atomic_int hidden;

int32_t sillon_is_dark(void) {
    // Without this, a change made while the app runs would not show.
    CFPreferencesAppSynchronize(kCFPreferencesAnyApplication);
    CFPropertyListRef style = CFPreferencesCopyAppValue(CFSTR("AppleInterfaceStyle"), kCFPreferencesAnyApplication);
    if (!style) return 0;
    int32_t dark = CFGetTypeID(style) == CFStringGetTypeID() && CFEqual(style, CFSTR("Dark"));
    CFRelease(style);
    return dark;
}

int32_t sillon_is_hidden(void) { return atomic_load(&hidden); }

// A full pipe already wakes the window, so a write that fails loses nothing.
void sillon_ring(void) { (void)!write(ends[1], "", 1); }

void sillon_woken(void) {
    char bytes[64];
    while (read(ends[0], bytes, sizeof bytes) > 0) {}
}

// Two window-sized images instead of the toolkit's three. The third only helps a window that draws without pause.
// Returns whether the view holds such images: menus and other windows that macOS adds do not.
static int keep_two_images(id view) {
    int ours = 0;
    id layer = ((id (*)(id, SEL))objc_msgSend)(view, sel_registerName("layer"));
    if (layer && ((BOOL (*)(id, SEL, Class))objc_msgSend)(layer, sel_registerName("isKindOfClass:"), objc_getClass("CAMetalLayer"))) {
        ((void (*)(id, SEL, unsigned long))objc_msgSend)(layer, sel_registerName("setMaximumDrawableCount:"), 2);
        ours = 1;
    }
    CFArrayRef inside = (CFArrayRef)((id (*)(id, SEL))objc_msgSend)(view, sel_registerName("subviews"));
    for (CFIndex i = 0; inside && i < CFArrayGetCount(inside); i++) ours |= keep_two_images((id)CFArrayGetValueAtIndex(inside, i));
    return ours;
}

static void changed(CFNotificationCenterRef from, void *self, CFNotificationName name, const void *window, CFDictionaryRef info) {
    (void)from; (void)name; (void)info;
    if (self) {
        if (!keep_two_images(((id (*)(const void *, SEL))objc_msgSend)(window, sel_registerName("contentView")))) return;
        const unsigned long visible = 1ul << 1; // NSWindowOcclusionStateVisible
        unsigned long state = ((unsigned long (*)(const void *, SEL))objc_msgSend)(window, sel_registerName("occlusionState"));
        atomic_store(&hidden, !(state & visible));
    }
    sillon_ring();
}

// Returns the end of the pipe to watch, or -1.
int32_t sillon_watch(void) {
    if (pipe(ends)) return -1;
    for (int i = 0; i < 2; i++) { fcntl(ends[i], F_SETFL, O_NONBLOCK); fcntl(ends[i], F_SETFD, FD_CLOEXEC); }
    CFNotificationCenterAddObserver(CFNotificationCenterGetLocalCenter(), &hidden, changed,
        CFSTR("NSWindowDidChangeOcclusionStateNotification"), NULL, CFNotificationSuspensionBehaviorDeliverImmediately);
    CFNotificationCenterAddObserver(CFNotificationCenterGetDistributedCenter(), NULL, changed,
        CFSTR("AppleInterfaceThemeChangedNotification"), NULL, CFNotificationSuspensionBehaviorDeliverImmediately);
    return ends[0];
}
