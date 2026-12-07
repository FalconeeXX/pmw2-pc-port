#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

namespace pmw2_perf_tap
{
    struct Tap
    {
        std::atomic<bool> enabled{false};
        std::atomic<bool> recording{false};
        std::mutex mtx;

        int levelId = -1;
        std::string arch;
        int numCheckpoints = 0;
        int cpVisited = 0;
        double loadMs = 0.0;
        std::chrono::steady_clock::time_point levelStart{};

        // GL thread counters
        std::vector<double> glFrameMs;
        double glUpMs = 0.0;
        double glFbMs = 0.0;
        double glDecMs = 0.0;
        double glDrawMs = 0.0;
        uint64_t glCmds = 0;
        uint64_t glVerts = 0;
        uint64_t glDraws = 0;
        size_t glTexCache = 0;

        // Present / audio counters
        bool hasVsyncStart = false;
        uint64_t startVsync = 0;
        uint64_t lastVsync = 0;
        uint64_t hostFrames = 0;
        uint64_t startUnderruns = 0;
        uint64_t lastUnderruns = 0;
        uint64_t startAudioDrops = 0;
        uint64_t lastAudioDrops = 0;

        // EE counters
        double eeIntervalMs = 0.0;
        double eeIopMs = 0.0;
        double eeIdleMs = 0.0;
        double eePaceMs = 0.0;

        // VU counters
        double vu1BusyMs = 0.0;
        double vu1XgkMs = 0.0;
        uint64_t vu1JitCyc = 0;
        uint64_t vu1InterpCyc = 0;
        double vu0BusyMs = 0.0;
        uint64_t vu0JitCyc = 0;
        uint64_t vu0InterpCyc = 0;

        Tap()
        {
            const char *sw = std::getenv("PMW2_SWEEP_LEVELS");
            const char *csv = std::getenv("PMW2_SWEEP_CSV");
            if ((sw && sw[0] != '\0') || (csv && csv[0] != '\0'))
                enabled.store(true, std::memory_order_relaxed);
        }

        inline bool isActive() const noexcept
        {
            return recording.load(std::memory_order_relaxed);
        }

        inline bool isEnabled() const noexcept
        {
            return enabled.load(std::memory_order_relaxed);
        }

        void beginLevel(int id, const char *archName, int numCp, double loadMillis)
        {
            std::lock_guard<std::mutex> lock(mtx);
            levelId = id;
            arch = archName ? archName : "";
            numCheckpoints = numCp;
            cpVisited = 1;
            loadMs = loadMillis;
            levelStart = std::chrono::steady_clock::now();

            glFrameMs.clear();
            glFrameMs.reserve(1024);
            glUpMs = glFbMs = glDecMs = glDrawMs = 0.0;
            glCmds = glVerts = glDraws = 0;
            glTexCache = 0;

            hasVsyncStart = false;
            startVsync = lastVsync = 0;
            hostFrames = 0;
            startUnderruns = lastUnderruns = 0;
            startAudioDrops = lastAudioDrops = 0;

            eeIntervalMs = eeIopMs = eeIdleMs = eePaceMs = 0.0;
            vu1BusyMs = vu1XgkMs = vu0BusyMs = 0.0;
            vu1JitCyc = vu1InterpCyc = vu0JitCyc = vu0InterpCyc = 0;

            recording.store(true, std::memory_order_release);
            std::fprintf(stderr, "[SWEEP] START id=%d arch=%s load_ms=%.0f checkpoints=%d\n",
                         levelId, arch.c_str(), loadMs, numCheckpoints);
            std::fflush(stderr);
        }

        void noteCheckpoint(int cpIdx, const char *cpName)
        {
            std::lock_guard<std::mutex> lock(mtx);
            ++cpVisited;
            std::fprintf(stderr, "[SWEEP]   CP id=%d cp=%d/%d name=%s\n",
                         levelId, cpIdx, numCheckpoints, cpName ? cpName : "");
            std::fflush(stderr);
        }

