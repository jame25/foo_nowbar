// foo_nowbar for macOS: Cocoa front end.
//
// Everything that talks to the foobar2000 SDK lives in nowbar_model.cpp; this file only
// draws the panel with AppKit and forwards clicks to the model.
//
// Objective-C class names carry a unique prefix because Objective-C classes from all
// loaded components share one global namespace.

#import <Cocoa/Cocoa.h>

#include "../pch.h"
#include <foobar2000/SDK/ui_element_mac.h>
#include <foobar2000/SDK/commonObjects-Apple.h>

#include "nowbar_model.h"
#include "nowbar_settings.h"

using nowbar::mac::Model;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static NSString* FooNowBarFormatTime(double t) {
    if (t < 0) t = 0;
    long s = (long)t;
    if (s >= 3600) return [NSString stringWithFormat:@"%ld:%02ld:%02ld", s / 3600, (s / 60) % 60, s % 60];
    return [NSString stringWithFormat:@"%ld:%02ld", s / 60, s % 60];
}

static NSString* FooNowBarNSString(const std::string& s) {
    NSString* r = [NSString stringWithUTF8String:s.c_str()];
    return r ?: @"";
}

enum FooNowBarHit {
    kHitNone = 0,
    kHitMood,
    kHitShuffle,
    kHitPrev,
    kHitPlay,
    kHitNext,
    kHitRepeat,
    kHitStop,
    kHitStopAfter,
    kHitSeek,
    kHitVolIcon,
    kHitVolBar,
    kHitStar1,  // kHitStar1 ... kHitStar1 + 4
};

struct FooNowBarHitRect {
    NSRect rect;
    int hit;
};

// ---------------------------------------------------------------------------
// View
// ---------------------------------------------------------------------------

@interface FooNowBarView : NSView
@property (nonatomic, assign) Model* model;  // owned by the controller
- (void)setArtworkData:(NSData*)data;
- (void)modelChanged;
- (void)modelTimeChanged;
@end

@implementation FooNowBarView {
    NSImage* _artwork;
    std::vector<FooNowBarHitRect> _hits;
    NSRect _artRect, _seekBarRect, _seekRowRect, _volBarRect, _textRect;
    NSTimer* _timer;
    NSTrackingArea* _tracking;
    int _hover;
    int _pressed;
    int _drag;           // 0 none, 1 seek, 2 volume
    double _dragPos;     // seconds while dragging the seekbar
    int _hoverStar;      // 0 none, 1..5
    CGFloat _scrollAccum;
}

- (instancetype)initWithFrame:(NSRect)frame {
    if ((self = [super initWithFrame:frame])) {
        _hover = kHitNone;
        _pressed = kHitNone;
    }
    return self;
}

- (void)dealloc {
    [_timer invalidate];
}

- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event { return YES; }
- (NSSize)intrinsicContentSize { return NSMakeSize(NSViewNoIntrinsicMetric, 84); }

// -- lifecycle ---------------------------------------------------------------

- (void)viewDidMoveToWindow {
    [super viewDidMoveToWindow];
    [_timer invalidate];
    _timer = nil;
    if (self.window) {
        __weak FooNowBarView* weakSelf = self;
        _timer = [NSTimer timerWithTimeInterval:1.0 / 30.0 repeats:YES block:^(NSTimer*) {
            [weakSelf tick];
        }];
        [[NSRunLoop mainRunLoop] addTimer:_timer forMode:NSRunLoopCommonModes];
    }
}

- (void)tick {
    Model* m = self.model;
    if (!m || !self.window || _drag != 0) return;
    const auto& s = m->snapshot();
    if (s.playing && !s.paused) [self setNeedsDisplayInRect:_seekRowRect];
}

- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if (_tracking) [self removeTrackingArea:_tracking];
    _tracking = [[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved | NSTrackingActiveInKeyWindow |
                NSTrackingActiveAlways | NSTrackingInVisibleRect
        owner:self userInfo:nil];
    [self addTrackingArea:_tracking];
}

// -- model notifications -------------------------------------------------------

- (void)setArtworkData:(NSData*)data {
    _artwork = data ? [[NSImage alloc] initWithData:data] : nil;
    [self setNeedsDisplay:YES];
}

- (void)modelChanged { [self setNeedsDisplay:YES]; }
- (void)modelTimeChanged { [self setNeedsDisplayInRect:_seekRowRect]; }

// -- layout --------------------------------------------------------------------

- (void)addHit:(int)hit rect:(NSRect)r {
    _hits.push_back({ r, hit });
}

