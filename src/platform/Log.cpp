#include "outland/platform/Runtime.hpp"
#include <raylib.h>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <filesystem>
#include <string>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>
#endif

#ifndef OUTLAND_VERSION
#define OUTLAND_VERSION "dev"
#endif
#ifndef OUTLAND_COMMIT
#define OUTLAND_COMMIT "unknown"
#endif

namespace outland::platform {
namespace {
std::FILE* log_file=nullptr;

const char* level_name(int level) {
    switch(level) {
        case LOG_TRACE: return "TRACE"; case LOG_DEBUG: return "DEBUG"; case LOG_INFO: return "INFO";
        case LOG_WARNING: return "WARNING"; case LOG_ERROR: return "ERROR"; case LOG_FATAL: return "FATAL";
        default: return "LOG";
    }
}

// Seconds since the log opened. Not raylib's GetTime(): after CloseWindow GLFW reports that call
// as an error through TraceLog - back into this callback - and the recursion overflowed the stack
// on every desktop quit.
double log_clock() {
    static const auto start=std::chrono::steady_clock::now();
    return std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
}

void write_line(int level, const char* text, va_list args) {
    char message[2048];
    std::vsnprintf(message,sizeof message,text,args);
    std::fprintf(stderr,"%s: %s\n",level_name(level),message);
    if(!log_file) return;
    std::fprintf(log_file,"[%9.2f] %s: %s\n",log_clock(),level_name(level),message);
    std::fflush(log_file);   // a crash keeps everything up to here
}

std::filesystem::path save_folder() {
    if(const char* dir=std::getenv("OUTLAND_SAVE_DIR"); dir && *dir) return dir;
    if(const char* home=std::getenv("HOME"); home && *home) return std::filesystem::path(home)/".local/share/outland";
    return {};
}

#if defined(_WIN32)
LONG WINAPI crashed(EXCEPTION_POINTERS* info) {
    if(log_file) {
        std::fprintf(log_file,"CRASH: exception 0x%08lX at %p\n",info->ExceptionRecord->ExceptionCode,info->ExceptionRecord->ExceptionAddress);
        std::fflush(log_file);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif
}

const char* version_label() {
    static const std::string label=std::string("v")+OUTLAND_VERSION+" ("+OUTLAND_COMMIT+")";
    return label.c_str();
}

void start_log() {
#if defined(_WIN32)
    // Saves in %APPDATA%\OUTLAND: beside the .exe they would be lost with the folder, or be
    // unwritable under Program Files.
    if(!std::getenv("OUTLAND_SAVE_DIR")) if(const char* appdata=std::getenv("APPDATA"); appdata && *appdata) {
        const auto saves=std::filesystem::path(appdata)/"OUTLAND";
        std::error_code error;std::filesystem::create_directories(saves,error);
        _putenv_s("OUTLAND_SAVE_DIR",saves.string().c_str());
    }
#endif
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
    // (The web has no lasting files before its storage mounts; Android has logcat.)
    if(const auto folder=save_folder(); !folder.empty()) {
        std::error_code error;
        std::filesystem::create_directories(folder,error);
        const auto path=folder/"outland.log";
        std::filesystem::rename(path,folder/"outland.prev.log",error);
        log_file=std::fopen(path.string().c_str(),"w");
    }
#endif
    (void)log_clock();   // the log's clock starts with it
    SetTraceLogCallback(write_line);
    std::time_t now=std::time(nullptr);
    char stamp[64];std::strftime(stamp,sizeof stamp,"%Y-%m-%d %H:%M:%S",std::localtime(&now));
#if defined(_WIN32)
    const char* system="Windows";
#elif defined(__ANDROID__)
    const char* system="Android";
#elif defined(__EMSCRIPTEN__)
    const char* system="Web";
#elif defined(__APPLE__)
    const char* system="macOS";
#else
    const char* system="Linux";
#endif
    TraceLog(LOG_INFO,"OUTLAND %s on %s, started %s",version_label(),system,stamp);
#if defined(_WIN32)
    SetUnhandledExceptionFilter(crashed);
#endif
    std::set_terminate([] {
        if(log_file) {std::fputs("CRASH: unhandled C++ exception\n",log_file);std::fflush(log_file);}
        std::abort();
    });
}
}