        void recordGlFrame(double frameMs, size_t cmds, size_t verts, uint64_t drawsDelta,
                           double upMsDelta, double fbMsDelta, double decMsDelta, double drawMsDelta,
                           size_t texCache)
        {
            if (!isActive())
                return;
            std::lock_guard<std::mutex> lock(mtx);
            if (!recording.load(std::memory_order_relaxed))
                return;
            glFrameMs.push_back(frameMs);
            glCmds += cmds;
            glVerts += verts;
            glDraws += drawsDelta;
            glUpMs += upMsDelta;
            glFbMs += fbMsDelta;
            glDecMs += decMsDelta;
            glDrawMs += drawMsDelta;
            glTexCache = texCache;
        }

        void recordHostPresent(uint64_t vsyncTick, uint64_t underruns, uint64_t audioDrops)
        {
            if (!isActive())
                return;
            std::lock_guard<std::mutex> lock(mtx);
            if (!recording.load(std::memory_order_relaxed))
                return;
            if (!hasVsyncStart)
            {
                hasVsyncStart = true;
                startVsync = vsyncTick;
                startUnderruns = underruns;
                startAudioDrops = audioDrops;
            }
            lastVsync = vsyncTick;
            lastUnderruns = underruns;
            lastAudioDrops = audioDrops;
            ++hostFrames;
        }

        void recordEeSlice(double intervalMs, double iopMs, double idleMs, double paceMs)
        {
            if (!isActive())
                return;
            std::lock_guard<std::mutex> lock(mtx);
            if (!recording.load(std::memory_order_relaxed))
                return;
            eeIntervalMs += intervalMs;
            eeIopMs += iopMs;
            eeIdleMs += idleMs;
            eePaceMs += paceMs;
        }

        void recordVuSlice(int unit, double busyMs, double xgkMs, uint64_t jitCyc, uint64_t interpCyc)
        {
            if (!isActive())
                return;
            std::lock_guard<std::mutex> lock(mtx);
            if (!recording.load(std::memory_order_relaxed))
                return;
            if (unit == 1)
            {
                vu1BusyMs += busyMs;
                vu1XgkMs += xgkMs;
                vu1JitCyc += jitCyc;
                vu1InterpCyc += interpCyc;
            }
            else
            {
                vu0BusyMs += busyMs;
                vu0JitCyc += jitCyc;
                vu0InterpCyc += interpCyc;
            }
        }