- (void)computeLayout {
    _hits.clear();
    const NSRect b = self.bounds;
    const CGFloat W = b.size.width, H = b.size.height;
    const CGFloat pad = 12;

    // Artwork on the left
    _artRect = NSZeroRect;
    CGFloat x = pad;
    if (get_nowbar_cover_artwork_visible()) {
        CGFloat side = H - 2 * pad;
        if (side >= 24) {
            _artRect = NSMakeRect(pad, (H - side) / 2, side, side);
            x = pad + side + pad;
        }
    }

    // Volume on the right
    const bool volIcon = get_nowbar_volume_icon_visible();
    const bool volBar = get_nowbar_volume_bar_visible();
    const CGFloat iconW = 22, barW = 90, gap = 6;
    CGFloat volW = (volIcon ? iconW : 0) + ((volIcon && volBar) ? gap : 0) + (volBar ? barW : 0);
    const bool showVol = (volIcon || volBar) && W >= 560;
    const CGFloat right = W - pad;
    const CGFloat volLeft = showVol ? right - volW : right;

    // Centre column (buttons + seekbar)
    const CGFloat textMin = 120;
    const CGFloat avail = volLeft - 16 - x;
    CGFloat centerW = MIN(440.0, MAX(180.0, avail - textMin - 16));
    if (centerW > avail) centerW = MAX(0.0, avail);
    CGFloat centerLeft = MAX(x + textMin + 16, (W - centerW) / 2);
    if (centerLeft + centerW > volLeft - 16) centerLeft = volLeft - 16 - centerW;
    if (centerLeft < x) centerLeft = x;
    const CGFloat textW = MAX(0.0, centerLeft - 16 - x);
    _textRect = NSMakeRect(x, 0, textW, H);

    const bool seekVisible = get_nowbar_seekbar_visible();
    const CGFloat btnRowH = 36, rowGap = 6, seekRowH = 16;
    const CGFloat blockH = btnRowH + (seekVisible ? rowGap + seekRowH : 0);
    const CGFloat top = MAX(4.0, (H - blockH) / 2);
    const CGFloat btnCy = top + btnRowH / 2;

    // Buttons
    std::vector<int> ids;
    if (get_nowbar_mood_icon_visible()) ids.push_back(kHitMood);
    if (get_nowbar_shuffle_icon_visible()) ids.push_back(kHitShuffle);
    ids.push_back(kHitPrev);
    ids.push_back(kHitPlay);
    ids.push_back(kHitNext);
    if (get_nowbar_repeat_icon_visible()) ids.push_back(kHitRepeat);
    if (get_nowbar_stop_icon_visible()) ids.push_back(kHitStop);
    if (get_nowbar_stop_after_current_icon_visible()) ids.push_back(kHitStopAfter);

    const CGFloat small = 28, big = 36, spacing = 6;
    CGFloat total = 0;
    for (int id : ids) total += (id == kHitPlay ? big : small);
    total += spacing * (ids.size() - 1);
    CGFloat bx = centerLeft + MAX(0.0, (centerW - total) / 2);
    for (int id : ids) {
        const CGFloat s = (id == kHitPlay ? big : small);
        [self addHit:id rect:NSMakeRect(bx, btnCy - s / 2, s, s)];
        bx += s + spacing;
    }

    // Seekbar row: elapsed | bar | remaining
    _seekRowRect = NSZeroRect;
    _seekBarRect = NSZeroRect;
    if (seekVisible) {
        const CGFloat timeW = 44;
        const CGFloat rowY = top + btnRowH + rowGap;
        _seekRowRect = NSMakeRect(centerLeft, rowY, centerW, seekRowH);
        _seekBarRect = NSMakeRect(centerLeft + timeW, rowY + seekRowH / 2 - 2, MAX(0.0, centerW - 2 * timeW), 4);
        [self addHit:kHitSeek rect:NSInsetRect(_seekBarRect, -4, -6)];
    }

    // Volume
    _volBarRect = NSZeroRect;
    if (showVol) {
        CGFloat vx = volLeft;
        if (volIcon) {
            [self addHit:kHitVolIcon rect:NSMakeRect(vx, btnCy - iconW / 2, iconW, iconW)];
            vx += iconW + gap;
        }
        if (volBar) {
            _volBarRect = NSMakeRect(vx, btnCy - 2, barW, 4);
            [self addHit:kHitVolBar rect:NSInsetRect(_volBarRect, -4, -8)];
        }
    }

    // Rating stars under the text lines
    const bool showStars = get_nowbar_rating_mode() == 1 && H >= 84 && textW >= 90 && self.model && self.model->snapshot().has_track;
    if (showStars) {
        const CGFloat star = 14, sg = 2;
        const CGFloat sy = H - pad - star;
        for (int i = 0; i < 5; ++i) {
            [self addHit:kHitStar1 + i rect:NSMakeRect(x + i * (star + sg), sy, star, star)];
        }
    }
}

