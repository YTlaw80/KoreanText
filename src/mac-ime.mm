#import <AppKit/AppKit.h>
#include <functional>
#include <string>

// Some macOS window backends forward individual key events to GD without
// marked text. Let AppKit handle composition and candidate selection directly.
bool editNativeText(std::string const& title, std::string const& hint, std::string const& initial, std::function<void(std::string)> done) {
    if (![NSThread isMainThread]) return false;
    NSWindow* window=NSApp.keyWindow ?: NSApp.mainWindow;
    if (!window || window.attachedSheet) return false;
    NSAlert* alert=[[NSAlert alloc] init];
    alert.messageText=[NSString stringWithUTF8String:title.c_str()] ?: @"IME";
    alert.informativeText=[NSString stringWithUTF8String:hint.c_str()] ?: @"";
    [alert addButtonWithTitle:@"OK"];
    [alert addButtonWithTitle:@"Cancel"];
    NSTextField* field=[[NSTextField alloc] initWithFrame:NSMakeRect(0,0,300,26)];
    field.stringValue=[NSString stringWithUTF8String:initial.c_str()] ?: @"";
    field.usesSingleLineMode=YES;
    alert.accessoryView=field;
    alert.window.initialFirstResponder=field;
    [alert beginSheetModalForWindow:window completionHandler:^(NSModalResponse result) {
        if (result==NSAlertFirstButtonReturn) {
            NSString* name=field.stringValue.precomposedStringWithCanonicalMapping;
            done(std::string(name.UTF8String ?: ""));
        }
    }];
    [field selectText:nil];
    return true;
}
