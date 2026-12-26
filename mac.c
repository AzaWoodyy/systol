// What the toolkit does not offer on macOS: the light or dark setting, whether the window can be seen,
// how many images it keeps, fonts that travel inside the program, a pipe that any thread writes to
// when the window has something to do, and the pointer under the see-through windows of other apps.
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <dispatch/dispatch.h>
#include <fcntl.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdatomic.h>
#include <stdint.h>
#include <unistd.h>

extern id MTLCreateSystemDefaultDevice(void);
extern const CFStringRef MPMediaItemPropertyTitle, MPMediaItemPropertyArtist, MPMediaItemPropertyPlaybackDuration,
    MPNowPlayingInfoPropertyElapsedPlaybackTime, MPNowPlayingInfoPropertyPlaybackRate, MPMediaItemPropertyArtwork;
extern void *objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void *pool);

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

static const struct { const uint8_t *bytes; CFIndex len; } fonts[] = {
    {font_wordmark, sizeof font_wordmark}, {font_text, sizeof font_text}, {font_bold, sizeof font_bold}, {font_head, sizeof font_head},
};
enum { FONTS = sizeof fonts / sizeof *fonts };
static CFStringRef font_names[FONTS]; // NULL for one macOS refused
static dispatch_group_t fonts_added;

static void add_fonts(void *unused) {
    (void)unused;
    for (size_t i = 0; i < FONTS; i++) {
        CFDataRef data = CFDataCreateWithBytesNoCopy(NULL, fonts[i].bytes, fonts[i].len, kCFAllocatorNull);
        CGDataProviderRef from = data ? CGDataProviderCreateWithCFData(data) : NULL;
        CGFontRef font = from ? CGFontCreateWithDataProvider(from) : NULL;
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
        // Its replacement takes descriptors, and those made from memory cannot be registered.
        if (font && CTFontManagerRegisterGraphicsFont(font, NULL)) font_names[i] = CGFontCopyPostScriptName(font);
#pragma clang diagnostic pop
        if (font) CFRelease(font);
        if (from) CFRelease(from);
        if (data) CFRelease(data);
    }
}

// Before the first letter of a font, CoreText works out which languages the font can write.
static void warm_fonts(void *unused) {
    (void)unused;
    CGContextRef page = CGBitmapContextCreate(NULL, 16, 16, 8, 16, NULL, (CGBitmapInfo)kCGImageAlphaOnly);
    for (size_t i = 0; page && i < FONTS; i++) {
        CTFontRef font = font_names[i] ? CTFontCreateWithName(font_names[i], 13, NULL) : NULL;
        UniChar letter = 'A';
        CGGlyph glyph;
        if (font && CTFontGetGlyphsForCharacters(font, &letter, &glyph, 1)) CTFontDrawGlyphs(font, &glyph, &(CGPoint){2, 2}, 1, page);
        if (font) CFRelease(font);
    }
    if (page) CFRelease(page);
}

// The connection to the window server.
static void warm_display(void *unused) { (void)unused; (void)CGMainDisplayID(); }

// The graphics processor. The toolkit gets the same object, which lives as long as the app.
static void warm_metal(void *unused) { (void)unused; (void)MTLCreateSystemDefaultDevice(); }

// The first symbol opens the catalog that holds them all.
static void warm_symbols(void *unused) {
    (void)unused;
    id symbol = ((id (*)(Class, SEL, CFStringRef, id))objc_msgSend)(objc_getClass("NSImage"),
        sel_registerName("imageWithSystemSymbolName:accessibilityDescription:"), CFSTR("play.fill"), NULL);
    CGRect box = {{0, 0}, {28, 28}};
    if (symbol) ((id (*)(id, SEL, CGRect *, id, id))objc_msgSend)(symbol, sel_registerName("CGImageForProposedRect:context:hints:"), &box, NULL, NULL);
}

