#pragma once

#include <atomic>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <sstream>
#include <streambuf>
#include <string>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef NOGDI
#define NOGDI
#endif
#ifndef NOUSER
#define NOUSER
#endif
#include <windows.h>
#endif

namespace pmw2_logger
{
    inline std::chrono::steady_clock::time_point &bootTime()
    {
        static auto t0 = std::chrono::steady_clock::now();
        return t0;
    }

    inline std::mutex &fileMutex()
    {
        static std::mutex m;
        return m;
    }

    inline FILE *&archiveFile()
    {
        static FILE *f = nullptr;
        return f;
    }

    inline FILE *&latestFile()
    {
        static FILE *f = nullptr;
        return f;
    }

    inline std::string &archivePathStr()
    {
        static std::string s;
        return s;
    }

    inline std::string &latestPathStr()
    {
        static std::string s;
        return s;
    }

    inline uint64_t currentTid()
    {
#ifdef _WIN32
        return static_cast<uint64_t>(GetCurrentThreadId());
#else
        return static_cast<uint64_t>(std::hash<std::thread::id>{}(std::this_thread::get_id()) & 0xFFFFu);
#endif
    }

    inline std::string formatPrefix(const char *channel)
    {
        const auto nowSys = std::chrono::system_clock::now();
        const auto nowMono = std::chrono::steady_clock::now();
        const auto sysMs = std::chrono::duration_cast<std::chrono::milliseconds>(nowSys.time_since_epoch()) % 1000;
        const std::time_t tt = std::chrono::system_clock::to_time_t(nowSys);
        std::tm localTm{};
#ifdef _WIN32
        localtime_s(&localTm, &tt);
#else
        localtime_r(&tt, &localTm);
#endif
        const double elapsedMs =
            std::chrono::duration_cast<std::chrono::microseconds>(nowMono - bootTime()).count() / 1000.0;

        char buf[128];
        std::snprintf(buf, sizeof(buf),
                      "[%04d-%02d-%02d %02d:%02d:%02d.%03d] [+%010.3fms] [T:%05llu] [%s] ",
                      localTm.tm_year + 1900,
                      localTm.tm_mon + 1,
                      localTm.tm_mday,
                      localTm.tm_hour,
                      localTm.tm_min,
                      localTm.tm_sec,
                      static_cast<int>(sysMs.count()),
                      elapsedMs,
                      static_cast<unsigned long long>(currentTid()),
                      channel);
        return std::string(buf);
    }

    inline void writeRawLine(const char *channel, const std::string &line, std::streambuf *origBuf)
    {
        const std::string formatted = formatPrefix(channel) + line + "\n";
        std::lock_guard<std::mutex> lock(fileMutex());
        if (origBuf)
        {
            origBuf->sputn(formatted.data(), static_cast<std::streamsize>(formatted.size()));
            origBuf->pubsync();
        }
        if (archiveFile())
        {
            std::fwrite(formatted.data(), 1, formatted.size(), archiveFile());
            std::fflush(archiveFile());
        }
        if (latestFile())
        {
            std::fwrite(formatted.data(), 1, formatted.size(), latestFile());
            std::fflush(latestFile());
        }
    }

    inline void logDirect(const char *channel, const std::string &msg)
    {
        writeRawLine(channel, msg, nullptr);
    }

    class TimestampedTeeBuf final : public std::streambuf
    {
    public:
        TimestampedTeeBuf(std::streambuf *orig, const char *channel)
            : m_orig(orig), m_channel(channel)
        {
        }

        ~TimestampedTeeBuf() override
        {
            flushPending();
        }

    protected:
        int_type overflow(int_type ch) override
        {
            if (traits_type::eq_int_type(ch, traits_type::eof()))
            {
                return traits_type::not_eof(ch);
            }
            const char c = static_cast<char>(ch);
            auto &buf = threadLineBuf();
            if (c == '\n')
            {
                if (!buf.empty() && buf.back() == '\r')
                {
                    buf.pop_back();
                }
                writeRawLine(m_channel, buf, m_orig);
                buf.clear();
            }
            else
            {
                buf.push_back(c);
            }
            return ch;
        }

        std::streamsize xsputn(const char *s, std::streamsize count) override
        {
            auto &buf = threadLineBuf();
            for (std::streamsize i = 0; i < count; ++i)
            {
                const char c = s[i];
                if (c == '\n')
                {
                    if (!buf.empty() && buf.back() == '\r')
                    {
                        buf.pop_back();
                    }
                    writeRawLine(m_channel, buf, m_orig);
                    buf.clear();
                }
                else
                {
                    buf.push_back(c);
                }
            }
            return count;
        }

