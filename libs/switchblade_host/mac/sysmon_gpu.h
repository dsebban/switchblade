// GPU busy share for sysmon_mac.m: the busiest IOAccelerator's own utilization figure, in percent.
#pragma once

static int sysmon_gpu_pct(void) {
    int best = -1;
    io_iterator_t it = IO_OBJECT_NULL;
    if (IOServiceGetMatchingServices(kIOMainPortDefault, IOServiceMatching("IOAccelerator"), &it) != KERN_SUCCESS) return best;
    for (io_object_t gpu; (gpu = IOIteratorNext(it)) != IO_OBJECT_NULL; IOObjectRelease(gpu)) {
        id stats = CFBridgingRelease(IORegistryEntryCreateCFProperty(gpu, CFSTR("PerformanceStatistics"), kCFAllocatorDefault, 0));
        id pct = [stats isKindOfClass:NSDictionary.class] ? ((NSDictionary *)stats)[@"Device Utilization %"] : nil;
        if ([pct isKindOfClass:NSNumber.class]) best = MAX(best, MIN(MAX([pct intValue], 0), 100));
    }
    IOObjectRelease(it);
    return best;
}