// Starts what the first picture needs and any thread may do, while the window's thread goes on.
void systol_warm_up(void) {
    dispatch_queue_t now = dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE, 0);
    fonts_added = dispatch_group_create();
    dispatch_group_async_f(fonts_added, now, NULL, add_fonts);
    dispatch_group_notify_f(fonts_added, now, NULL, warm_fonts);
    dispatch_async_f(now, NULL, warm_display);
    dispatch_async_f(now, NULL, warm_metal);
    dispatch_async_f(now, NULL, warm_symbols);
}

// Waits until the fonts are known by name to this process, and to it only. Returns how many macOS took.
int32_t systol_add_fonts(void) {
    dispatch_group_wait(fonts_added, DISPATCH_TIME_FOREVER);
    int32_t taken = 0;
    for (size_t i = 0; i < FONTS; i++) taken += font_names[i] != NULL;
    return taken;
}

static id shared_app(void) { return ((id (*)(Class, SEL))objc_msgSend)(objc_getClass("NSApplication"), sel_registerName("sharedApplication")); }

static int ends[2] = {-1, -1};
static atomic_int hidden;
static int whole;

int32_t systol_is_dark(void) {
    // Without this, a change made while the app runs would not show.
    CFPreferencesAppSynchronize(kCFPreferencesAnyApplication);
    CFPropertyListRef style = CFPreferencesCopyAppValue(CFSTR("AppleInterfaceStyle"), kCFPreferencesAnyApplication);
    if (!style) return 0;
    int32_t dark = CFGetTypeID(style) == CFStringGetTypeID() && CFEqual(style, CFSTR("Dark"));
    CFRelease(style);
    return dark;
}

int32_t systol_is_whole(void) { return whole; }

static id workspace(void) { return ((id (*)(Class, SEL))objc_msgSend)(objc_getClass("NSWorkspace"), sel_registerName("sharedWorkspace")); }

// "Reduce motion", in the Accessibility settings. The toolkit knows how to move less, but does not ask macOS.
int32_t systol_is_calm(void) {
    id space = workspace();
    return space && ((BOOL (*)(id, SEL))objc_msgSend)(space, sel_registerName("accessibilityDisplayShouldReduceMotion"));
}

int32_t systol_is_hidden(void) { return atomic_load(&hidden); }

// A full pipe already wakes the window, so a write that fails loses nothing.
void systol_ring(void) { (void)!write(ends[1], "", 1); }

void systol_woken(void) {
    char bytes[64];
    while (read(ends[0], bytes, sizeof bytes) > 0) {}
}

// Calls `use`, if any, with each layer in the view that shows what the toolkit draws. Returns whether there is one:
// menus and other windows that macOS adds have none.
static int each_surface(id view, void (*use)(id layer)) {
    int ours = 0;
    id layer = ((id (*)(id, SEL))objc_msgSend)(view, sel_registerName("layer"));
    if (layer && ((BOOL (*)(id, SEL, Class))objc_msgSend)(layer, sel_registerName("isKindOfClass:"), objc_getClass("CAMetalLayer"))) {
        if (use) use(layer);
        ours = 1;
    }
    CFArrayRef inside = (CFArrayRef)((id (*)(id, SEL))objc_msgSend)(view, sel_registerName("subviews"));
    for (CFIndex i = 0; inside && i < CFArrayGetCount(inside); i++) ours |= each_surface((id)CFArrayGetValueAtIndex(inside, i), use);
    return ours;
}

static id surface;
static void keep_surface(id layer) { surface = (id)CFRetain(layer); }

// The layer the toolkit draws the app's own window on, or NULL before there is one. Kept, since the bars still
// move while the window closes.
id systol_surface(void) {
    CFArrayRef windows = surface ? NULL : (CFArrayRef)((id (*)(id, SEL))objc_msgSend)(shared_app(), sel_registerName("windows"));
    for (CFIndex i = 0; windows && i < CFArrayGetCount(windows); i++)
        each_surface(((id (*)(id, SEL))objc_msgSend)((id)CFArrayGetValueAtIndex(windows, i), sel_registerName("contentView")), keep_surface);
    return surface;
}

