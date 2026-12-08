#include "pmw2_achievements.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>

#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
#include "rl_achievements.h"
#endif

namespace pmw2_achievements
{
    namespace
    {
        struct LevelMeta
        {
            int id;
            const char *arch;
            const char *displayName;
            const char *worldName;
        };

        // Verified against SCES_508.88 level table at 0x0037B290 (stride 0x1C)
        constexpr LevelMeta kLevelMeta[] = {
            {1, "title", "Title Screen", "Main Menu"},
            {2, "mape", "Pac-Village", "Hub"},
            {5, "arcadine", "Pac-Arcade", "Arcade"},
            {6, "maze1be", "Forest Maze 1", "3D Maze"},
            {7, "maze1ce", "Forest Maze 2", "3D Maze"},
            {8, "maze2ae", "Tree Tops Maze 1", "3D Maze"},
            {9, "maze2be", "Tree Tops Maze 2", "3D Maze"},
            {10, "maze2ce", "Tree Tops Maze 3", "3D Maze"},
            {11, "maze3ae", "Snow Mountain Maze 1", "3D Maze"},
            {12, "maze3be", "Snow Mountain Maze 2", "3D Maze"},
            {13, "maze3ce", "Snow Mountain Maze 3", "3D Maze"},
            {14, "maze4ae", "Volcano Maze 1", "3D Maze"},
            {15, "maze4be", "Volcano Maze 2", "3D Maze"},
            {16, "maze4ce", "Volcano Maze 3", "3D Maze"},
            {17, "maze5ae", "Ocean Maze 1", "3D Maze"},
            {18, "maze5be", "Ocean Maze 2", "3D Maze"},
            {19, "maze6ae", "Ghost Island Maze 1", "3D Maze"},
            {20, "maze6ce", "Ghost Island Maze 2", "3D Maze"},
            {21, "fores1ae", "Pac-Village Meadow (Bonus)", "Forest"},
            {22, "snow1ae", "Avalanche Alley (Bonus)", "Snow Mountain"},
            {23, "snow3ae", "Blade Mountain (Bonus)", "Snow Mountain"},
            {24, "ocean3ae", "Scuba Duba (Bonus)", "Ocean"},
            {25, "ocean4ae", "Shark Attack (Bonus)", "Ocean"},
            {26, "forest1e", "The Bear Basics", "Forest"},
            {27, "forest2e", "Canyon Chaos", "Forest"},
            {28, "forest3e", "Pac-Dot Pond", "Forest"},
            {29, "forest4e", "Blinky's Killer Frog", "Forest Boss"},
            {30, "trees1e", "B-Doing Woods", "Tree Tops"},
            {31, "trees2e", "Treewood Forest", "Tree Tops"},
            {32, "trees3e", "Butane Pain", "Tree Tops"},
            {33, "trees4e", "Inky's Blade-O-Matic", "Tree Tops Boss"},
            {34, "snow1e", "Ice River Run", "Snow Mountain"},
            {35, "snow2e", "Avalanche Alley", "Snow Mountain"},
            {36, "snow3e", "Blade Mountain", "Snow Mountain"},
            {37, "snow4e", "Pinky's Revenge", "Snow Mountain Boss"},
            {38, "lava1e", "Into the Volcano", "Volcano"},
            {39, "lava2e", "Volcanic Panic", "Volcano"},
            {40, "lava3e", "Magma Opus", "Volcano"},
            {41, "lava4e", "Clyde in the Caldera", "Volcano Boss"},
            {42, "ocean1e", "Scuba Duba", "Ocean"},
            {43, "ocean2e", "Shark Attack", "Ocean"},
            {44, "ocean3e", "Yellow Pac-Marine", "Ocean"},
            {45, "ocean4e", "Whale on a Sub", "Ocean Boss"},
            {46, "ghost1e", "Ghost Bayou", "Ghost Island"},
            {47, "ghost2e", "Haunted Boardwalk", "Ghost Island"},
            {48, "ghost3e", "Night Crawling", "Ghost Island"},
            {49, "ghost4e", "Spooky's Showdown", "Final Boss"},
        };

        const LevelMeta *findLevelMeta(int levelId)
        {
            for (const auto &m : kLevelMeta)
            {
                if (m.id == levelId)
                    return &m;
            }
            return nullptr;
        }

