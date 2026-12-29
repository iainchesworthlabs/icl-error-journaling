// SPDX-License-Identifier: GPL-3.0-or-later
#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include "desktop/share_desk.hpp"
#include "desktop/share_menu.hpp"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QMetaObject>
#include <QWindow>
#include <string>
#include <utility>

using ej::bridge::ShareCallback;
using ej::bridge::ShareOutcome;
using ej::bridge::ShareRequest;
using ej::bridge::ShareResult;

/// One share: what is shared, the menu that shows, and the callback, which it calls once.
@interface EJShareSession : NSObject <NSSharingServicePickerDelegate, NSSharingServiceDelegate>
- (instancetype)initWithRequest:(ShareRequest)request done:(ShareCallback)done;
- (void)showInView:(NSView*)view;
- (void)finish:(ShareResult)result;
@end

@implementation EJShareSession
{
    ShareRequest _request;
    ShareCallback _done;
    NSSharingServicePicker* _picker;
    NSWindow* _window;
    BOOL _ownChosen;
}

- (instancetype)initWithRequest:(ShareRequest)request done:(ShareCallback)done
{
    self = [super init];
    if (self != nil)
    {
        _request = std::move(request);
        _done = std::move(done);
    }
    return self;
}

- (void)finish:(ShareResult)result
{
    NSLog(@"EJTRACE finish %d", static_cast<int>(result.m_Outcome));
    // Taken first: the callback may start another share.
    const ShareCallback done = std::exchange(_done, nullptr);
    if (done)
    {
        done(result);
    }
}

- (id)item
{
    if (!_request.m_File.empty())
    {
        // A file is an NSURL item, so Mail and AirDrop get a document and not a string.
        return [NSURL fileURLWithPath:[NSString stringWithUTF8String:_request.m_File.c_str()]];
    }
    return [NSString stringWithUTF8String:_request.m_Text.c_str()];
}

- (void)showInView:(NSView*)view
{
    const id item = [self item];
    if (view == nil || view.window == nil || item == nil)
    {
        // After the call returns, as the menu does. Through Qt and not the main queue, which only the event loop of the
        // "cocoa" platform serves: the offscreen one of the tests does not.
        EJShareSession* const session = self;
        QMetaObject::invokeMethod(
            QCoreApplication::instance(), [session] { [session finish:ShareResult{ShareOutcome::FAILED, {}, {}}]; },
            Qt::QueuedConnection);
        return;
    }
    _window = view.window;
    _picker = [[NSSharingServicePicker alloc] initWithItems:@[ item ]];
    _picker.delegate = self;
    // The control that asked, or the middle of the window. Qt's view has its origin at the top left, as the anchor has.
    NSRect place = NSMakeRect(NSMidX(view.bounds), NSMidY(view.bounds), 1, 1);
    if (_request.m_Anchor.has_value())
    {
        const ej::bridge::ShareAnchor& anchor = *_request.m_Anchor;
        place = NSMakeRect(anchor.m_X, anchor.m_Y, anchor.m_Width, anchor.m_Height);
    }
    [_picker showRelativeToRect:place ofView:view preferredEdge:NSMinYEdge];
}

- (void)copyText
{
    NSPasteboard* const pasteboard = NSPasteboard.generalPasteboard;
    [pasteboard clearContents];
    const BOOL copied = [pasteboard setString:[self item] forType:NSPasteboardTypeString];
    [self finish:ShareResult{copied ? ShareOutcome::SHARED : ShareOutcome::FAILED, {}, {}}];
}

- (void)save
{
    const QString name = _request.m_File.empty() ? QString::fromStdString(_request.m_FileName)
                                                 : QString::fromStdU16String(_request.m_File.filename().u16string());
    NSSavePanel* const panel = [NSSavePanel savePanel];
    panel.nameFieldStringValue = name.toNSString();
    UTType* const type = [UTType typeWithFilenameExtension:name.toNSString().pathExtension];
    if (type != nil)
    {
        panel.allowedContentTypes = @[ type ];
    }
    [panel beginSheetModalForWindow:_window
                  completionHandler:^(NSModalResponse response) {
                    ShareOutcome outcome = ShareOutcome::CANCELLED;
                    if (response == NSModalResponseOK)
                    {
                        const bool saved =
                            ej::desktop::ShareDesk::save(self->_request, QString::fromNSString(panel.URL.path));
                        outcome = saved ? ShareOutcome::SHARED : ShareOutcome::FAILED;
                    }
                    [self finish:ShareResult{outcome, {}, {}}];
                  }];
}

// ---- NSSharingServicePickerDelegate ----

