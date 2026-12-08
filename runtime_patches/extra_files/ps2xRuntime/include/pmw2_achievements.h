#pragma once

#include <cstdint>
#include <string>

namespace pmw2_achievements
{
    void init(uint8_t *rdram, uint32_t rdramSize);
    void frame();
    void shutdown();

    void onLevelChanged(int levelId, bool isBonus);
    void onLevelWon(uint8_t *rdram, int levelId);
    void onGameWon();
    void onSaveLoaded();
    void onMazeCompleted(int levelId);
    void onCheatOrMod(const char *reason);

    bool isConnected();
    bool isCasualMode();
    std::string currentPresence();
}