- (NSRect)rectForHit:(int)hit {
    for (const auto& h : _hits) if (h.hit == hit) return h.rect;
    return NSZeroRect;
}

- (int)hitAtPoint:(NSPoint)p {
    for (auto it = _hits.rbegin(); it != _hits.rend(); ++it) {
        if (NSPointInRect(p, it->rect)) return it->hit;
    }
    return kHitNone;
}

// -- drawing ---------------------------------------------------------------------

- (void)drawSymbol:(NSString*)name inRect:(NSRect)r color:(NSColor*)color pointSize:(CGFloat)pt {
    NSImage* base = [NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
    if (!base) return;
    NSColor* c = [color colorUsingColorSpace:NSColorSpace.sRGBColorSpace] ?: color;
    NSImageSymbolConfiguration* cfg = [NSImageSymbolConfiguration configurationWithPointSize:pt weight:NSFontWeightMedium];
    cfg = [cfg configurationByApplyingConfiguration:[NSImageSymbolConfiguration configurationWithPaletteColors:@[c]]];
    NSImage* img = [base imageWithSymbolConfiguration:cfg];
    NSSize sz = img.size;
    NSRect dst = NSMakeRect(NSMidX(r) - sz.width / 2, NSMidY(r) - sz.height / 2, sz.width, sz.height);
    [img drawInRect:dst fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1.0
     respectFlipped:YES hints:nil];
}

- (void)drawTrackBar:(NSRect)r fraction:(CGFloat)f accent:(NSColor*)accent knob:(BOOL)knob {
    if (r.size.width <= 0) return;
    CGFloat rad = r.size.height / 2;
    [[NSColor.labelColor colorWithAlphaComponent:0.18] setFill];
    [[NSBezierPath bezierPathWithRoundedRect:r xRadius:rad yRadius:rad] fill];
    f = MAX(0.0, MIN(1.0, f));
    NSRect fill = r;
    fill.size.width = r.size.width * f;
    if (fill.size.width > 0) {
        [accent setFill];
        [[NSBezierPath bezierPathWithRoundedRect:fill xRadius:rad yRadius:rad] fill];
    }
    if (knob) {
        NSRect k = NSMakeRect(NSMaxX(fill) - 5, NSMidY(r) - 5, 10, 10);
        [NSColor.whiteColor setFill];
        [[NSBezierPath bezierPathWithOvalInRect:k] fill];
    }
}

- (void)drawText:(NSString*)s at:(NSPoint)p width:(CGFloat)w font:(NSFont*)font color:(NSColor*)color {
    if (s.length == 0 || w <= 0) return;
    NSMutableParagraphStyle* ps = [NSMutableParagraphStyle new];
    ps.lineBreakMode = NSLineBreakByTruncatingTail;
    NSDictionary* attrs = @{ NSFontAttributeName: font, NSForegroundColorAttributeName: color, NSParagraphStyleAttributeName: ps };
    NSSize sz = [s sizeWithAttributes:attrs];
    [s drawInRect:NSMakeRect(p.x, p.y, w, sz.height + 1) withAttributes:attrs];
}

- (void)drawRect:(NSRect)dirty {
    [self computeLayout];
    Model* model = self.model;
    const NSRect b = self.bounds;

    [NSColor.windowBackgroundColor setFill];
    NSRectFill(b);
    if (!model) return;

    const auto& s = model->snapshot();
    NSColor* accent = NSColor.controlAccentColor;
    NSColor* primary = NSColor.labelColor;
    NSColor* secondary = NSColor.secondaryLabelColor;

    // Artwork
    if (_artRect.size.width > 0) {
        const CGFloat radius = get_nowbar_cover_style() == 1 ? 8 : 0;
        NSBezierPath* clip = [NSBezierPath bezierPathWithRoundedRect:_artRect xRadius:radius yRadius:radius];
        [NSGraphicsContext saveGraphicsState];
        [clip addClip];
        if (_artwork && _artwork.size.width > 0 && _artwork.size.height > 0) {
            NSSize is = _artwork.size;
            CGFloat scale = MAX(_artRect.size.width / is.width, _artRect.size.height / is.height);
            NSSize ds = NSMakeSize(is.width * scale, is.height * scale);
            NSRect dst = NSMakeRect(NSMidX(_artRect) - ds.width / 2, NSMidY(_artRect) - ds.height / 2, ds.width, ds.height);
            [_artwork drawInRect:dst fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1.0
                  respectFlipped:YES hints:nil];
        } else {
            [[NSColor.labelColor colorWithAlphaComponent:0.08] setFill];
            NSRectFill(_artRect);
            [self drawSymbol:@"music.note" inRect:_artRect color:secondary pointSize:_artRect.size.width * 0.35];
        }
        [NSGraphicsContext restoreGraphicsState];
    }

    // Text lines
    if (_textRect.size.width > 0 && s.has_track) {
        NSFont* f1 = [NSFont systemFontOfSize:14 weight:NSFontWeightSemibold];
        NSFont* f2 = [NSFont systemFontOfSize:12];
        NSFont* f3 = [NSFont systemFontOfSize:11];
        const CGFloat h1 = 18, h2 = 16, h3 = 15;
        const bool hasStars = (get_nowbar_rating_mode() == 1 && b.size.height >= 84);
        CGFloat total = h1 + h2 + (s.line3.empty() ? 0 : h3);
        if (hasStars) total += 20;
        CGFloat y = MAX(8.0, (b.size.height - total) / 2);
        [self drawText:FooNowBarNSString(s.line1) at:NSMakePoint(_textRect.origin.x, y) width:_textRect.size.width font:f1 color:primary];
        y += h1;
        [self drawText:FooNowBarNSString(s.line2) at:NSMakePoint(_textRect.origin.x, y) width:_textRect.size.width font:f2 color:secondary];
        y += h2;
        if (!s.line3.empty()) {
            [self drawText:FooNowBarNSString(s.line3) at:NSMakePoint(_textRect.origin.x, y) width:_textRect.size.width font:f3 color:NSColor.tertiaryLabelColor];
        }
    }

    // Buttons
    const NSColor* hoverFill = [NSColor.labelColor colorWithAlphaComponent:0.10];
    for (const auto& h : _hits) {
        if (h.hit >= kHitMood && h.hit <= kHitStopAfter) {
            NSRect r = h.rect;
            const BOOL hot = (h.hit == _hover);
            if (hot && h.hit != kHitPlay) {
                [hoverFill setFill];
                [[NSBezierPath bezierPathWithOvalInRect:r] fill];
            }
            NSColor* c = primary;
            NSString* sym = nil;
            CGFloat pt = 14;
            switch (h.hit) {
                case kHitMood:
                    sym = s.mood ? @"heart.fill" : @"heart";
                    c = s.mood ? NSColor.systemRedColor : secondary;
                    break;
                case kHitShuffle:
                    sym = @"shuffle";
                    c = (s.playback_order == 4) ? accent : secondary;
                    break;
                case kHitPrev: sym = @"backward.fill"; pt = 16; break;
                case kHitNext: sym = @"forward.fill"; pt = 16; break;
                case kHitRepeat:
                    sym = (s.playback_order == 2) ? @"repeat.1" : @"repeat";
                    c = (s.playback_order == 1 || s.playback_order == 2) ? accent : secondary;
                    break;
                case kHitStop: sym = @"stop.fill"; pt = 13; break;
                case kHitStopAfter:
                    sym = @"stop.circle";
                    c = s.stop_after_current ? accent : secondary;
                    break;
                case kHitPlay: {
                    [accent setFill];
                    [[NSBezierPath bezierPathWithOvalInRect:r] fill];
                    if (hot) {
                        [[NSColor.whiteColor colorWithAlphaComponent:0.15] setFill];
                        [[NSBezierPath bezierPathWithOvalInRect:r] fill];
                    }
                    sym = (s.playing && !s.paused) ? @"pause.fill" : @"play.fill";
                    c = NSColor.whiteColor;
                    pt = 16;
                    break;
                }
            }
            if (sym) [self drawSymbol:sym inRect:r color:c pointSize:pt];
        }
    }

    // Seekbar
    if (_seekBarRect.size.width > 0) {
        const double len = s.length;
        const double pos = (_drag == 1) ? _dragPos : model->live_position();
        const CGFloat frac = (len > 0) ? (CGFloat)(pos / len) : 0;
        const BOOL hot = (_hover == kHitSeek || _drag == 1);
        [self drawTrackBar:_seekBarRect fraction:frac accent:accent knob:hot && len > 0];
        NSFont* tf = [NSFont monospacedDigitSystemFontOfSize:11 weight:NSFontWeightRegular];
        NSString* el = s.playing ? FooNowBarFormatTime(pos) : @"";
        NSString* rem = (s.playing && len > 0) ? [@"-" stringByAppendingString:FooNowBarFormatTime(len - pos)] : @"";
        NSMutableParagraphStyle* right = [NSMutableParagraphStyle new];
        right.alignment = NSTextAlignmentRight;
        [el drawInRect:NSMakeRect(_seekRowRect.origin.x, _seekRowRect.origin.y + 1, 38, 14)
            withAttributes:@{ NSFontAttributeName: tf, NSForegroundColorAttributeName: secondary, NSParagraphStyleAttributeName: right }];
        NSMutableParagraphStyle* left = [NSMutableParagraphStyle new];
        left.alignment = NSTextAlignmentLeft;
        [rem drawInRect:NSMakeRect(NSMaxX(_seekBarRect) + 6, _seekRowRect.origin.y + 1, 44, 14)
            withAttributes:@{ NSFontAttributeName: tf, NSForegroundColorAttributeName: secondary, NSParagraphStyleAttributeName: left }];
    }

    // Volume
    {
        const bool muted = s.volume_db <= -100.0f;
        const float level = Model::db_to_slider(s.volume_db);
        NSRect ir = [self rectForHit:kHitVolIcon];
        if (!NSIsEmptyRect(ir)) {
            NSString* sym = muted ? @"speaker.slash.fill"
                          : (level < 0.34f ? @"speaker.wave.1.fill"
                          : (level < 0.67f ? @"speaker.wave.2.fill" : @"speaker.wave.3.fill"));
            [self drawSymbol:sym inRect:ir color:(_hover == kHitVolIcon ? primary : secondary) pointSize:13];
        }
        if (_volBarRect.size.width > 0) {
            const BOOL hot = (_hover == kHitVolBar || _drag == 2);
            [self drawTrackBar:_volBarRect fraction:muted ? 0 : level accent:accent knob:hot];
        }
    }

    // Rating stars
    for (const auto& h : _hits) {
        if (h.hit >= kHitStar1 && h.hit <= kHitStar1 + 4) {
            const int n = h.hit - kHitStar1 + 1;
            const int shown = _hoverStar > 0 ? _hoverStar : s.rating;
            const BOOL filled = n <= shown;
            NSColor* amber = [NSColor colorWithSRGBRed:1.0 green:0.757 blue:0.027 alpha:1.0];
            [self drawSymbol:filled ? @"star.fill" : @"star" inRect:h.rect
                       color:filled ? amber : NSColor.tertiaryLabelColor pointSize:11];
        }
    }
}

// -- mouse ----------------------------------------------------------------------

- (double)seekPositionForEvent:(NSEvent*)e {
    NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
    CGFloat f = (p.x - _seekBarRect.origin.x) / MAX(1.0, _seekBarRect.size.width);
    f = MAX(0.0, MIN(1.0, f));
    return f * self.model->snapshot().length;
}

- (void)setVolumeForEvent:(NSEvent*)e {
    NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
    CGFloat f = (p.x - _volBarRect.origin.x) / MAX(1.0, _volBarRect.size.width);
    self.model->set_volume_slider((float)MAX(0.0, MIN(1.0, f)));
}

- (void)mouseMoved:(NSEvent*)e {
    NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
    int h = [self hitAtPoint:p];
    int star = (h >= kHitStar1 && h <= kHitStar1 + 4) ? (h - kHitStar1 + 1) : 0;
    if (h != _hover || star != _hoverStar) {
        _hover = h;
        _hoverStar = star;
        [self setNeedsDisplay:YES];
    }
}

- (void)mouseExited:(NSEvent*)e {
    _hover = kHitNone;
    _hoverStar = 0;
    [self setNeedsDisplay:YES];
}

- (void)mouseDown:(NSEvent*)e {
    if (!self.model) return;
    NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
    int h = [self hitAtPoint:p];
    _pressed = h;
    if (h == kHitSeek && self.model->snapshot().can_seek && self.model->snapshot().length > 0) {
        _drag = 1;
        _dragPos = [self seekPositionForEvent:e];
        [self setNeedsDisplay:YES];
    } else if (h == kHitVolBar) {
        _drag = 2;
        [self setVolumeForEvent:e];
    }
}

- (void)mouseDragged:(NSEvent*)e {
    if (_drag == 1) {
        _dragPos = [self seekPositionForEvent:e];
        [self setNeedsDisplayInRect:_seekRowRect];
    } else if (_drag == 2) {
        [self setVolumeForEvent:e];
    }
}

- (void)mouseUp:(NSEvent*)e {
    Model* m = self.model;
    if (!m) return;
    NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
    const int h = [self hitAtPoint:p];
    const int drag = _drag;
    _drag = 0;
    if (drag == 1) {
        m->seek(_dragPos);
        [self setNeedsDisplay:YES];
        _pressed = kHitNone;
        return;
    }
    if (drag == 2) { _pressed = kHitNone; return; }

    if (h != kHitNone && h == _pressed) {
        switch (h) {
            case kHitMood: m->toggle_mood(); break;
            case kHitShuffle: m->toggle_shuffle(); break;
            case kHitPrev: m->previous(); break;
            case kHitPlay: m->play_pause(); break;
            case kHitNext: m->next(); break;
            case kHitRepeat: m->cycle_repeat(); break;
            case kHitStop: m->stop(); break;
            case kHitStopAfter: m->toggle_stop_after_current(); break;
            case kHitVolIcon: m->toggle_mute(); break;
            default:
                if (h >= kHitStar1 && h <= kHitStar1 + 4) m->set_rating(h - kHitStar1 + 1);
                break;
        }
    }
    _pressed = kHitNone;
}

- (void)scrollWheel:(NSEvent*)e {
    Model* m = self.model;
    if (!m) return;
    _scrollAccum += e.hasPreciseScrollingDeltas ? e.scrollingDeltaY / 8.0 : e.scrollingDeltaY;
    while (_scrollAccum >= 1.0) { m->volume_step(+1); _scrollAccum -= 1.0; }
    while (_scrollAccum <= -1.0) { m->volume_step(-1); _scrollAccum += 1.0; }
}

@end

// ---------------------------------------------------------------------------
// Controller
// ---------------------------------------------------------------------------

@interface FooNowBarController : NSViewController
@end

@implementation FooNowBarController {
    std::unique_ptr<Model> _model;
    FooNowBarView* _nowbarView;
}

- (void)loadView {
    _nowbarView = [[FooNowBarView alloc] initWithFrame:NSMakeRect(0, 0, 720, 84)];
    self.view = _nowbarView;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    _model = std::make_unique<Model>();
    _nowbarView.model = _model.get();

    __weak FooNowBarView* weakView = _nowbarView;
    _model->on_change = [weakView]() { [weakView modelChanged]; };
    _model->on_time = [weakView]() { [weakView modelTimeChanged]; };
    _model->on_artwork = [weakView](Model::ArtworkBytes bytes) {
        NSData* d = (bytes && !bytes->empty()) ? [NSData dataWithBytes:bytes->data() length:bytes->size()] : nil;
        [weakView setArtworkData:d];
    };
    // The model's constructor already requested artwork before the callbacks existed.
    _model->refresh(true);

    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(settingsChanged:)
        name:[NSString stringWithUTF8String:k_nowbar_settings_changed_notification] object:nil];
}

