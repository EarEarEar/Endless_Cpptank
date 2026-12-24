#pragma once

#include <cstdlib>
#include "data_format.h"

namespace CppCLRWinFormsProject
{
class StageController
{
public:
    static constexpr int ObstacleCapacity = 20;
    using Obstacles = enemy_profile[ObstacleCapacity];

    System::Int64 CurrentStage() const { return currentStage; }
    int ObstacleCount() const { return obstacleCount; }
    bool IsBossPhase() const { return bossPhase; }
    bool IsBlackBossBlock() const { return nightBlock; }
    bool IsNightSuppressed() const { return nightSuppressed; }
    bool HasQueuedThermal() const { return thermalQueued; }
    void RestoreThermalQueue(bool queued) { thermalQueued = queued; }

    bool IsDark() const
    {
        return nightBlock && !bossPhase && !nightSuppressed;
    }

    bool CanUseThermal() const
    {
        return nightBlock && !bossPhase ? !nightSuppressed : !thermalQueued;
    }

    bool ApplyThermal()
    {
        if (!CanUseThermal())
            return false; 

        if (nightBlock && !bossPhase)
			nightSuppressed = true; //立即生效
        else
			thermalQueued = true; //預約thermal，等到下一個黑夜階段才會生效
        return true;
    }

    void StartRun(System::Int64 now, Obstacles& obstacles)
    {
        BeginBlock(1, now, obstacles);
    }

    void AdvanceAfterBoss(System::Int64 now, Obstacles& obstacles)
    {
        BeginBlock(firstStageInBlock + StagesPerBlock, now, obstacles);
    }

    // Returns true only on the update that starts a boss phase.
    bool Update(System::Int64 now, Obstacles& obstacles)
    {
        if (bossPhase)
            return false;

		const System::Int64 elapsed = now - blockStartedAtMs; //這個block已經過了多久
        if (elapsed >= StageDurationMs * StagesPerBlock) //check boss time
        {
            currentStage = firstStageInBlock + StagesPerBlock - 1;
            for (int i = 0; i < obstacleCount; ++i)
                obstacles[i].enable = false;
            obstacleCount = 0;
            bossPhase = true;
            return true;
        }

        const int stageInBlock = 1 + static_cast<int>(elapsed / StageDurationMs); //1234
        const System::Int64 nextStage = firstStageInBlock + stageInBlock - 1;
        if (nextStage > currentStage) //check stage
        {
            const int previousCount = obstacleCount;
            currentStage = nextStage;
            obstacleCount = ObstaclesPerStage * stageInBlock;
			for (int i = previousCount; i < obstacleCount; ++i) //不會動到已經生成的obstacle
                SpawnObstacle(obstacles[i], i);
        }

        for (int i = 0; i < obstacleCount; ++i)
        {
            if (obstacles[i].enable)
                continue;

            if (respawnAtMs[i] < 0)
                respawnAtMs[i] = now + RespawnDelayMs;
            else if (now >= respawnAtMs[i])
                SpawnObstacle(obstacles[i], i);
        }
        return false;
    }

private:
    static constexpr int StagesPerCycle = 8;
    static constexpr int StagesPerBlock = 4;
    static constexpr int ObstaclesPerStage = 5;
    static constexpr int StageDurationMs = 20000;
    static constexpr int RespawnDelayMs = 3000;

    static_assert(StagesPerBlock * ObstaclesPerStage == ObstacleCapacity,
        "The obstacle array must fit a full block.");

    System::Int64 currentStage = 0;
    System::Int64 firstStageInBlock = 0;
    System::Int64 blockStartedAtMs = 0;
    System::Int64 respawnAtMs[ObstacleCapacity]{};
    int obstacleCount = 0;
    bool bossPhase = false;
    bool nightBlock = false;
    bool nightSuppressed = false;
    bool thermalQueued = false;

    void BeginBlock(System::Int64 firstStage, System::Int64 now, Obstacles& obstacles)
    {
        firstStageInBlock = firstStage;
        currentStage = firstStage;
        blockStartedAtMs = now;
        bossPhase = false;
        obstacleCount = ObstaclesPerStage;
        nightBlock = (firstStage - 1) % StagesPerCycle >= StagesPerBlock;
        nightSuppressed = nightBlock && thermalQueued;
        if (nightSuppressed)
            thermalQueued = false;

        for (int i = 0; i < ObstacleCapacity; ++i)
        {
            obstacles[i].enable = false;
            respawnAtMs[i] = -1;
        }

        for (int i = 0; i < obstacleCount; ++i)
            SpawnObstacle(obstacles[i], i);
    }

    void SpawnObstacle(enemy_profile& obstacle, int index)
    {
        const int minX = -100;
        const int maxX = 460;
        const int minY = -260;
        const int maxY = 300;

        float x = static_cast<float>(minX + std::rand() % (maxX - minX + 1));
        float y = static_cast<float>(minY + std::rand() % (maxY - minY + 1));
        float vx = static_cast<float>(std::rand() % 11 - 5);
        float vy = static_cast<float>(std::rand() % 11 - 5);

        switch (std::rand() % 4)
        {
        case 0: x = minX; vx = 10.0f;  break;
        case 1: x = maxX; vx = -10.0f; break;
        case 2: y = minY; vy = 10.0f;  break;
        case 3: y = maxY; vy = -10.0f; break;
        }

        obstacle.pos.X = x;
        obstacle.pos.Y = y;
        obstacle.V.Vx = 2.0f * vx;
        obstacle.V.Vy = 2.0f * vy;
        obstacle.point.HP = 20.0f;
        obstacle.width = 20;
        obstacle.hp_counter = 0;
        obstacle.enable = true;
        respawnAtMs[index] = -1;
    }
};
}

