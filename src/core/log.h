#pragma once
// Logging: stdout on the desktop, logcat on Android. Tags: GLOWTIDE2 (everything), G2BENCH, G2SIM, G2LIFE, FLOW.

namespace g2 {

enum class LogLevel { Info, Warn, Error };
void logf(LogLevel level, const char* tag, const char* fmt, ...) __attribute__((format(printf, 3, 4)));

// Warnings and errors logged so far (exit code 3 in debug builds counts GL messages separately).
int logWarningCount();

}  // namespace g2

#define G2_LOG(...) ::g2::logf(::g2::LogLevel::Info, "GLOWTIDE2", __VA_ARGS__)
#define G2_WARN(...) ::g2::logf(::g2::LogLevel::Warn, "GLOWTIDE2", __VA_ARGS__)
#define G2_ERR(...) ::g2::logf(::g2::LogLevel::Error, "GLOWTIDE2", __VA_ARGS__)
#define G2_TAG(tag, ...) ::g2::logf(::g2::LogLevel::Info, tag, __VA_ARGS__)