        void finishLevel(const char *status)
        {
            recording.store(false, std::memory_order_release);
            std::lock_guard<std::mutex> lock(mtx);

            const double wallS = std::max(0.001,
                std::chrono::duration<double>(std::chrono::steady_clock::now() - levelStart).count());
            const size_t nFrames = glFrameMs.size();
            double avgMs = 0.0, p95Ms = 0.0, maxMs = 0.0;
            uint64_t gt16 = 0, gt20 = 0;
            if (nFrames > 0)
            {
                std::vector<double> sorted = glFrameMs;
                std::sort(sorted.begin(), sorted.end());
                double sum = 0.0;
                for (double v : sorted)
                {
                    sum += v;
                    if (v > 16.67) ++gt16;
                    if (v > 20.00) ++gt20;
                }
                avgMs = sum / static_cast<double>(nFrames);
                p95Ms = sorted[std::min(nFrames - 1, static_cast<size_t>(nFrames * 95 / 100))];
                maxMs = sorted.back();
            }

            const double denomF = nFrames ? static_cast<double>(nFrames) : 1.0;
            const double cmdsF = static_cast<double>(glCmds) / denomF;
            const double drawsF = static_cast<double>(glDraws) / denomF;
            const double vertsF = static_cast<double>(glVerts) / denomF;
            const double upF = glUpMs / denomF;
            const double decF = glDecMs / denomF;
            const double drawF = glDrawMs / denomF;

            const double guestVps = hasVsyncStart ? (static_cast<double>(lastVsync - startVsync) / wallS) : 0.0;
            const double hostFps = static_cast<double>(hostFrames) / wallS;
            const uint64_t audUnd = hasVsyncStart ? (lastUnderruns - startUnderruns) : 0;
            const uint64_t audDrop = hasVsyncStart ? (lastAudioDrops - startAudioDrops) : 0;

            const double eeIdlePct = eeIntervalMs > 1.0 ? (100.0 * eeIdleMs / eeIntervalMs) : 0.0;
            const double eeIopPct = eeIntervalMs > 1.0 ? (100.0 * eeIopMs / eeIntervalMs) : 0.0;
            const double vu1BusyPct = 100.0 * vu1BusyMs / (wallS * 1000.0);
            const double vu1XgkPct = 100.0 * vu1XgkMs / (wallS * 1000.0);
            const uint64_t vu1Tot = vu1JitCyc + vu1InterpCyc;
            const double vu1JitPct = vu1Tot ? (100.0 * static_cast<double>(vu1JitCyc) / static_cast<double>(vu1Tot)) : 100.0;
            const double vu0BusyPct = 100.0 * vu0BusyMs / (wallS * 1000.0);

            std::fprintf(stderr,
                "[SWEEP] DONE id=%d arch=%s status=%s load=%.0fms wall=%.1fs cp=%d/%d "
                "vps=%.1f fps=%.1f gl(avg=%.2f p95=%.2f max=%.2f >20=%llu cmds=%.0f draws=%.0f verts=%.0f tex=%zu up=%.2f dec=%.2f drw=%.2f) "
                "ee(idle=%.1f%% iop=%.1f%%) vu1(busy=%.1f%% xgk=%.1f%% jit=%.1f%%) vu0=%.1f%% aud(und=%llu drop=%llu)\n",
                levelId, arch.c_str(), status ? status : "OK", loadMs, wallS, cpVisited, numCheckpoints,
                guestVps, hostFps, avgMs, p95Ms, maxMs, static_cast<unsigned long long>(gt20),
                cmdsF, drawsF, vertsF, glTexCache, upF, decF, drawF,
                eeIdlePct, eeIopPct, vu1BusyPct, vu1XgkPct, vu1JitPct, vu0BusyPct,
                static_cast<unsigned long long>(audUnd), static_cast<unsigned long long>(audDrop));
            std::fflush(stderr);

            const char *csvEnv = std::getenv("PMW2_SWEEP_CSV");
            std::filesystem::path csvPath = (csvEnv && csvEnv[0] != '\0')
                ? std::filesystem::path(csvEnv)
                : (std::filesystem::current_path() / "logs" / "pmw2_sweep_perf.csv");
            std::error_code ec;
            std::filesystem::create_directories(csvPath.parent_path(), ec);
            const bool needHeader = !std::filesystem::exists(csvPath, ec) || std::filesystem::file_size(csvPath, ec) == 0;
            std::ofstream out(csvPath, std::ios::app);
            if (out.is_open())
            {
                if (needHeader)
                {
                    out << "id,arch,status,load_ms,wall_s,cp_visited,cp_total,gl_frames,guest_vps,host_fps,"
                           "gl_avg_ms,gl_p95_ms,gl_max_ms,gl_gt16,gl_gt20,cmds_f,draws_f,verts_f,tex_cache,"
                           "up_ms_f,dec_ms_f,draw_ms_f,ee_idle_pct,ee_iop_pct,vu1_busy_pct,vu1_xgk_pct,vu1_jit_pct,"
                           "vu0_busy_pct,aud_underruns,aud_drops\n";
                }
                char row[1024];
                std::snprintf(row, sizeof(row),
                    "%d,%s,%s,%.1f,%.2f,%d,%d,%zu,%.2f,%.2f,"
                    "%.3f,%.3f,%.3f,%llu,%llu,%.1f,%.1f,%.1f,%zu,"
                    "%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f,"
                    "%.2f,%llu,%llu\n",
                    levelId, arch.c_str(), status ? status : "OK", loadMs, wallS, cpVisited, numCheckpoints, nFrames,
                    guestVps, hostFps, avgMs, p95Ms, maxMs,
                    static_cast<unsigned long long>(gt16), static_cast<unsigned long long>(gt20),
                    cmdsF, drawsF, vertsF, glTexCache, upF, decF, drawF,
                    eeIdlePct, eeIopPct, vu1BusyPct, vu1XgkPct, vu1JitPct, vu0BusyPct,
                    static_cast<unsigned long long>(audUnd), static_cast<unsigned long long>(audDrop));
                out << row;
                out.flush();
            }
        }
    };

    inline Tap &tap()
    {
        static Tap instance;
        return instance;
    }
} // namespace pmw2_perf_tap