- (void)settingsChanged:(NSNotification*)n {
    if (_model) _model->refresh(true);
}

- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];
    _nowbarView.model = nullptr;
    _model.reset();
}

@end

// ---------------------------------------------------------------------------
// Preferences page (Preferences > Display > Now Bar)
// ---------------------------------------------------------------------------

enum FooNowBarPref {
    kPrefLine1 = 1, kPrefLine2, kPrefLine3, kPrefMoodTag, kPrefSelectionMode,
    kPrefMoodIcon, kPrefShuffleIcon, kPrefRepeatIcon, kPrefStopIcon, kPrefStopAfterIcon,
    kPrefVolIcon, kPrefVolBar, kPrefCover, kPrefCoverRounded, kPrefSeekbar, kPrefRating,
    kPrefInfinite, kPrefPreview, kPrefSkipLow, kPrefSkipThreshold, kPrefSkipQuery,
};

@interface FooNowBarPrefs : NSViewController
@end

@implementation FooNowBarPrefs

- (NSButton*)check:(NSString*)title tag:(NSInteger)tag on:(BOOL)on {
    NSButton* b = [NSButton checkboxWithTitle:title target:self action:@selector(changed:)];
    b.tag = tag;
    b.state = on ? NSControlStateValueOn : NSControlStateValueOff;
    return b;
}

