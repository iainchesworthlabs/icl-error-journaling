// SPDX-License-Identifier: GPL-3.0-or-later
#import <Foundation/Foundation.h>

#include "error_journaling/shortcuts.hpp"

#include <cstring>
#include <utility>

extern "C"
{
#include "shortcuts_hooks.h"
}

namespace ej::bridge
{

namespace
{

/// The requests between the intent and the application. The intent can run before `main` has made the services, so they
/// are not a member of `IosShortcuts`. Main thread only.
struct Requests
{
    std::function<void(const std::string&)> m_Handler;
    std::vector<std::string> m_Waiting;
};

Requests& requests()
{
    static Requests instance;
    return instance;
}

NSURL* types_file()
{
    NSURL* const support = [NSFileManager.defaultManager URLForDirectory:NSApplicationSupportDirectory
                                                                inDomain:NSUserDomainMask
                                                       appropriateForURL:nil
                                                                  create:YES
                                                                   error:nil];
    return [support URLByAppendingPathComponent:@"shortcut-error-types.json"];
}

class IosShortcuts final : public Shortcuts
{
public:
    ~IosShortcuts() override
    {
        requests().m_Handler = nullptr;
    }

    void publish(const std::vector<ShortcutErrorType>& types) override
    {
        NSMutableArray* const list = [NSMutableArray arrayWithCapacity:types.size()];
        for (const ShortcutErrorType& type : types)
        {
            NSString* const type_id = [NSString stringWithUTF8String:type.m_Id.c_str()];
            NSString* const name = [NSString stringWithUTF8String:type.m_Name.c_str()];
            if (type_id != nil && name != nil)
            {
                [list addObject:@{@"id" : type_id, @"name" : name}];
            }
        }
        NSData* const data = [NSJSONSerialization dataWithJSONObject:list options:0 error:nil];
        NSURL* const file = types_file();
        // An unchanged list is not written again: this runs at each start.
        if (data == nil || file == nil || [data isEqualToData:[NSData dataWithContentsOfURL:file]])
        {
            return;
        }
        if ([data writeToURL:file atomically:YES])
        {
            ej_shortcut_types_changed();
        }
    }

    void set_request_handler(std::function<void(const std::string&)> handler) override
    {
        Requests& shared = requests();
        shared.m_Handler = std::move(handler);
        if (!shared.m_Handler)
        {
            return;
        }
        for (const std::string& type_id : std::exchange(shared.m_Waiting, {}))
        {
            shared.m_Handler(type_id);
        }
    }
};

} // namespace

std::unique_ptr<Shortcuts> make_shortcuts()
{
    return std::make_unique<IosShortcuts>();
}

} // namespace ej::bridge

void ej_shortcut_log_requested(const char* type_id)
{
    if (type_id == nullptr)
    {
        return;
    }
    ej::bridge::Requests& shared = ej::bridge::requests();
    if (shared.m_Handler)
    {
        shared.m_Handler(type_id);
    }
    else
    {
        shared.m_Waiting.emplace_back(type_id);
    }
}

char* ej_shortcut_types_path(void)
{
    const char* const path = ej::bridge::types_file().fileSystemRepresentation;
    return path == nullptr ? nullptr : strdup(path);
}
