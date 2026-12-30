// Clicks, keys and window numbers for the pictures of the Mac app.
import AppKit
import ApplicationServices
import Vision
let a = CommandLine.arguments
func post(_ e: CGEvent?) { e?.post(tap: .cghidEventTap); usleep(40_000) }
func click(_ p: CGPoint, _ n: Int, _ right: Bool) {
    post(CGEvent(mouseEventSource: nil, mouseType: .mouseMoved, mouseCursorPosition: p, mouseButton: .left))
    for i in 1...n {
        for t in right ? [CGEventType.rightMouseDown, .rightMouseUp] : [.leftMouseDown, .leftMouseUp] {
            let e = CGEvent(mouseEventSource: nil, mouseType: t, mouseCursorPosition: p, mouseButton: right ? .right : .left)
            e?.setIntegerValueField(.mouseEventClickState, value: Int64(i)); post(e)
        }
    }
}
func app() -> NSRunningApplication? { if let p = ProcessInfo.processInfo.environment["EJ_PID"] { return NSRunningApplication(processIdentifier: pid_t(p)!) }; return NSRunningApplication.runningApplications(withBundleIdentifier: "com.iainchesworthlabs.fieldtest").first }
func attr(_ e: AXUIElement, _ n: String) -> CFTypeRef? { var v: CFTypeRef?; AXUIElementCopyAttributeValue(e, n as CFString, &v); return v }
func frame(_ e: AXUIElement) -> CGRect {
    var p = CGPoint.zero, s = CGSize.zero
    if let v = attr(e, "AXPosition") { AXValueGetValue(v as! AXValue, .cgPoint, &p) }
    if let v = attr(e, "AXSize") { AXValueGetValue(v as! AXValue, .cgSize, &s) }
    return CGRect(origin: p, size: s)
}
func label(_ e: AXUIElement) -> String { ["AXTitle", "AXDescription", "AXValue"].compactMap { attr(e, $0) as? String }.filter { !$0.isEmpty }.joined(separator: " / ") }
func walk(_ e: AXUIElement, _ d: Int, _ f: (AXUIElement, Int) -> Bool) -> Bool {
    if f(e, d) { return true }
    guard d < 40, let c = attr(e, "AXChildren") as? [AXUIElement] else { return false }
    for x in c where walk(x, d + 1, f) { return true }
    return false
}
switch a[1] {
case "trusted": print("accessibility:", AXIsProcessTrusted(), "screen:", CGPreflightScreenCaptureAccess(), "scale:", NSScreen.main?.backingScaleFactor ?? 0, NSScreen.main?.frame ?? .zero)
case "text", "find":  // text <png>: all words; find <png> <x> <y> <words> [count] [right]: click on them
    let r = VNRecognizeTextRequest(); r.recognitionLevel = .accurate; r.usesLanguageCorrection = false
    let img = NSImage(contentsOfFile: a[2])!.cgImage(forProposedRect: nil, context: nil, hints: nil)!
    try! VNImageRequestHandler(cgImage: img).perform([r])
    let scale = Double(a.count > 4 ? a[4] : "1")!
    var found = false
    // A double click is for a tile, which is to the left of the line of the same name in the log.
    let tile = a[1] == "find" && a.count == 7 && a[6] == "2"
    for o in (r.results ?? []).sorted(by: { tile ? $0.boundingBox.midX < $1.boundingBox.midX : a[1] == "find" && $0.topCandidates(1)[0].string.count < $1.topCandidates(1)[0].string.count }) { let t = o.topCandidates(1)[0].string
        if a[1] == "text" { print("  |", t); continue }
        if t.lowercased().contains(a[5].lowercased()), !found { found = true
            let ox = Double(a[3].split(separator: ",")[0])!, oy = Double(a[3].split(separator: ",")[1])!
            let p = CGPoint(x: ox + o.boundingBox.midX * Double(img.width) / scale, y: oy + (1 - o.boundingBox.midY) * Double(img.height) / scale)
            print("click \"\(t)\" at", Int(p.x), Int(p.y)); click(p, a.count > 6 ? Int(a[6])! : 1, a.count > 7) } }
    if a[1] == "find" && !found { print("NOT FOUND:", a[5]); exit(1) }
case "bounds":
    for w in CGWindowListCopyWindowInfo([.optionOnScreenOnly, .excludeDesktopElements], kCGNullWindowID) as! [[String: Any]] where w["kCGWindowLayer"] as? Int == 0 {
        if (w["kCGWindowOwnerPID"] as? Int32) == app()?.processIdentifier { let b = w["kCGWindowBounds"] as! [String: Any]; print("\(b["X"]!),\(b["Y"]!)"); break } }
case "modes", "mode":
    let m = CGMainDisplayID()
    let all = CGDisplayCopyAllDisplayModes(m, [kCGDisplayShowDuplicateLowResolutionModes: true] as CFDictionary) as! [CGDisplayMode]
    if a[1] == "modes" { print(Set(all.map { "\($0.width)x\($0.height)@\($0.pixelWidth / max(1, $0.width))" }).sorted().joined(separator: " ")) }
    else if let k = all.first(where: { $0.width == Int(a[2])! && $0.height == Int(a[3])! && $0.pixelWidth == $0.width * Int(a[4])! }) {
        var c: CGDisplayConfigRef?; CGBeginDisplayConfiguration(&c); CGConfigureDisplayWithDisplayMode(c, m, k, nil)
        print("mode:", CGCompleteDisplayConfiguration(c, .permanently).rawValue) } else { print("NO MODE") }
case "enhance":
    let ax = AXUIElementCreateApplication(app()!.processIdentifier)
    print("enhanced:", AXUIElementSetAttributeValue(ax, "AXEnhancedUserInterface" as CFString, kCFBooleanTrue).rawValue, "manual:", AXUIElementSetAttributeValue(ax, "AXManualAccessibility" as CFString, kCFBooleanTrue).rawValue)
case "window":
    for w in CGWindowListCopyWindowInfo([.optionOnScreenOnly, .excludeDesktopElements], kCGNullWindowID) as! [[String: Any]] where w["kCGWindowLayer"] as? Int == 0 {
        if (w["kCGWindowOwnerPID"] as? Int32) == app()?.processIdentifier { print(w["kCGWindowNumber"]!); break }
    }
case "menus":
    let ax = AXUIElementCreateApplication(app()!.processIdentifier)
    _ = walk(attr(ax, "AXMenuBar") as! AXUIElement, 0) { e, d in let l = label(e); if !l.isEmpty, d > 0 { print(String(repeating: " ", count: d), l, (attr(e, "AXEnabled") as? Bool ?? true) ? "" : "(off)", attr(e, "AXMenuItemCmdChar") as? String ?? "") }; return false }
case "size":
    let ax = AXUIElementCreateApplication(app()!.processIdentifier)
    let w = (attr(ax, "AXWindows") as! [AXUIElement])[0]
    var p = CGPoint(x: Double(a[2])!, y: Double(a[3])!), s = CGSize(width: Double(a[4])!, height: Double(a[5])!)
    AXUIElementSetAttributeValue(w, "AXPosition" as CFString, AXValueCreate(.cgPoint, &p)!)
    AXUIElementSetAttributeValue(w, "AXSize" as CFString, AXValueCreate(.cgSize, &s)!)
    usleep(500_000); print("window:", frame(w))
case "tree":
    let ax = AXUIElementCreateApplication(app()!.processIdentifier)
    for w in attr(ax, "AXWindows") as? [AXUIElement] ?? [] { _ = walk(w, 0) { e, d in
        let l = label(e); do { print(String(repeating: " ", count: d), attr(e, "AXRole") as? String ?? "", l.prefix(70), frame(e)) }; return false } }
case "press":  // press <text> [count] [right]: the first control whose label contains the text
    let ax = AXUIElementCreateApplication(app()!.processIdentifier)
    var hit: AXUIElement?
    for w in attr(ax, "AXWindows") as? [AXUIElement] ?? [] { _ = walk(w, 0) { e, _ in
        let r = attr(e, "AXRole") as? String ?? ""
        if ["AXButton", "AXRadioButton", "AXTab", "AXCell", "AXTextField", "AXCheckBox"].contains(r), label(e).contains(a[2]) { hit = e; return true }; return false } }
    guard let h = hit else { print("NOT FOUND:", a[2]); exit(1) }
    let f = frame(h); print("press", a[2], f); click(CGPoint(x: f.midX, y: f.midY), a.count > 3 ? Int(a[3])! : 1, a.count > 4)
case "at":  // what accessibility finds at a point, and its parents
    let ax = AXUIElementCreateApplication(app()!.processIdentifier); var h: AXUIElement?
    let r = AXUIElementCopyElementAtPosition(ax, Float(a[2])!, Float(a[3])!, &h)
    print("at", a[2], a[3], "result", r.rawValue)
    while let e = h { print("   ", attr(e, "AXRole") as? String ?? "?", label(e).prefix(60), frame(e), "children:", (attr(e, "AXChildren") as? [AnyObject])?.count ?? -1); h = attr(e, "AXParent").map { $0 as! AXUIElement } }
    let f = attr(ax, "AXFocusedUIElement").map { $0 as! AXUIElement }; if let f { print("    focused:", attr(f, "AXRole") as? String ?? "?", label(f)) }
case "scroll": post(CGEvent(mouseEventSource: nil, mouseType: .mouseMoved, mouseCursorPosition: CGPoint(x: Double(a[2])!, y: Double(a[3])!), mouseButton: .left)); for _ in 0..<8 { post(CGEvent(scrollWheelEvent2Source: nil, units: .pixel, wheelCount: 1, wheel1: Int32(a[4])!, wheel2: 0, wheel3: 0)) }
case "click": click(CGPoint(x: Double(a[2])!, y: Double(a[3])!), a.count > 4 ? Int(a[4])! : 1, a.count > 5)
case "type": for c in a[2].utf16 { for down in [true, false] { let e = CGEvent(keyboardEventSource: nil, virtualKey: 0, keyDown: down); var u = c; e?.flags = []; e?.keyboardSetUnicodeString(stringLength: 1, unicodeString: &u); post(e) } }
case "key":    // key <code> [cmd] [shift]
    for down in [true, false] { let e = CGEvent(keyboardEventSource: nil, virtualKey: CGKeyCode(a[2])!, keyDown: down); var f: CGEventFlags = []; if a.contains("cmd") { f.insert(.maskCommand) }; if a.contains("shift") { f.insert(.maskShift) }; e?.flags = f; post(e) }
default: exit(2)
}
