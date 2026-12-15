#import <Cocoa/Cocoa.h>
#include "MacGuiEditor.h"
#include <cmath>

@interface HithandMacView : NSView
@property (nonatomic, assign) HithandMacGui::ParamAdapter* adapter;
@property (nonatomic, assign) int paramCount;
@property (nonatomic, assign) int dragIndex;
@property (nonatomic, assign) double dragStartValue;
@property (nonatomic, assign) double dragStartY;
@property (nonatomic, strong) NSTimer* timer;
@end

@implementation HithandMacView

- (instancetype)initWithFrame:(NSRect)frame adapter:(HithandMacGui::ParamAdapter*)adapter paramCount:(int)paramCount {
    self = [super initWithFrame:frame];
    if (self) {
        _adapter = adapter;
        _paramCount = paramCount;
        _dragIndex = -1;
        _timer = [NSTimer scheduledTimerWithTimeInterval:0.033
                                                   target:self
                                                 selector:@selector(refresh:)
                                                 userInfo:nil
                                                  repeats:YES];
    }
    return self;
}

- (void)dealloc {
    [_timer invalidate];
}

- (void)refresh:(NSTimer*)timer {
    [self setNeedsDisplay:YES];
}

- (NSRect)knobRectForIndex:(int)index {
    const int cols = (_paramCount <= 10) ? 5 : 6;
    const int rows = (_paramCount + cols - 1) / cols;
    const CGFloat margin = 18.0;
    const CGFloat titleHeight = 34.0;
    const CGFloat usableWidth = NSWidth(self.bounds) - margin * 2.0;
    const CGFloat usableHeight = NSHeight(self.bounds) - titleHeight - margin;
    const CGFloat cellW = usableWidth / cols;
    const CGFloat cellH = usableHeight / rows;
    const int col = index % cols;
    const int row = index / cols;
    const CGFloat cx = margin + (col + 0.5) * cellW;
    const CGFloat cy = titleHeight + (rows - row - 0.5) * cellH;
    const CGFloat size = MIN(54.0, MIN(cellW * 0.66, cellH * 0.62));
    return NSMakeRect(cx - size * 0.5, cy - size * 0.55, size, size);
}

- (int)hitTestKnob:(NSPoint)p {
    for (int i = 0; i < _paramCount; ++i) {
        NSRect r = [self knobRectForIndex:i];
        if (NSPointInRect(p, NSInsetRect(r, -5.0, -5.0))) return i;
    }
    return -1;
}

- (void)drawRect:(NSRect)dirtyRect {
    [[NSColor colorWithCalibratedRed:0.12 green:0.13 blue:0.14 alpha:1.0] setFill];
    NSRectFill(self.bounds);

    NSDictionary* titleAttrs = @{
        NSForegroundColorAttributeName: [NSColor colorWithWhite:0.90 alpha:1.0],
        NSFontAttributeName: [NSFont boldSystemFontOfSize:13.0]
    };
    [@"HITHAND AUDIO" drawInRect:NSMakeRect(18, NSHeight(self.bounds) - 24, NSWidth(self.bounds) - 36, 18)
                 withAttributes:titleAttrs];

    const int cols = (_paramCount <= 10) ? 5 : 6;
    const int rows = (_paramCount + cols - 1) / cols;
    for (int i = 0; i < _paramCount; ++i) {
        NSRect r = [self knobRectForIndex:i];
        double value = _adapter && _adapter->getParam
            ? _adapter->getParam(_adapter->context, i) : 0.0;
        value = MAX(0.0, MIN(1.0, value));

        NSBezierPath* shadow = [NSBezierPath bezierPathWithOvalInRect:NSInsetRect(r, -2, -4)];
        [[NSColor colorWithCalibratedWhite:0.04 alpha:0.8] setFill];
        [shadow fill];

        NSBezierPath* knob = [NSBezierPath bezierPathWithOvalInRect:r];
        [[NSColor colorWithCalibratedRed:0.30 green:0.32 blue:0.35 alpha:1.0] setFill];
        [knob fill];
        [[NSColor colorWithCalibratedWhite:0.55 alpha:1.0] setStroke];
        [knob setLineWidth:1.0];
        [knob stroke];

        const double angle = -2.35619449 + value * 4.71238898;
        NSPoint center = NSMakePoint(NSMidX(r), NSMidY(r));
        NSPoint indicator = NSMakePoint(center.x + cos(angle) * NSWidth(r) * 0.30,
                                        center.y + sin(angle) * NSHeight(r) * 0.30);
        NSBezierPath* tick = [NSBezierPath bezierPath];
        [tick moveToPoint:center];
        [tick lineToPoint:indicator];
        [[NSColor colorWithCalibratedRed:0.49 green:0.78 blue:1.0 alpha:1.0] setStroke];
        [tick setLineWidth:3.0];
        [tick stroke];

        char label[32];
        std::snprintf(label, sizeof(label), "P%d", i + 1);
        NSDictionary* labelAttrs = @{
            NSForegroundColorAttributeName: [NSColor colorWithWhite:0.76 alpha:1.0],
            NSFontAttributeName: [NSFont boldSystemFontOfSize:9.0]
        };
        NSRect labelRect = NSMakeRect(NSMinX(r) - 12, NSMinY(r) - 16, NSWidth(r) + 24, 13);
        NSString* text = [NSString stringWithUTF8String:label];
        [text drawInRect:labelRect withAttributes:labelAttrs];
    }
}