        uint8_t *g_rdram = nullptr;
        uint32_t g_rdramSize = 0u;
        std::atomic<bool> g_initialized{false};
        std::atomic<bool> g_connected{false};
        std::atomic<bool> g_casualMode{false};
        std::atomic<bool> g_loggedOnce{false};
        std::mutex g_presenceMutex;
        std::string g_presenceText{"Main Menu"};

        void setPresenceText(const char *txt)
        {
            std::lock_guard<std::mutex> lock(g_presenceMutex);
            g_presenceText = (txt && txt[0] != '\0') ? txt : "Pac-Land";
        }

        constexpr uint32_t kLevelStatsBase = 0x004AF7F0u;
        constexpr uint32_t kLevelStatsStride = 0x88u;
        constexpr uint32_t kLevelStatsBeatenOffset = 0x04u;
        constexpr uint32_t kLevelStatsPercentOffset = 0x78u;

        uint32_t readGuestU32(const uint8_t *rdram, uint32_t addr)
        {
            if (!rdram || g_rdramSize < 4u)
                return 0u;
            const uint32_t phys = addr & 0x1FFFFFFFu;
            if (phys > g_rdramSize - 4u)
                return 0u;
            uint32_t val = 0u;
            std::memcpy(&val, rdram + phys, sizeof(val));
            return val;
        }

#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
        uint32_t readRdramForAchievements(uint32_t address, uint8_t *buffer, uint32_t numBytes, void *ud)
        {
            auto *ram = static_cast<const uint8_t *>(ud);
            if (!ram || !buffer || numBytes == 0u || g_rdramSize == 0u)
                return 0u;
            const uint32_t phys = address & 0x1FFFFFFFu;
            if (phys >= g_rdramSize || numBytes > g_rdramSize - phys)
                return 0u;
            std::memcpy(buffer, ram + phys, numBytes);
            return numBytes;
        }
#endif

        void checkWorldAndMasteryProgress(uint8_t *rdram)
        {
#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
            if (!rdram || !g_initialized.load(std::memory_order_acquire))
                return;

            struct WorldRange
            {
                int firstId;
                int lastId;
                const char *eventName;
            };
            constexpr WorldRange kWorlds[] = {
                {26, 29, "clear_world_forest"},
                {30, 33, "clear_world_trees"},
                {34, 37, "clear_world_snow"},
                {38, 41, "clear_world_lava"},
                {42, 45, "clear_world_ocean"},
                {46, 49, "clear_world_ghost"},
            };

            bool all24Beaten = true;
            bool all24Complete100 = true;

            for (const auto &w : kWorlds)
            {
                bool worldBeaten = true;
                for (int id = w.firstId; id <= w.lastId; ++id)
                {
                    const uint32_t entry = kLevelStatsBase + static_cast<uint32_t>(id) * kLevelStatsStride;
                    const uint32_t beaten = readGuestU32(rdram, entry + kLevelStatsBeatenOffset);
                    const uint32_t pct = readGuestU32(rdram, entry + kLevelStatsPercentOffset);
                    if (beaten == 0u)
                    {
                        worldBeaten = false;
                        all24Beaten = false;
                    }
                    if (pct < 100u)
                    {
                        all24Complete100 = false;
                    }
                }
                if (worldBeaten)
                {
                    rl_ach_event(w.eventName);
                }
            }

            if (all24Beaten)
            {
                rl_ach_event("all_campaign_levels_beaten");
            }
            if (all24Complete100)
            {
                rl_ach_event("master_100pct");
            }
#else
            (void)rdram;
#endif
        }
    } // namespace

    void init(uint8_t *rdram, uint32_t rdramSize)
    {
        if (g_initialized.exchange(true, std::memory_order_acq_rel))
            return;

        g_rdram = rdram;
        g_rdramSize = rdramSize;

#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
        rl_ach_set_info("pmw2-pc-port", "1.2.0");
        const int connected = rl_ach_init("ps2", readRdramForAchievements, rdram);
        g_connected.store(connected != 0, std::memory_order_release);

        const char *testEnv = std::getenv("RL_ACH_TEST");
        if (connected != 0 || (testEnv && testEnv[0] != '\0'))
        {
            if (!g_loggedOnce.exchange(true, std::memory_order_acq_rel))
            {
                std::fprintf(stderr,
                             "[pmw2:ach] RecompAchievements initialized (connected=%d, test_mode=%d, rdram=%u bytes)\n",
                             connected,
                             (testEnv && testEnv[0] != '\0') ? 1 : 0,
                             rdramSize);
                std::fflush(stderr);
            }
        }
#endif
    }

