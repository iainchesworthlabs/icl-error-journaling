// A second display with twice the pixels, because the runner's own display has only one pixel for each point.
#import <AppKit/AppKit.h>
@interface CGVirtualDisplayMode : NSObject
- (instancetype)initWithWidth:(NSUInteger)w height:(NSUInteger)h refreshRate:(double)r;
@end
@interface CGVirtualDisplaySettings : NSObject
@property(nonatomic) unsigned int hiDPI;
@property(nonatomic, strong) NSArray* modes;
@end
@interface CGVirtualDisplayDescriptor : NSObject
@property(nonatomic, strong) dispatch_queue_t queue;
@property(nonatomic, strong) NSString* name;
@property(nonatomic) unsigned int maxPixelsWide, maxPixelsHigh, productID, vendorID, serialNum;
@property(nonatomic) CGSize sizeInMillimeters;
@end
@interface CGVirtualDisplay : NSObject
@property(nonatomic, readonly) unsigned int displayID;
- (instancetype)initWithDescriptor:(CGVirtualDisplayDescriptor*)d;
- (BOOL)applySettings:(CGVirtualDisplaySettings*)s;
@end
int main(void)
{
    @autoreleasepool {
        CGVirtualDisplayDescriptor* d = [CGVirtualDisplayDescriptor new];
        d.queue = dispatch_get_main_queue(); d.name = @"Pictures"; d.maxPixelsWide = 3840; d.maxPixelsHigh = 2400;
        d.sizeInMillimeters = CGSizeMake(600, 375); d.productID = 1; d.vendorID = 2; d.serialNum = 3;
        CGVirtualDisplay* v = [[CGVirtualDisplay alloc] initWithDescriptor:d];
        CGVirtualDisplaySettings* s = [CGVirtualDisplaySettings new]; s.hiDPI = 1;
        s.modes = @[[[CGVirtualDisplayMode alloc] initWithWidth:1920 height:1200 refreshRate:60]];
        BOOL ok = [v applySettings:s];
        sleep(1);
        CGDisplayConfigRef c; CGBeginDisplayConfiguration(&c);
        CGConfigureDisplayOrigin(c, v.displayID, 0, 0); CGConfigureDisplayOrigin(c, CGMainDisplayID(), 1920, 0);
        CGError e = CGCompleteDisplayConfiguration(c, kCGConfigureForSession);
        printf("display: %u ok %d error %d main %u\n", v.displayID, ok, e, CGMainDisplayID()); fflush(stdout);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 600, false);
    }
}