- (NSTextField*)field:(NSString*)value tag:(NSInteger)tag {
    NSTextField* f = [NSTextField textFieldWithString:value ?: @""];
    f.tag = tag;
    f.target = self;
    f.action = @selector(changed:);
    [f.widthAnchor constraintEqualToConstant:320].active = YES;
    return f;
}

- (NSPopUpButton*)popup:(NSArray<NSString*>*)items selected:(NSInteger)idx tag:(NSInteger)tag {
    NSPopUpButton* p = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    [p addItemsWithTitles:items];
    [p selectItemAtIndex:MAX((NSInteger)0, MIN(idx, (NSInteger)items.count - 1))];
    p.tag = tag;
    p.target = self;
    p.action = @selector(changed:);
    return p;
}

- (NSTextField*)label:(NSString*)s { return [NSTextField labelWithString:s]; }

- (void)loadView {
    NSArray* grid = @[
        @[ [self label:@"Line 1 format:"], [self field:FooNowBarNSString(get_nowbar_line1_format().c_str()) tag:kPrefLine1] ],
        @[ [self label:@"Line 2 format:"], [self field:FooNowBarNSString(get_nowbar_line2_format().c_str()) tag:kPrefLine2] ],
        @[ [self label:@"Line 3 format:"], [self field:FooNowBarNSString(get_nowbar_line3_format().c_str()) tag:kPrefLine3] ],
        @[ [self label:@"Heart button tag:"], [self popup:@[ @"FEEDBACK", @"2003_LOVED", @"LFM_LOVED", @"SMP_LOVED", @"MOOD" ]
                                                  selected:get_nowbar_mood_tag_mode() tag:kPrefMoodTag] ],
        @[ [self label:@"Track shown:"], [self popup:@[ @"Now playing (selection when stopped)", @"Follow selection" ]
                                              selected:get_nowbar_selection_mode() tag:kPrefSelectionMode] ],
        @[ [self label:@"Buttons:"], [self check:@"Heart" tag:kPrefMoodIcon on:get_nowbar_mood_icon_visible()] ],
        @[ NSGridCell.emptyContentView, [self check:@"Shuffle" tag:kPrefShuffleIcon on:get_nowbar_shuffle_icon_visible()] ],
        @[ NSGridCell.emptyContentView, [self check:@"Repeat" tag:kPrefRepeatIcon on:get_nowbar_repeat_icon_visible()] ],
        @[ NSGridCell.emptyContentView, [self check:@"Stop" tag:kPrefStopIcon on:get_nowbar_stop_icon_visible()] ],
        @[ NSGridCell.emptyContentView, [self check:@"Stop after current" tag:kPrefStopAfterIcon on:get_nowbar_stop_after_current_icon_visible()] ],
        @[ NSGridCell.emptyContentView, [self check:@"Volume icon" tag:kPrefVolIcon on:get_nowbar_volume_icon_visible()] ],
        @[ NSGridCell.emptyContentView, [self check:@"Volume bar" tag:kPrefVolBar on:get_nowbar_volume_bar_visible()] ],
        @[ [self label:@"Appearance:"], [self check:@"Show cover artwork" tag:kPrefCover on:get_nowbar_cover_artwork_visible()] ],
        @[ NSGridCell.emptyContentView, [self check:@"Rounded cover corners" tag:kPrefCoverRounded on:get_nowbar_cover_style() == 1] ],
        @[ NSGridCell.emptyContentView, [self check:@"Show seekbar" tag:kPrefSeekbar on:get_nowbar_seekbar_visible()] ],
        @[ NSGridCell.emptyContentView, [self check:@"Show rating stars" tag:kPrefRating on:get_nowbar_rating_mode() == 1] ],
        @[ [self label:@"Playback:"], [self check:@"Infinite playback (add similar tracks when the playlist ends)" tag:kPrefInfinite on:get_nowbar_infinite_playback_enabled()] ],
        @[ [self label:@"Preview mode:"], [self popup:@[ @"Off", @"35% of each track", @"50% of each track", @"60 seconds" ]
                                              selected:get_nowbar_preview_mode() tag:kPrefPreview] ],
        @[ NSGridCell.emptyContentView, [self check:@"Skip low-rated tracks" tag:kPrefSkipLow on:get_nowbar_skip_low_rating_enabled()] ],
        @[ [self label:@"Skip threshold:"], [self popup:@[ @"Rated 1", @"Rated 2 or lower", @"Rated 3 or lower", @"Custom query" ]
                                              selected:get_nowbar_skip_low_rating_threshold() - 1 tag:kPrefSkipThreshold] ],
        @[ [self label:@"Custom skip query:"], [self field:FooNowBarNSString(get_nowbar_skip_custom_query().c_str()) tag:kPrefSkipQuery] ],
    ];
    NSGridView* g = [NSGridView gridViewWithViews:grid];
    g.rowSpacing = 8;
    g.columnSpacing = 10;
    [g columnAtIndex:0].xPlacement = NSGridCellPlacementTrailing;
    g.translatesAutoresizingMaskIntoConstraints = NO;

    NSView* v = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 560, 560)];
    [v addSubview:g];
    [NSLayoutConstraint activateConstraints:@[
        [g.topAnchor constraintEqualToAnchor:v.topAnchor constant:20],
        [g.leadingAnchor constraintEqualToAnchor:v.leadingAnchor constant:20],
    ]];
    self.view = v;
}