    void frame()
    {
#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
        if (!g_initialized.load(std::memory_order_acquire))
            return;
        rl_ach_frame();
        g_connected.store(rl_ach_connected() != 0, std::memory_order_release);
#endif
    }

    void shutdown()
    {
        if (!g_initialized.exchange(false, std::memory_order_acq_rel))
            return;
#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
        rl_ach_shutdown();
#endif
        g_connected.store(false, std::memory_order_release);
        g_rdram = nullptr;
        g_rdramSize = 0u;
    }

    void onLevelChanged(int levelId, bool isBonus)
    {
#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
        if (!g_initialized.load(std::memory_order_acquire))
            return;
        if (const LevelMeta *meta = findLevelMeta(levelId))
        {
            char buf[160];
            if (isBonus)
            {
                std::snprintf(buf, sizeof(buf), "%s - %s (Bonus)", meta->worldName, meta->displayName);
            }
            else
            {
                std::snprintf(buf, sizeof(buf), "%s - %s", meta->worldName, meta->displayName);
            }
            setPresenceText(buf);
            rl_ach_presence(buf);
        }
        else if (levelId >= 0)
        {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "Exploring Pac-Land (Stage %d)", levelId);
            setPresenceText(buf);
            rl_ach_presence(buf);
        }
#else
        (void)levelId;
        (void)isBonus;
#endif
    }

    void onLevelWon(uint8_t *rdram, int levelId)
    {
#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
        if (!g_initialized.load(std::memory_order_acquire))
            return;

        // Boss-specific milestones use dedicated beat_* events; regular campaign levels (26..48 non-boss) use win_<arch>.
        switch (levelId)
        {
        case 29:
            rl_ach_event("beat_blinky_frog");
            break;
        case 33:
            rl_ach_event("beat_inky_blade");
            break;
        case 37:
            rl_ach_event("beat_pinky_revenge");
            break;
        case 41:
            rl_ach_event("beat_clyde_caldera");
            break;
        case 45:
            rl_ach_event("beat_whale_sub");
            break;
        case 49:
            rl_ach_event("beat_spooky");
            break;
        default:
            if (levelId >= 26 && levelId <= 48)
            {
                if (const LevelMeta *meta = findLevelMeta(levelId))
                {
                    std::string ev = std::string("win_") + meta->arch;
                    rl_ach_event(ev.c_str());
                }
            }
            break;
        }

        // Check 100% completion on this level
        if (rdram && levelId >= 0 && levelId < 56)
        {
            const uint32_t entry = kLevelStatsBase + static_cast<uint32_t>(levelId) * kLevelStatsStride;
            const uint32_t pct = readGuestU32(rdram, entry + kLevelStatsPercentOffset);
            if (pct >= 100u)
            {
                rl_ach_event("level_100pct");
            }
        }

        checkWorldAndMasteryProgress(rdram);
#else
        (void)rdram;
        (void)levelId;
#endif
    }

    void onGameWon()
    {
#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
        if (!g_initialized.load(std::memory_order_acquire))
            return;
        rl_ach_event("beat_spooky");
        rl_ach_presence("Pac-Land Saved - Rolling Credits");
#endif
    }

    void onSaveLoaded()
    {
#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
        if (!g_initialized.load(std::memory_order_acquire))
            return;
        rl_ach_save_loaded();
#endif
    }

    void onMazeCompleted(int levelId)
    {
        (void)levelId;
#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
        if (!g_initialized.load(std::memory_order_acquire))
            return;
        rl_ach_event("maze_complete");
#endif
    }

    void onCheatOrMod(const char *reason)
    {
        g_casualMode.store(true, std::memory_order_release);
#ifdef PMW2_HAS_RECOMP_ACHIEVEMENTS
        if (!g_initialized.load(std::memory_order_acquire))
            return;
        rl_ach_casual((reason && reason[0] != '\0') ? reason : "mods");
#else
        (void)reason;
#endif
    }

    bool isConnected()
    {
        return g_connected.load(std::memory_order_acquire);
    }

    bool isCasualMode()
    {
        return g_casualMode.load(std::memory_order_acquire);
    }

    std::string currentPresence()
    {
        std::lock_guard<std::mutex> lock(g_presenceMutex);
        return g_presenceText;
    }
} // namespace pmw2_achievements
