#import "IOSView.h"

@implementation IOSView

- (void)pushTouches:(NSSet<UITouch *> *)touches state:(TouchEventState)state
{
    for (UITouch* touch in touches) {
        touchEvents.Push({ state, [touch locationInView:self], reinterpret_cast<uintptr_t>(touch) });
    }
}

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event
{
    [self pushTouches:touches state:DOWN];
}

- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event
{
    [self pushTouches:touches state:MOVE];
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event
{
    [self pushTouches:touches state:UP];
}

- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event
{
    [self pushTouches:touches state:UP];
}

- (TouchEvent)popTouchEvent
{
    return touchEvents.Pop();
}

- (Boolean)hasTouchEvent
{
    return touchEvents.IsEmpty() ? NO : YES;
}
@end