- (void)mouseDown:(NSEvent*)event {
    NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
    p.y = NSHeight(self.bounds) - p.y;
    _dragIndex = [self hitTestKnob:p];
    if (_dragIndex >= 0) {
        _dragStartY = p.y;
        _dragStartValue = _adapter->getParam(_adapter->context, _dragIndex);
        _adapter->setParam(_adapter->context, _dragIndex, _dragStartValue, 0);
    }
}

- (void)mouseDragged:(NSEvent*)event {
    if (_dragIndex < 0) return;
    NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
    p.y = NSHeight(self.bounds) - p.y;
    double value = _dragStartValue - (p.y - _dragStartY) / 150.0;
    value = MAX(0.0, MIN(1.0, value));
    _adapter->setParam(_adapter->context, _dragIndex, value, 1);
    [self setNeedsDisplay:YES];
}

- (void)mouseUp:(NSEvent*)event {
    if (_dragIndex >= 0) {
        _adapter->setParam(_adapter->context, _dragIndex,
            _adapter->getParam(_adapter->context, _dragIndex), 2);
        _dragIndex = -1;
    }
}

- (void)scrollWheel:(NSEvent*)event {
    NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
    p.y = NSHeight(self.bounds) - p.y;
    int index = [self hitTestKnob:p];
    if (index >= 0) {
        double value = MAX(0.0, MIN(1.0,
            _adapter->getParam(_adapter->context, index) + event.deltaY * 0.02));
        _adapter->setParam(_adapter->context, index, value, 0);
        _adapter->setParam(_adapter->context, index, value, 1);
        _adapter->setParam(_adapter->context, index, value, 2);
        [self setNeedsDisplay:YES];
    }
}

@end

namespace HithandMacGui {
void* hithandMacCreateView(void* parent, int width, int height, int paramCount, ParamAdapter* adapter) {
    NSView* host = (__bridge NSView*)parent;
    if (!host) return nullptr;
    HithandMacView* view = [[HithandMacView alloc] initWithFrame:NSMakeRect(0, 0, width, height)
                                                         adapter:adapter
                                                      paramCount:paramCount];
    [host addSubview:view];
    [host setWantsBestResolutionOpenGLSurface:NO];
    return (__bridge_retained void*)view;
}

void hithandMacRemoveView(void* view) {
    if (!view) return;
    HithandMacView* macView = (__bridge_transfer HithandMacView*)view;
    [macView removeFromSuperview];
}

void hithandMacRepaint(void* view) {
    if (!view) return;
    HithandMacView* macView = (__bridge HithandMacView*)view;
    [macView setNeedsDisplay:YES];
}
}