// A new size makes the layer forget the images it is not showing, 13 MB each in a window of the first size.
// The old size comes back at once, so the next frame is drawn as usual, into a new image.
static void drop_spare_images(id layer) {
    CGSize size = ((CGSize (*)(id, SEL))objc_msgSend)(layer, sel_registerName("drawableSize"));
    void (*resize)(id, SEL, CGSize) = (void (*)(id, SEL, CGSize))objc_msgSend;
    resize(layer, sel_registerName("setDrawableSize:"), (CGSize){1, 1});
    resize(layer, sel_registerName("setDrawableSize:"), size);
}

// Notes whether anything of the app's own window can be seen. Returns whether `window` is that one.
static int look_at(const void *window) {
    if (!each_surface(((id (*)(const void *, SEL))objc_msgSend)(window, sel_registerName("contentView")), NULL)) return 0;
    const unsigned long visible = 1ul << 1; // NSWindowOcclusionStateVisible
    unsigned long state = ((unsigned long (*)(const void *, SEL))objc_msgSend)(window, sel_registerName("occlusionState"));
    atomic_store(&hidden, !(state & visible));
    return 1;
}

static void changed(CFNotificationCenterRef from, void *self, CFNotificationName name, const void *window, CFDictionaryRef info) {
    (void)from; (void)name; (void)info;
    if (self && !look_at(window)) return;
    systol_ring();
}

// macOS says when a window comes into sight or leaves it, but not that it opened behind the others.
static void opened(CFRunLoopTimerRef timer, void *info) {
    (void)timer; (void)info;
    CFArrayRef windows = (CFArrayRef)((id (*)(id, SEL))objc_msgSend)(shared_app(), sel_registerName("windows"));
    for (CFIndex i = 0; windows && i < CFArrayGetCount(windows); i++) look_at(CFArrayGetValueAtIndex(windows, i));
    if (atomic_load(&hidden)) systol_ring();
}

// The empty toolbar is there to make room for the window buttons. A window that fills the screen has
// none, and macOS would draw a grey strip over the app's own bar.
static void resized(CFNotificationCenterRef from, void *self, CFNotificationName name, const void *window, CFDictionaryRef info) {
    (void)from; (void)self; (void)info;
    whole = CFEqual(name, CFSTR("NSWindowWillEnterFullScreenNotification")) || CFEqual(name, CFSTR("BloodUiWindowDidFailToExitFullScreenNotification"));
    systol_ring();
    // On the way out macOS still forgets the change, so the bar comes back at the end.
    if (CFEqual(name, CFSTR("NSWindowWillExitFullScreenNotification"))) return;
    id bar = ((id (*)(const void *, SEL))objc_msgSend)(window, sel_registerName("toolbar"));
    if (bar) ((void (*)(id, SEL, BOOL))objc_msgSend)(bar, sel_registerName("setVisible:"), !whole);
}

// Like `from`, but of another type and in one of our windows.
static id pointer_event(id from, unsigned long type, CGPoint at, long window) {
    double when = ((double (*)(id, SEL))objc_msgSend)(from, sel_registerName("timestamp"));
    return ((id (*)(Class, SEL, unsigned long, CGPoint, unsigned long, double, long, id, long, long, float))objc_msgSend)(objc_getClass("NSEvent"),
        sel_registerName("mouseEventWithType:location:modifierFlags:timestamp:windowNumber:context:eventNumber:clickCount:pressure:"),
        type, at, 0, when, window, NULL, 0, 0, 0.0f);
}

static void post(id event, BOOL first) { ((void (*)(id, SEL, id, BOOL))objc_msgSend)(shared_app(), sel_registerName("postEvent:atStart:"), event, first); }

static long number_of(id window) { return ((long (*)(id, SEL))objc_msgSend)(window, sel_registerName("windowNumber")); }