        int sync() override
        {
            // Do not split partial lines on std::cerr unitbuf flushes; only flush on '\n' or destruction.
            if (m_orig)
            {
                m_orig->pubsync();
            }
            return 0;
        }

    private:
        std::string &threadLineBuf()
        {
            // Separate thread-local buffers for OUT vs ERR
            static thread_local std::string outBuf;
            static thread_local std::string errBuf;
            return (m_channel[0] == 'E') ? errBuf : outBuf;
        }

        void flushPending()
        {
            auto &buf = threadLineBuf();
            if (!buf.empty())
            {
                if (buf.back() == '\r')
                {
                    buf.pop_back();
                }
                writeRawLine(m_channel, buf, m_orig);
                buf.clear();
            }
        }

        std::streambuf *m_orig = nullptr;
        const char *m_channel = "OUT";
    };

#ifdef _WIN32
    inline LONG WINAPI sehCrashHandler(EXCEPTION_POINTERS *ep)
    {
        char buf[512];
        const DWORD code = ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionCode : 0;
        const void *addr = ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionAddress : nullptr;
        std::snprintf(buf, sizeof(buf),
                      "FATAL WINDOWS EXCEPTION code=0x%08lX at RIP=%p",
                      static_cast<unsigned long>(code), addr);
        logDirect("CRASH", buf);

        if (ep && ep->ExceptionRecord && code == EXCEPTION_ACCESS_VIOLATION && ep->ExceptionRecord->NumberParameters >= 2)
        {
            const ULONG_PTR rw = ep->ExceptionRecord->ExceptionInformation[0];
            const ULONG_PTR faultAddr = ep->ExceptionRecord->ExceptionInformation[1];
            std::snprintf(buf, sizeof(buf),
                          "ACCESS_VIOLATION (%s) at address=0x%016llX",
                          rw == 0 ? "READ" : (rw == 1 ? "WRITE" : "EXEC"),
                          static_cast<unsigned long long>(faultAddr));
            logDirect("CRASH", buf);
        }

        if (ep && ep->ContextRecord)
        {
            const auto *c = ep->ContextRecord;
            std::snprintf(buf, sizeof(buf),
                          "REGS: RIP=0x%016llX RSP=0x%016llX RBP=0x%016llX RAX=0x%016llX RBX=0x%016llX RCX=0x%016llX RDX=0x%016llX",
                          static_cast<unsigned long long>(c->Rip),
                          static_cast<unsigned long long>(c->Rsp),
                          static_cast<unsigned long long>(c->Rbp),
                          static_cast<unsigned long long>(c->Rax),
                          static_cast<unsigned long long>(c->Rbx),
                          static_cast<unsigned long long>(c->Rcx),
                          static_cast<unsigned long long>(c->Rdx));
            logDirect("CRASH", buf);
        }

        return EXCEPTION_EXECUTE_HANDLER;
    }
#endif

    inline void initialize(const std::filesystem::path &logDir)
    {
        (void)bootTime();
        std::error_code ec;
        std::filesystem::create_directories(logDir, ec);

        const auto now = std::chrono::system_clock::now();
        const std::time_t tt = std::chrono::system_clock::to_time_t(now);
        std::tm localTm{};
#ifdef _WIN32
        localtime_s(&localTm, &tt);
#else
        localtime_r(&tt, &localTm);
#endif
        char stamp[64];
        std::snprintf(stamp, sizeof(stamp), "pmw2_%04d%02d%02d_%02d%02d%02d.log",
                      localTm.tm_year + 1900, localTm.tm_mon + 1, localTm.tm_mday,
                      localTm.tm_hour, localTm.tm_min, localTm.tm_sec);

        archivePathStr() = (logDir / stamp).string();
        latestPathStr() = (logDir / "pmw2_latest.log").string();

        archiveFile() = std::fopen(archivePathStr().c_str(), "wb");
        latestFile() = std::fopen(latestPathStr().c_str(), "wb");

        static TimestampedTeeBuf coutTee(std::cout.rdbuf(), "OUT");
        static TimestampedTeeBuf cerrTee(std::cerr.rdbuf(), "ERR");
        std::cout.rdbuf(&coutTee);
        std::cerr.rdbuf(&cerrTee);

#ifdef _WIN32
        SetUnhandledExceptionFilter(sehCrashHandler);
#endif

        std::cout << "======================================================================" << std::endl;
        std::cout << "[LOGGER] Millisecond precision logger initialized" << std::endl;
        std::cout << "[LOGGER] Archive log: " << archivePathStr() << std::endl;
        std::cout << "[LOGGER] Latest  log: " << latestPathStr() << std::endl;
        std::cout << "======================================================================" << std::endl;
    }
}
