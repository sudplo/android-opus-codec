// Stands in for the log of Android when the tests run on a computer.
#ifndef STUB_ANDROID_LOG_H
#define STUB_ANDROID_LOG_H

enum { ANDROID_LOG_DEBUG = 3, ANDROID_LOG_INFO, ANDROID_LOG_WARN, ANDROID_LOG_ERROR };

static inline int __android_log_print(int, const char *, const char *, ...) { return 0; }

#endif