// Another app can keep a see-through window over this one. Presses go through it, but macOS then sends
// pointer moves without a window, and nothing lights up under the pointer. Such a move goes to our
// window whenever a press there would.
static id through_glass(id event) {
    static int lent;
    if (((id (*)(id, SEL))objc_msgSend)(event, sel_registerName("window"))) return event;
    id window = ((id (*)(id, SEL))objc_msgSend)(shared_app(), sel_registerName("keyWindow"));
    if (!window) return event;
    CGPoint at = ((CGPoint (*)(id, SEL))objc_msgSend)(event, sel_registerName("locationInWindow"));
    long under = ((long (*)(Class, SEL, CGPoint, long))objc_msgSend)(objc_getClass("NSWindow"),
        sel_registerName("windowNumberAtPoint:belowWindowWithWindowNumber:"), at, 0);
    int ours = under == number_of(window);
    if (!ours && !lent) return event;
    lent = ours;
    CGPoint outside = {-1, -1};
    CGPoint inside = ours ? ((CGPoint (*)(id, SEL, CGPoint))objc_msgSend)(window, sel_registerName("convertPointFromScreen:"), at) : outside;
    post(pointer_event(event, 5, inside, number_of(window)), 1); // NSEventTypeMouseMoved
    return NULL;
}

static void rested(CFRunLoopTimerRef timer, void *info) {
    (void)timer; (void)info;
    CFArrayRef windows = (CFArrayRef)((id (*)(id, SEL))objc_msgSend)(shared_app(), sel_registerName("windows"));
    for (CFIndex i = 0; windows && i < CFArrayGetCount(windows); i++)
        each_surface(((id (*)(id, SEL))objc_msgSend)((id)CFArrayGetValueAtIndex(windows, i), sel_registerName("contentView")), drop_spare_images);
}

// Call it after each turn of the window. Two seconds after the last one the spare images go. While a song plays
// in sight the clock draws every second, and a new image each time would double that work: so one spare stays then.
// What moves draws on every tick of the screen and fills a third image: with two, a frame would wait until the
// screen gives one back, and miss its own tick. That third one goes with the first turn after the motion.
// After Cmd-H macOS holds on to its images all the same.
void systol_turned(void) {
    static CFRunLoopTimerRef rest;
    static CFAbsoluteTime last;
    static int quick;
    const int motion = 12; // turns, a tenth of a second at 120 Hz: a tick of the clock takes fewer
    CFAbsoluteTime now = CFAbsoluteTimeGetCurrent();
    if (now - last < 0.05) quick++;
    else { if (quick >= motion) rested(NULL, NULL); quick = 0; }
    last = now;
    const double never = 1e10;
    if (!rest) {
        rest = CFRunLoopTimerCreate(NULL, never, never, 0, 0, rested, NULL);
        CFRunLoopAddTimer(CFRunLoopGetMain(), rest, kCFRunLoopCommonModes);
        CFRunLoopTimerRef once = CFRunLoopTimerCreate(NULL, now + 1.0, 0, 0, 0, opened, NULL);
        CFRunLoopAddTimer(CFRunLoopGetMain(), once, kCFRunLoopCommonModes);
        CFRelease(once);
    }
    CFRunLoopTimerSetNextFireDate(rest, now + 2.0);
}

static int keys[2] = {-1, -1};

int64_t systol_pressed(void) {
    int64_t key;
    return read(keys[0], &key, sizeof key) == sizeof key ? key : 0;
}

static long press(int64_t key) {
    if (write(keys[1], &key, sizeof key) != sizeof key) return 200; // MPRemoteCommandHandlerStatusCommandFailed
    systol_ring();
    return 0;
}

// macOS may call on any thread, so a key travels through a pipe of its own.
static void listen_to_keys(void) {
    if (pipe(keys)) return;
    for (int i = 0; i < 2; i++) { fcntl(keys[i], F_SETFL, O_NONBLOCK); fcntl(keys[i], F_SETFD, FD_CLOEXEC); }
    const char *const names[] = {"playCommand", "pauseCommand", "togglePlayPauseCommand", "nextTrackCommand", "previousTrackCommand", "changePlaybackPositionCommand"};
    id center = ((id (*)(Class, SEL))objc_msgSend)(objc_getClass("MPRemoteCommandCenter"), sel_registerName("sharedCommandCenter"));
    for (size_t i = 0; center && i < sizeof names / sizeof *names; i++) {
        int64_t key = (int64_t)i + 1;
        id command = ((id (*)(id, SEL))objc_msgSend)(center, sel_registerName(names[i]));
        ((id (*)(id, SEL, long (^)(id)))objc_msgSend)(command, sel_registerName("addTargetWithHandler:"), ^long(id event) {
            if (key != 6) return press(key);
            // Above the three bits of the key goes the place in the song.
            double at = ((double (*)(id, SEL))objc_msgSend)(event, sel_registerName("positionTime"));
            return press((int64_t)(at > 0 ? at * 1000 : 0) << 3 | key);
        });
    }
}