- (NSArray<NSSharingService*>*)sharingServicePicker:(NSSharingServicePicker*)picker
                            sharingServicesForItems:(NSArray*)items
                            proposedSharingServices:(NSArray<NSSharingService*>*)proposed
{
    (void)picker;
    (void)items;
    // The menu has no entry that saves a file, so the two rows of the share sheet of Windows and Linux are added.
    NSMutableArray<NSSharingService*>* const services = [NSMutableArray array];
    const bool is_text = _request.m_File.empty();
    if (is_text)
    {
        [services addObject:[self service:QCoreApplication::translate("ShareSheet", "Copy the text")
                                   symbol:@"doc.on.doc"
                                   action:^{
                                     [self copyText];
                                   }]];
    }
    [services addObject:[self service:is_text ? QCoreApplication::translate("ShareSheet", "Save as a text file")
                                              : QCoreApplication::translate("SharePanel", "Save the file")
                               symbol:@"square.and.arrow.down"
                               action:^{
                                 [self save];
                               }]];
    [services addObjectsFromArray:proposed];
    return services;
}

- (NSSharingService*)service:(QString)title symbol:(NSString*)symbol action:(void (^)(void))action
{
    NSString* const name = title.toNSString();
    NSImage* image = [NSImage imageWithSystemSymbolName:symbol accessibilityDescription:name];
    if (image == nil)
    {
        image = [[NSImage alloc] initWithSize:NSMakeSize(16, 16)];
    }
    return [[NSSharingService alloc] initWithTitle:name
                                             image:image
                                    alternateImage:nil
                                           handler:^{
                                             self->_ownChosen = YES; NSLog(@"EJTRACE handler");
                                             // After the menu has closed: the save panel is a sheet of the window.
                                             dispatch_async(dispatch_get_main_queue(), action);
                                           }];
}

- (id<NSSharingServiceDelegate>)sharingServicePicker:(NSSharingServicePicker*)picker
                           delegateForSharingService:(NSSharingService*)service
{
    (void)picker;
    (void)service;
    return self;
}

- (void)sharingServicePicker:(NSSharingServicePicker*)picker didChooseSharingService:(NSSharingService*)service
{
    (void)picker;
    NSLog(@"EJTRACE didChoose %@", service.title);
    if (service == nil)
    {
        [self finish:ShareResult{ShareOutcome::CANCELLED, {}, {}}];
    }
}

// ---- NSSharingServiceDelegate ----

- (void)sharingService:(NSSharingService*)service didShareItems:(NSArray*)items
{
    (void)service;
    (void)items;
    // The system calls a service of our own done as soon as its handler has returned, which is before the person has
    // answered the save panel. Copy and save say themselves how they ended.
    NSLog(@"EJTRACE didShare own=%d", _ownChosen);
    if (!_ownChosen)
    {
        [self finish:ShareResult{ShareOutcome::SHARED, {}, {}}];
    }
}

- (void)sharingService:(NSSharingService*)service didFailToShareItems:(NSArray*)items error:(NSError*)error
{
    (void)service;
    (void)items;
    const bool cancelled = [error.domain isEqualToString:NSCocoaErrorDomain] && error.code == NSUserCancelledError;
    ShareResult result;
    result.m_Outcome = cancelled ? ShareOutcome::CANCELLED : ShareOutcome::FAILED;
    if (error != nil)
    {
        // Domain and code only: an error's description can carry a path or text.
        result.m_Detail = std::string(error.domain.UTF8String) + ":" + std::to_string(error.code);
    }
    [self finish:result];
}

- (NSWindow*)sharingService:(NSSharingService*)service
    sourceWindowForShareItems:(NSArray*)items
          sharingContentScope:(NSSharingContentScope*)scope
{
    (void)service;
    (void)items;
    (void)scope;
    return _window;
}

@end

namespace ej::desktop
{

namespace
{

/// The view of the application's window, or nil. Only Qt's own Mac platform has one: the offscreen platform of the
/// tests gives its windows a number.
NSView* window_view()
{
    if (QGuiApplication::platformName() != QStringLiteral("cocoa"))
    {
        return nil;
    }
    QWindow* window = QGuiApplication::focusWindow();
    if (window == nullptr)
    {
        const QWindowList windows = QGuiApplication::topLevelWindows();
        window = windows.isEmpty() ? nullptr : windows.first();
    }
    return window == nullptr ? nil : (__bridge NSView*)reinterpret_cast<void*>(window->winId());
}

class ShareMenu final : public bridge::Share
{
public:
    [[nodiscard]] bool available() const noexcept override
    {
        return true;
    }

    void present(ShareRequest request, ShareCallback done) override
    {
        // One share at a time.
        [m_Session finish:ShareResult{ShareOutcome::CANCELLED, {}, {}}];
        m_Session = [[EJShareSession alloc] initWithRequest:std::move(request) done:std::move(done)];
        [m_Session showInView:window_view()];
    }

    /// Mail reads a file after the system has said that it was shared.
    [[nodiscard]] bool retains_shared_files() const noexcept override
    {
        return true;
    }

private:
    EJShareSession* m_Session = nil;
};

} // namespace

std::unique_ptr<bridge::Share> make_share_menu()
{
    return std::make_unique<ShareMenu>();
}

} // namespace ej::desktop
