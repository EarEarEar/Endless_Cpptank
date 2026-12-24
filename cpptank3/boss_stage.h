#pragma once

#include <cmath>
#include <cstdlib>
#include "data_format.h"
#include "black_tank_attack.h"

namespace CppCLRWinFormsProject
{
class Boss
{
public:
    bool IsActive() const { return bossActive; }
    bool IsDefeating() const { return bossDefeating; }
    bool IsDefeated() const { return bossActive && attacker.point.HP <= 0.0f; }

    bool FinishDefeat(System::Int64 now)
    {
        if (!bossDefeating || now < bossDefeatEndsAt)
            return false;
        bossDefeating = false;
        return true;
    }

    bool HitBy(weapon_profile& bullet)
    {
        if (!bossActive || !attacker.enable || !bullet.enable)
            return false;
        const float dx = bullet.pos.X - attacker.pos.X;
        const float dy = bullet.pos.Y - attacker.pos.Y;
        if (dx * dx + dy * dy >= attacker.width * attacker.width)
            return false;
        bullet.enable = false;
        attacker.point.HP -= bullet.point.HP;
        if (attacker.point.HP > 0.0f)
            return false;
        attacker.enable = false;
        return true;
    }

    static constexpr int ExplosionDurationMs = 850;

    void Reset(bool blackTank)
    {
        isBlack = blackTank;
        bossActive = false;
        bossEntryStartedMs = 0;
        bossDefeating = false;
        bossDefeatEndsAt = 0;

        attacker.enable = false;
        attacker.pos.X = 200.0f;
        attacker.pos.Y = -365.0f;
        attacker.point.HP = isBlack ? 100.0f : 50.0f;
        attacker.width = BossDiameter / 2;
        for (BossShot& shot : bossShots)
            shot = {};
    }

    void BeginEntry(System::Int64 now)
    {
        bossEntryStartedMs = now;
        attacker.enable = true;
    }

    void UpdateEntry(System::Int64 now, const profile& tank_profile)
    {
        if (!attacker.enable || bossActive)
            return;

        const float t = System::Math::Min(
            1.0f, static_cast<float>(now - bossEntryStartedMs) / 2000.0f);
        const float progress = t * t * (3.0f - 2.0f * t);
        attacker.pos.Y = -365.0f + 155.0f * progress;
        FacePlayer(tank_profile);

        if (t >= 1.0f)
        {
            bossActive = true;
            if (isBlack)
            {
                lastBossTickAt = now;
                blackAttack.Start(now);
            }
            else
            {
                StartBossAttacks(now);
            }
        }
    }

    int UpdateCombat(System::Int64 now, profile& tank_profile, enemy_profile* obs,
        int obstacleLimit, int spriteSize, System::Action<int>^ destroyObstacle)
    {
        const float step = System::Math::Min(
            0.05f, static_cast<float>(now - lastBossTickAt) / 1000.0f);

        lastBossTickAt = now;
        if (isBlack)
        {
            blackAttack.Update(now, step, attacker, tank_profile);
            return obstacleLimit;
        }

        FacePlayer(tank_profile);

        UpdateBossShots(now, step, tank_profile);
        MoveBossFormation(step, obs, obstacleLimit, spriteSize, destroyObstacle);

        if (now >= nextBossShotAt)
        {
            if (attacker.point.HP > 25.0f)
            {
                FireBossShot(true, now);
                nextBossShotAt = now + 4000;
            }
            else
            {
                if (burstRemaining == 0)
                    burstRemaining = 30;

                FireBossShot(false, now);
                --burstRemaining;
                nextBossShotAt = now + (burstRemaining > 0 ? 120 : 2500);
            }
        }

        if (nextFormationAt < 0)
        {
            bool formationStillAlive = false;

            for (int i = 0; i < obstacleLimit; ++i)
            {
                if (obs[i].enable == 1)
                {
                    formationStillAlive = true;
                    break;
                }
            }

            if (!formationStillAlive)
                nextFormationAt = now + FormationBreakMs;
        }
        else if (now >= nextFormationAt)
        {
            obstacleLimit = SpawnBossFormation(obs, spriteSize);
            nextFormationAt = -1;  // 這一波還在場上，等清場才排下一波。
        }

        return obstacleLimit;
    }

