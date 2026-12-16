// Where he keeps his memory on a Mac, and starting when you log in.
#import <Cocoa/Cocoa.h>
#import <ServiceManagement/ServiceManagement.h>
#include "../save.h"
#include <stdio.h>

static NSString *folder(void) {
    NSString *base = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES).firstObject;
    return [base stringByAppendingPathComponent:@"Tomcoonery"];
}
static NSString *file(void) { return [folder() stringByAppendingPathComponent:@"raccoon.ini"]; }

void save_load(void) {
    save_defaults();
    FILE *f = fopen(file().fileSystemRepresentation, "rb");
    if (!f) return;
    save_parse(f);
    fclose(f);
}
void save_write(void) {
    [NSFileManager.defaultManager createDirectoryAtPath:folder() withIntermediateDirectories:YES attributes:nil error:nil];
    NSString *tmp = [file() stringByAppendingString:@".new"];
    FILE *f = fopen(tmp.fileSystemRepresentation, "wb");
    if (!f) return;
    save_emit(f);
    fclose(f);
    rename(tmp.fileSystemRepresentation, file().fileSystemRepresentation);
}

// macOS 13 and later keep a list of login items; older ones read a launch agent.
static NSString *agent(void) { return [NSHomeDirectory() stringByAppendingPathComponent:@"Library/LaunchAgents/dev.daniui.tomcoonery.plist"]; }
bool autostart_get(void) {
    if (@available(macOS 13, *)) if (SMAppService.mainAppService.status == SMAppServiceStatusEnabled) return true;
    return [NSFileManager.defaultManager fileExistsAtPath:agent()];
}
void autostart_set(bool on) {
    if (@available(macOS 13, *)) {
        NSError *err = nil;
        BOOL ok = on ? [SMAppService.mainAppService registerAndReturnError:&err] : [SMAppService.mainAppService unregisterAndReturnError:&err];
        if (ok || !on) { [NSFileManager.defaultManager removeItemAtPath:agent() error:nil]; if (ok) return; }
    }
    if (!on) { [NSFileManager.defaultManager removeItemAtPath:agent() error:nil]; return; }
    NSString *exe = NSBundle.mainBundle.executablePath;
    if (!exe) return;
    NSDictionary *plist = @{ @"Label": @"dev.daniui.tomcoonery", @"ProgramArguments": @[ exe ], @"RunAtLoad": @YES, @"LimitLoadToSessionType": @"Aqua" };
    [NSFileManager.defaultManager createDirectoryAtPath:agent().stringByDeletingLastPathComponent withIntermediateDirectories:YES attributes:nil error:nil];
    [plist writeToFile:agent() atomically:YES];
}