static void put(CFMutableDictionaryRef into, CFStringRef name, CFTypeRef value) {
    if (!value) return;
    CFDictionarySetValue(into, name, value);
    CFRelease(value);
}

static CFStringRef text_of(const uint8_t *bytes, size_t len) { return CFStringCreateWithBytes(NULL, bytes, (CFIndex)len, kCFStringEncodingUTF8, 0); }

static CFNumberRef seconds(uint64_t ms) { return CFNumberCreate(NULL, kCFNumberDoubleType, &(double){(double)ms / 1000}); }

static id cover;

void systol_paint(const uint8_t *pixels, size_t len, uint32_t w, uint32_t h) {
    if (!w || !h || len < (size_t)w * h * 4) return;
    void *pool = objc_autoreleasePoolPush();
    CFDataRef data = CFDataCreate(NULL, pixels, (CFIndex)len);
    CGDataProviderRef from = CGDataProviderCreateWithCFData(data);
    CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef drawn = CGImageCreate(w, h, 8, 32, (size_t)w * 4, space, (CGBitmapInfo)kCGImageAlphaNoneSkipLast, from, NULL, 0, kCGRenderingIntentDefault);
    CGSize size = {w, h};
    id image = ((id (*)(id, SEL, CGImageRef, CGSize))objc_msgSend)(class_createInstance(objc_getClass("NSImage"), 0), sel_registerName("initWithCGImage:size:"), drawn, size);
    id made = ((id (*)(id, SEL, CGSize, id (^)(CGSize)))objc_msgSend)(class_createInstance(objc_getClass("MPMediaItemArtwork"), 0),
        sel_registerName("initWithBoundsSize:requestHandler:"), size, ^id(CGSize wanted) { (void)wanted; return image; });
    // macOS may ask for the picture later, on any thread. A block in C does not keep what it names, so the artwork does.
    static const char key;
    objc_setAssociatedObject(made, &key, image, OBJC_ASSOCIATION_RETAIN);
    CFRelease(image);
    if (cover) CFRelease(cover);
    cover = made;
    CGImageRelease(drawn);
    CGColorSpaceRelease(space);
    CGDataProviderRelease(from);
    CFRelease(data);
    objc_autoreleasePoolPop(pool);
}

// The sound comes from another program or another device, so macOS cannot find out by itself that music plays here.
// It sends the media keys to the app that last said so.
void systol_shows(const uint8_t *title, size_t title_len, const uint8_t *artists, size_t artists_len, uint64_t duration_ms, uint64_t at_ms, int32_t playing, int32_t face) {
    void *pool = objc_autoreleasePoolPush();
    if (keys[0] < 0) listen_to_keys();
    id center = ((id (*)(Class, SEL))objc_msgSend)(objc_getClass("MPNowPlayingInfoCenter"), sel_registerName("defaultCenter"));
    CFMutableDictionaryRef song = title_len ? CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks) : NULL;
    if (song) {
        put(song, MPMediaItemPropertyTitle, text_of(title, title_len));
        put(song, MPMediaItemPropertyArtist, text_of(artists, artists_len));
        put(song, MPMediaItemPropertyPlaybackDuration, seconds(duration_ms));
        put(song, MPNowPlayingInfoPropertyElapsedPlaybackTime, seconds(at_ms));
        put(song, MPNowPlayingInfoPropertyPlaybackRate, seconds(playing ? 1000 : 0));
        if (face && cover) CFDictionarySetValue(song, MPMediaItemPropertyArtwork, cover);
    }
    ((void (*)(id, SEL, CFDictionaryRef))objc_msgSend)(center, sel_registerName("setNowPlayingInfo:"), song);
    if (song) CFRelease(song);
    // MPNowPlayingPlaybackStatePlaying, Paused and Stopped
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(center, sel_registerName("setPlaybackState:"), !song ? 3 : playing ? 1 : 2);
    objc_autoreleasePoolPop(pool);
}

