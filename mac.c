// What the toolkit does not offer on macOS: the light or dark setting, whether the window can be seen,
// how many images it keeps, fonts that travel inside the program, and a pipe that any thread writes to
// when the window has something to do.
#include <CoreFoundation/CoreFoundation.h>
#include <CoreText/CoreText.h>
#include <fcntl.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdatomic.h>
#include <stdint.h>
#include <unistd.h>

static const uint8_t font_wordmark[] = {
#embed "fonts/anton.woff2"
};
// Its line gap is folded into the ascent and descent. The toolkit counts a gap once and CoreText twice,
// which loses the last line of a paragraph.
static const uint8_t font_text[] = {
#embed "fonts/openmono-kinky-400-no-gap.woff2"
};
static const uint8_t font_bold[] = {
#embed "fonts/openmono-brand-700.woff2"
};
static const uint8_t font_head[] = {
#embed "fonts/openmono-cond-500.woff2"
};

// Makes the fonts known by name to this process only. Returns how many macOS took.
int32_t systol_add_fonts(void) {
    const struct { const uint8_t *bytes; CFIndex len; } fonts[] = {
        {font_wordmark, sizeof font_wordmark}, {font_text, sizeof font_text},
        {font_bold, sizeof font_bold}, {font_head, sizeof font_head},
    };
    int32_t taken = 0;
    for (size_t i = 0; i < sizeof fonts / sizeof *fonts; i++) {
        CFDataRef data = CFDataCreateWithBytesNoCopy(NULL, fonts[i].bytes, fonts[i].len, kCFAllocatorNull);
        CGDataProviderRef from = data ? CGDataProviderCreateWithCFData(data) : NULL;
        CGFontRef font = from ? CGFontCreateWithDataProvider(from) : NULL;
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
        // Its replacement takes descriptors, and those made from memory cannot be registered.
        if (font && CTFontManagerRegisterGraphicsFont(font, NULL)) taken++;
#pragma clang diagnostic pop
        if (font) CFRelease(font);
        if (from) CFRelease(from);
        if (data) CFRelease(data);
    }
    return taken;
}

static int ends[2] = {-1, -1};
static atomic_int hidden;

int32_t systol_is_dark(void) {
    // Without this, a change made while the app runs would not show.
    CFPreferencesAppSynchronize(kCFPreferencesAnyApplication);
    CFPropertyListRef style = CFPreferencesCopyAppValue(CFSTR("AppleInterfaceStyle"), kCFPreferencesAnyApplication);
    if (!style) return 0;
    int32_t dark = CFGetTypeID(style) == CFStringGetTypeID() && CFEqual(style, CFSTR("Dark"));
    CFRelease(style);
    return dark;
}

int32_t systol_is_hidden(void) { return atomic_load(&hidden); }

// A full pipe already wakes the window, so a write that fails loses nothing.
void systol_ring(void) { (void)!write(ends[1], "", 1); }

void systol_woken(void) {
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
    systol_ring();
}

// Returns the end of the pipe to watch, or -1.
int32_t systol_watch(void) {
    if (pipe(ends)) return -1;
    for (int i = 0; i < 2; i++) { fcntl(ends[i], F_SETFL, O_NONBLOCK); fcntl(ends[i], F_SETFD, FD_CLOEXEC); }
    CFNotificationCenterAddObserver(CFNotificationCenterGetLocalCenter(), &hidden, changed,
        CFSTR("NSWindowDidChangeOcclusionStateNotification"), NULL, CFNotificationSuspensionBehaviorDeliverImmediately);
    CFNotificationCenterAddObserver(CFNotificationCenterGetDistributedCenter(), NULL, changed,
        CFSTR("AppleInterfaceThemeChangedNotification"), NULL, CFNotificationSuspensionBehaviorDeliverImmediately);
    return ends[0];
}