- (void)changed:(id)sender {
    NSControl* c = (NSControl*)sender;
    const BOOL on = [c isKindOfClass:NSButton.class] && ((NSButton*)c).state == NSControlStateValueOn;
    const NSInteger idx = [c isKindOfClass:NSPopUpButton.class] ? ((NSPopUpButton*)c).indexOfSelectedItem : 0;
    const char* text = c.stringValue.UTF8String ?: "";
    switch (c.tag) {
        case kPrefLine1: set_nowbar_line1_format(text); break;
        case kPrefLine2: set_nowbar_line2_format(text); break;
        case kPrefLine3: set_nowbar_line3_format(text); break;
        case kPrefMoodTag: set_nowbar_mood_tag_mode((int)idx); break;
        case kPrefSelectionMode: set_nowbar_selection_mode((int)idx); break;
        case kPrefMoodIcon: set_nowbar_mood_icon_visible(on); break;
        case kPrefShuffleIcon: set_nowbar_shuffle_icon_visible(on); break;
        case kPrefRepeatIcon: set_nowbar_repeat_icon_visible(on); break;
        case kPrefStopIcon: set_nowbar_stop_icon_visible(on); break;
        case kPrefStopAfterIcon: set_nowbar_stop_after_current_icon_visible(on); break;
        case kPrefVolIcon: set_nowbar_volume_icon_visible(on); break;
        case kPrefVolBar: set_nowbar_volume_bar_visible(on); break;
        case kPrefCover: set_nowbar_cover_artwork_visible(on); break;
        case kPrefCoverRounded: set_nowbar_cover_style(on ? 1 : 0); break;
        case kPrefSeekbar: set_nowbar_seekbar_visible(on); break;
        case kPrefRating: set_nowbar_rating_mode(on ? 1 : 0); break;
        case kPrefInfinite: set_nowbar_infinite_playback_enabled(on); break;
        case kPrefPreview: set_nowbar_preview_mode((int)idx); break;
        case kPrefSkipLow: set_nowbar_skip_low_rating_enabled(on); break;
        case kPrefSkipThreshold: set_nowbar_skip_low_rating_threshold((int)idx + 1); break;
        case kPrefSkipQuery: set_nowbar_skip_custom_query(text); break;
        default: return;
    }
    [NSNotificationCenter.defaultCenter postNotificationName:[NSString stringWithUTF8String:k_nowbar_settings_changed_notification] object:nil];
}

