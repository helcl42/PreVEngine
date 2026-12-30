#include "IOSViewController.h"

 @implementation IOSViewController
 {
 }

 - (BOOL)prefersHomeIndicatorAutoHidden
 {
     return YES;
 }

 - (BOOL)prefersStatusBarHidden
 {
     return YES;
 }

 - (UIStatusBarAnimation)preferredStatusBarUpdateAnimation
 {
     return UIStatusBarAnimationSlide;
 }

 @end