    void BeginDefeat(System::Int64 now, enemy_profile* obs, int obstacleLimit,
        cli::array<System::Drawing::PointF>^ explosionCenters,
        cli::array<System::Int64>^ explosionEnds)
    {
        bossDefeating = true;
        bossActive = false;

        for (int i = 0; i < 96; ++i)
            bossShots[i].active = false;

        // 直接清場，保留爆炸欄位給 Boss 的演出。
        for (int i = 0; i < obstacleLimit; ++i)
            obs[i].enable = 0;

        for (int i = 0; i < explosionEnds->Length; ++i)
            explosionEnds[i] = 0;

        const float offsetsX[] = { -19, 18, -12, 21, -22, 10, 0 };
        const float offsetsY[] = { 9, -8, -17, 12,  -7, 20, 0 };
        const int delays[] = { 0, 280, 570, 900, 1250, 1650, 2150 };

        for (int i = 0; i < 7; ++i)
        {
            explosionCenters[i] = System::Drawing::PointF(
                attacker.pos.X + offsetsX[i],
                attacker.pos.Y + offsetsY[i]);

            explosionEnds[i] = now + delays[i] + ExplosionDurationMs;
        }

        bossDefeatEndsAt = now + delays[6] + ExplosionDurationMs + 300;
    }

    void Draw(System::Drawing::Graphics^ graphics, System::Drawing::Pen^ outline,
        int shiftX, int shiftY, int resolution, int yOffset) const
    {
        using namespace System::Drawing;
        if (attacker.enable || bossDefeating)
        {
            const int size = BossDiameter / resolution;
            const int x = shiftX + static_cast<int>(attacker.pos.X / resolution);
            const int y = shiftY - static_cast<int>((attacker.pos.Y + yOffset) / resolution);
            const int dirX = static_cast<int>(40 * cos(attacker.pos.Theta));
            const int dirY = static_cast<int>(40 * sin(attacker.pos.Theta));
            if (isBlack)
            {
                if (bossActive)
                    blackAttack.Draw(graphics, attacker, shiftX, shiftY, resolution, yOffset);
                graphics->FillEllipse(Brushes::Black, x - size / 2, y - size / 2, size, size);
                outline = Pens::SlateGray;
            }
            graphics->DrawEllipse(outline, x - size / 2, y - size / 2, size, size);
            graphics->DrawLine(outline, x, y, x + dirX, y - dirY);

            if (bossActive)
            {
                const int barX = x - 25;
                const int barY = y - size / 2 - 18;
                const float ratio = System::Math::Max(
                    0.0f, System::Math::Min(1.0f, attacker.point.HP / (isBlack ? 100.0f : 50.0f)));
                graphics->FillRectangle(Brushes::Gray, barX, barY, 50, 6);
                graphics->FillRectangle(Brushes::LimeGreen, barX, barY,
                    static_cast<int>(50 * ratio), 6);
                graphics->DrawRectangle(Pens::Black, barX, barY, 50, 6);
            }
        }

        if (!bossActive)
            return;

        for (const BossShot& shot : bossShots)
        {
            if (!shot.active)
                continue;

            const float radius = shot.radius / resolution;
            const float x = shiftX + shot.x / resolution;
            const float y = shiftY - (shot.y + yOffset) / resolution;
            graphics->FillEllipse(shot.split ? Brushes::DarkOrange : Brushes::Red,
                x - radius, y - radius, 2.0f * radius, 2.0f * radius);
        }
    }

private:
    struct BossShot
    {
        bool active;
        bool split;
        float x;
        float y;
        float vx;
        float vy;
        float radius;
        float damage;
        System::Int64 endsAt;
    };

    static constexpr int BossDiameter = 60;
    static constexpr int FormationBreakMs = 5000;
    attacker_profile attacker{};
    BlackTankAttack blackAttack;
    bool isBlack = false;
    BossShot bossShots[96]{};
    bool bossActive = false;
    bool bossDefeating = false;
    System::Int64 bossEntryStartedMs = 0;
    System::Int64 bossDefeatEndsAt = 0;
    System::Int64 nextBossShotAt = 0;
    System::Int64 nextFormationAt = 0;
    System::Int64 lastBossTickAt = 0;
    int burstRemaining = 0;

    void FacePlayer(const profile& tank_profile)
    {
        const float dx = tank_profile.pos.X - attacker.pos.X;
        const float dy = tank_profile.pos.Y - attacker.pos.Y;

        if (dx != 0.0f || dy != 0.0f)
            attacker.pos.Theta = atan2(dy, dx);
    }

    void StartBossAttacks(System::Int64 now)
    {
        for (int i = 0; i < 96; ++i)
            bossShots[i] = {};

        burstRemaining = 0;
        lastBossTickAt = now;
        nextBossShotAt = now + 1000;
        nextFormationAt = now + 12000;
    }

    void SpawnBossShot(float x, float y, float angle, bool split, System::Int64 now)
    {
        for (int i = 0; i < 96; ++i)
        {
            if (bossShots[i].active)
                continue;

            const float speed = split ? 120.0f : 200.0f;
            BossShot& shot = bossShots[i];
            shot.active = true;
            shot.split = split;
            shot.x = x;
            shot.y = y;
            shot.vx = speed * cos(angle);
            shot.vy = speed * sin(angle);
            shot.radius = split ? 19.0f : 5.0f;
            shot.damage = split ? 30.0f : 6.0f;
            shot.endsAt = now + (split ? 1100 : 4000);
            return;
        }
    }

