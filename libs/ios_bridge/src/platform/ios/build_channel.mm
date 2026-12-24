// SPDX-License-Identifier: GPL-3.0-or-later
#import <Foundation/Foundation.h>

#include "error_journaling/build_channel.hpp"

namespace ej::bridge
{

BuildChannel build_channel()
{
    // The system gives a TestFlight install a sandbox receipt and an App Store install a production one. (A copy that
    // Apple's reviewers install has a sandbox receipt too, so it counts as TestFlight.) appStoreReceiptURL is
    // deprecated from iOS 18 in favour of StoreKit 2's AppTransaction, which can only be awaited from Swift; the answer
    // is needed before the window is made, and the URL still gives it.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    NSURL* const receipt = NSBundle.mainBundle.appStoreReceiptURL;
#pragma clang diagnostic pop
    return [receipt.lastPathComponent isEqualToString:@"sandboxReceipt"] ? BuildChannel::TESTFLIGHT
                                                                         : BuildChannel::APP_STORE;
}

} // namespace ej::bridge