@end

namespace {
    class preferences_page_nowbar : public preferences_page {
    public:
        service_ptr instantiate() override { return fb2k::wrapNSObject([FooNowBarPrefs new]); }
        const char* get_name() override { return "Now Bar"; }
        GUID get_guid() override {
            return GUID { 0x3f1c7a52, 0x8d04, 0x4b6e, { 0x9a, 0x21, 0xc5, 0x70, 0xe8, 0x1d, 0x4b, 0x93 } };
        }
        GUID get_parent_guid() override { return guid_display; }
    };
    FB2K_SERVICE_FACTORY(preferences_page_nowbar);
}

// ---------------------------------------------------------------------------
// Layout element registration
// ---------------------------------------------------------------------------

namespace {
    class ui_element_nowbar : public ui_element_mac {
    public:
        service_ptr instantiate(service_ptr) override {
            return fb2k::wrapNSObject([FooNowBarController new]);
        }
        bool match_name(const char* name) override {
            return strcmp(name, "nowbar") == 0 || strcmp(name, "now-bar") == 0 ||
                   strcmp(name, "foo_nowbar") == 0 || strcmp(name, "Now Bar Control Panel") == 0;
        }
        fb2k::stringRef get_name() override { return fb2k::makeString("Now Bar Control Panel"); }
        GUID get_guid() override {
            return GUID { 0x92ab4e17, 0x5c3d, 0x4f80, { 0xb1, 0x6a, 0x07, 0xd2, 0x9e, 0x48, 0xc3, 0x5f } };
        }
    };
    FB2K_SERVICE_FACTORY(ui_element_nowbar);
}