    void FireBossShot(bool split, System::Int64 now)
    {
        const float angle = attacker.pos.Theta;
        const float muzzle = BossDiameter * 0.5f + 10.0f;

        SpawnBossShot(
            attacker.pos.X + muzzle * cos(angle),
            attacker.pos.Y + muzzle * sin(angle),
            angle, split, now);
    }

    void UpdateBossShots(System::Int64 now, float step, profile& tank_profile)
    {
        for (int i = 0; i < 96; ++i)
        {
            BossShot& shot = bossShots[i];
            if (!shot.active)
                continue;

            shot.x += shot.vx * step;
            shot.y += shot.vy * step;

            if (shot.split)
            {
                // 大型彈若碰到牆，就在框內等到分裂時間。
                shot.x = System::Math::Max(-81.0f, System::Math::Min(shot.x, 481.0f));
                shot.y = System::Math::Max(-281.0f, System::Math::Min(shot.y, 281.0f));
            }

            const float dx = shot.x - tank_profile.pos.X;
            const float dy = shot.y - tank_profile.pos.Y;
            const float reach = shot.radius + 10.0f;

            if (dx * dx + dy * dy <= reach * reach)
            {
                if (tank_profile.shield_counter <= 0)
                    tank_profile.point.HP -= shot.damage;

                shot.active = false;
                continue;
            }

            if (now >= shot.endsAt)
            {
                const bool split = shot.split;
                const float x = shot.x;
                const float y = shot.y;
                shot.active = false;

                if (split)
                {
                    for (int j = 0; j < 12; ++j)
                    {
                        const float angle = j * (6.2831853f / 12.0f);
                        SpawnBossShot(x, y, angle, false, now);
                    }
                }
            }
            else if (!shot.split &&
                (shot.x < -100.0f || shot.x > 500.0f ||
                    shot.y < -300.0f || shot.y > 300.0f))
            {
                shot.active = false;
            }
        }
    }

    int SpawnBossFormation(enemy_profile* obs, int spriteSize)
    {
        const bool vertical = (rand() % 2 == 0);
        const bool fromTopOrLeft = (rand() % 2 == 0);
        const int gap = 1 + rand() % 8;
        const float speed = 65.0f;
        const float rightEdge = 500.0f - spriteSize;
        const float bottomEdge = -300.0f + spriteSize;
        int slot = 0;

        for (int row = 0; row < 2; ++row)
        {
            for (int lane = 0; lane < 10; ++lane)
            {
                if (lane == gap)
                    continue;

                const float offset = row * 50.0f;

                if (vertical)
                {
                    obs[slot].pos.X = -90.0f + lane * 60.0f;
                    obs[slot].pos.Y = fromTopOrLeft
                        ? 300.0f - offset
                        : bottomEdge + offset;

                    obs[slot].V.Vx = 0.0f;
                    obs[slot].V.Vy = fromTopOrLeft ? -speed : speed;
                }
                else
                {
                    obs[slot].pos.X = fromTopOrLeft
                        ? -100.0f + offset
                        : rightEdge - offset;
                    obs[slot].pos.Y = 290.0f - lane * 60.0f;

                    obs[slot].V.Vx = fromTopOrLeft ? speed : -speed;
                    obs[slot].V.Vy = 0.0f;
                }

                obs[slot].point.HP = 20.0f;
                obs[slot].hp_counter = 0;
                obs[slot].enable = 1;
                ++slot;
            }
        }

        return slot;
    }

    void MoveBossFormation(float step, enemy_profile* obs, int obstacleLimit,
        int spriteSize, System::Action<int>^ destroyObstacle)
    {
        const float leftEdge = -100.0f;
        const float rightEdge = 500.0f - spriteSize;
        const float bottomEdge = -300.0f + spriteSize;
        const float topEdge = 300.0f;

        for (int i = 0; i < obstacleLimit; ++i)
        {
            if (obs[i].enable == 0)
                continue;

            const float vx = obs[i].V.Vx;
            const float vy = obs[i].V.Vy;

            float nextX = obs[i].pos.X + vx * step;
            float nextY = obs[i].pos.Y + vy * step;

            const bool reachedEnd =
                (vx > 0.0f && nextX >= rightEdge) ||
                (vx < 0.0f && nextX <= leftEdge) ||
                (vy > 0.0f && nextY >= topEdge) ||
                (vy < 0.0f && nextY <= bottomEdge);

            obs[i].pos.X = System::Math::Max(leftEdge, System::Math::Min(nextX, rightEdge));
            obs[i].pos.Y = System::Math::Max(bottomEdge, System::Math::Min(nextY, topEdge));

            if (reachedEnd)
                destroyObstacle->Invoke(i);
        }
    }

};
}