static BOOL no(id self, SEL name) { (void)self; (void)name; return 0; }

// The bar at the top holds tabs and a field. macOS would take every press on it to move the window,
// so the view refuses that, and the bar asks for the move where it is empty.
void systol_drag_window(int32_t twice) {
    id event = ((id (*)(id, SEL))objc_msgSend)(shared_app(), sel_registerName("currentEvent"));
    id window = ((id (*)(id, SEL))objc_msgSend)(shared_app(), sel_registerName("keyWindow"));
    if (!event || !window) return;
    if (twice) { ((void (*)(id, SEL, id))objc_msgSend)(window, sel_registerName("performZoom:"), NULL); return; }
    unsigned long type = ((unsigned long (*)(id, SEL))objc_msgSend)(event, sel_registerName("type"));
    if (type != 1 && type != 6) return; // NSEventTypeLeftMouseDown, NSEventTypeLeftMouseDragged
    ((void (*)(id, SEL, id))objc_msgSend)(window, sel_registerName("performWindowDragWithEvent:"), event);
    // The release goes to macOS, and the toolkit would wait for it.
    post(pointer_event(event, 2, ((CGPoint (*)(id, SEL))objc_msgSend)(event, sel_registerName("locationInWindow")), number_of(window)), 0); // NSEventTypeLeftMouseUp
}

// Returns the end of the pipe to watch, or -1.
int32_t systol_watch(void) {
    if (pipe(ends)) return -1;
    for (int i = 0; i < 2; i++) { fcntl(ends[i], F_SETFL, O_NONBLOCK); fcntl(ends[i], F_SETFD, FD_CLOEXEC); }
    CFNotificationCenterAddObserver(CFNotificationCenterGetLocalCenter(), &hidden, changed,
        CFSTR("NSWindowDidChangeOcclusionStateNotification"), NULL, CFNotificationSuspensionBehaviorDeliverImmediately);
    const CFStringRef turns[] = {
        CFSTR("NSWindowWillEnterFullScreenNotification"), CFSTR("NSWindowWillExitFullScreenNotification"), CFSTR("NSWindowDidExitFullScreenNotification"),
        CFSTR("BloodUiWindowDidFailToEnterFullScreenNotification"), CFSTR("BloodUiWindowDidFailToExitFullScreenNotification"),
    };
    for (size_t i = 0; i < sizeof turns / sizeof *turns; i++) CFNotificationCenterAddObserver(CFNotificationCenterGetLocalCenter(), &whole, resized,
        turns[i], NULL, CFNotificationSuspensionBehaviorDeliverImmediately);
    CFNotificationCenterAddObserver(CFNotificationCenterGetDistributedCenter(), NULL, changed,
        CFSTR("AppleInterfaceThemeChangedNotification"), NULL, CFNotificationSuspensionBehaviorDeliverImmediately);
    id center = workspace() ? ((id (*)(id, SEL))objc_msgSend)(workspace(), sel_registerName("notificationCenter")) : NULL;
    if (center) ((id (*)(id, SEL, CFStringRef, id, id, void (^)(id)))objc_msgSend)(center, sel_registerName("addObserverForName:object:queue:usingBlock:"),
        CFSTR("NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification"), NULL, NULL, ^(id note) { (void)note; systol_ring(); });
    ((id (*)(Class, SEL, unsigned long long, id (^)(id)))objc_msgSend)(objc_getClass("NSEvent"),
        sel_registerName("addLocalMonitorForEventsMatchingMask:handler:"), 1ull << 5, ^id(id event) { return through_glass(event); });
    class_addMethod(objc_getClass("UiMetalView"), sel_registerName("mouseDownCanMoveWindow"), (IMP)no, "c@:");
    return ends[0];
}
