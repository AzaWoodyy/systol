// The bars beside the song that plays. They only look like music: the sound is made in another program, and macOS
// would show its recording dot for as long as Systol listened to it. Spotify tells new apps no tempo either.
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdint.h>
#include <stdlib.h>

extern id systol_surface(void); // in mac.c

enum { BANDS = 4 };

static id make(const char *kind) { return ((id (*)(Class, SEL))objc_msgSend)(objc_getClass(kind), sel_registerName("new")); }
static void set_frame(id layer, CGFloat x, CGFloat y, CGFloat w, CGFloat h) {
    ((void (*)(id, SEL, CGRect))objc_msgSend)(layer, sel_registerName("setFrame:"), (CGRect){{x, y}, {w, h}});
}
static void add(id layer, id inside) { ((void (*)(id, SEL, id))objc_msgSend)(layer, sel_registerName("addSublayer:"), inside); }
static void at_once(void) {
    ((void (*)(Class, SEL, BOOL))objc_msgSend)(objc_getClass("CATransaction"), sel_registerName("setDisableActions:"), 1);
}

static const double SIDE = 14, RATE = 20;
static id box, bar[BANDS];
static int flipped, mode;
static CGPoint spot;
static CFAbsoluteTime told;

static void place(void) {
    const CGRect all = ((CGRect (*)(id, SEL))objc_msgSend)(systol_surface(), sel_registerName("bounds"));
    at_once();
    set_frame(box, spot.x, flipped ? spot.y : all.size.height - spot.y - SIDE, SIDE, SIDE);
}

static void move(CFRunLoopTimerRef timer, void *unused) {
    (void)unused;
    // The list has come to rest, see below.
    if (CFAbsoluteTimeGetCurrent() - told > 0.03) place();
    if (mode == 1 && timer) CFRunLoopTimerSetNextFireDate(timer, 1e10);
    // A hit lifts a bar in two steps, and then it sinks. The low sounds, on the left, hit harder and less often. No
    // hit keeps time: an even beat beside a song of another tempo looks wrong at once.
    static const double often[BANDS] = {0.13, 0.17, 0.22, 0.28}, hard[BANDS] = {1, 0.9, 0.8, 0.7};
    static double level[BANDS], goal[BANDS];
    at_once();
    for (int b = 0; b < BANDS; b++) {
        const double hit = hard[b] * (0.55 + 0.45 * arc4random_uniform(1000) / 1000);
        if (arc4random_uniform(1000) < often[b] * 1000 && hit > goal[b]) goal[b] = hit;
        level[b] = goal[b] > level[b] ? (level[b] + 2 * goal[b]) / 3 : level[b] * 0.86;
        if (level[b] > goal[b] * 0.85) goal[b] = 0;
        const double up = mode == 1 ? 0.35 + 0.2 * (b % 3) : level[b];
        const double tall = 3 + 10 * up;
        set_frame(bar[b], b * 4, flipped ? SIDE - 1 - tall : 1, 2, tall);
    }
}

// Layers of macOS over the window's own picture: drawing that whole picture again for four small bars would
// take three times the processor of all the rest.
void systol_bars(int32_t how, float x, float y, uint32_t rgb) {
    static CFRunLoopTimerRef beat;
    static uint32_t ink;
    if (!how) {
        if (!mode) return;
        mode = 0;
        CFRunLoopTimerSetNextFireDate(beat, 1e10);
        at_once();
        ((void (*)(id, SEL, BOOL))objc_msgSend)(box, sel_registerName("setHidden:"), 1);
        return;
    }
    id under = systol_surface();
    if (!under) return;
    if (!box) {
        box = make("CALayer");
        for (int b = 0; b < BANDS; b++) {
            bar[b] = make("CALayer");
            ((void (*)(id, SEL, CGFloat))objc_msgSend)(bar[b], sel_registerName("setCornerRadius:"), 0.75);
            add(box, bar[b]);
        }
        add(under, box);
        flipped = ((BOOL (*)(id, SEL))objc_msgSend)(under, sel_registerName("contentsAreFlipped"));
        beat = CFRunLoopTimerCreate(NULL, 1e10, 1 / RATE, 0, 0, move, NULL);
        CFRunLoopTimerSetTolerance(beat, 0.01);
        CFRunLoopAddTimer(CFRunLoopGetMain(), beat, kCFRunLoopCommonModes);
    }
    // What the toolkit draws shows one frame later than a layer that moves. So while the list scrolls, the bars go
    // to where the row was at the last call, and the timer takes them the rest of the way.
    if (how == mode) place();
    if (x != spot.x || y != spot.y) {
        spot = (CGPoint){x, y};
        told = CFAbsoluteTimeGetCurrent();
        if (how == 1) CFRunLoopTimerSetNextFireDate(beat, told + 1 / RATE);
    }
    if (rgb != ink) {
        CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGColorRef color = CGColorCreate(space, (CGFloat[]){(rgb >> 16 & 255) / 255.0, (rgb >> 8 & 255) / 255.0, (rgb & 255) / 255.0, 1});
        for (int b = 0; b < BANDS; b++) ((void (*)(id, SEL, CGColorRef))objc_msgSend)(bar[b], sel_registerName("setBackgroundColor:"), color);
        CGColorRelease(color);
        CGColorSpaceRelease(space);
        ink = rgb;
    }
    if (how == mode) return;
    mode = how;
    place();
    move(NULL, NULL);
    ((void (*)(id, SEL, BOOL))objc_msgSend)(box, sel_registerName("setHidden:"), 0);
    CFRunLoopTimerSetNextFireDate(beat, CFAbsoluteTimeGetCurrent() + 1 / RATE);
}
