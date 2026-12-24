#pragma once

#include <cmath>
#include "data_format.h"

namespace CppCLRWinFormsProject
{
class BlackTankAttack
{
public:
    void Start(System::Int64 now)
    {
        phase = Phase::Recovery;
        transitionAt = now + 1000;
    }

    void Update(System::Int64 now, float step, attacker_profile& boss, profile& player)
    {
        switch (phase)
        {
        case Phase::Recovery:
            if (now >= transitionAt)
            {
                targetX = System::Math::Max(-70.0f, System::Math::Min(470.0f, player.pos.X));
                targetY = System::Math::Max(-270.0f, System::Math::Min(270.0f, player.pos.Y));
                boss.pos.Theta = std::atan2(targetY - boss.pos.Y, targetX - boss.pos.X);
                enraged = boss.point.HP <= 50.0f;
                chargeHit = false;
                phase = Phase::Warning;
                transitionAt = now + (enraged ? 700 : 950);
            }
            break;
        case Phase::Warning:
            if (now >= transitionAt)
                phase = Phase::Charge;
            break;
        case Phase::Charge:
            ChargeTowardTarget(now, step, boss, player);
            break;
        case Phase::PulseWarning:
            if (now >= transitionAt)
            {
                phase = Phase::Pulse;
                pulseStartedAt = now;
                pulseRadius = 34.0f;
                pulseHit = false;
            }
            break;
        case Phase::Pulse:
            UpdatePulse(now, boss, player);
            break;
        }
    }

    void Draw(System::Drawing::Graphics^ graphics, const attacker_profile& boss,
        int shiftX, int shiftY, int resolution, int yOffset) const
    {
        using namespace System::Drawing;
        const float x = shiftX + boss.pos.X / resolution;
        const float y = shiftY - (boss.pos.Y + yOffset) / resolution;
        if (phase == Phase::Warning)
        {
            const float tx = shiftX + targetX / resolution;
            const float ty = shiftY - (targetY + yOffset) / resolution;
            const float marker = 15.0f / resolution;
            graphics->DrawLine(Pens::DarkOrange, x, y, tx, ty);
            graphics->DrawEllipse(Pens::DarkOrange,
                tx - marker, ty - marker, 2 * marker, 2 * marker);
        }
        else if (phase == Phase::PulseWarning)
        {
            const float radius = MaxPulseRadius() / resolution;
            graphics->DrawEllipse(Pens::DarkOrange,
                x - radius, y - radius, 2 * radius, 2 * radius);
        }
        else if (phase == Phase::Pulse)
        {
            const float radius = pulseRadius / resolution;
            graphics->DrawEllipse(Pens::DarkViolet,
                x - radius, y - radius, 2 * radius, 2 * radius);
        }
    }

private:
    enum class Phase { Recovery, Warning, Charge, PulseWarning, Pulse };
    static constexpr int PulseDurationMs = 700;

    Phase phase = Phase::Recovery;
    System::Int64 transitionAt = 0;
    System::Int64 pulseStartedAt = 0;
    float targetX = 0.0f;
    float targetY = 0.0f;
    float pulseRadius = 0.0f;
    bool enraged = false;
    bool chargeHit = false;
    bool pulseHit = false;

    float MaxPulseRadius() const { return enraged ? 190.0f : 150.0f; }

    void ChargeTowardTarget(System::Int64 now, float step,
        attacker_profile& boss, profile& player)
    {
        const float dx = targetX - boss.pos.X;
        const float dy = targetY - boss.pos.Y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        const float travel = (enraged ? 390.0f : 300.0f) * step; //一步的距離
        const float oldX = boss.pos.X;
        const float oldY = boss.pos.Y;

        if (distance <= travel)
        {
            boss.pos.X = targetX;
            boss.pos.Y = targetY;
            phase = Phase::PulseWarning;
            transitionAt = now + 500;
        }
        else
        {
            boss.pos.X += dx / distance * travel;
            boss.pos.Y += dy / distance * travel;
        }

        const float moveX = boss.pos.X - oldX;
        const float moveY = boss.pos.Y - oldY;
        const float lengthSquared = moveX * moveX + moveY * moveY;
        float progress = 0.0f;
        if (lengthSquared > 0.0f)
        {
            const float projection = ((player.pos.X - oldX) * moveX +
                (player.pos.Y - oldY) * moveY) / lengthSquared;
            progress = System::Math::Max(0.0f, System::Math::Min(1.0f, projection));
        }

        const float playerX = player.pos.X - (oldX + progress * moveX);
        const float playerY = player.pos.Y - (oldY + progress * moveY);
        const float reach = boss.width + 10.0f;
        if (!chargeHit && playerX * playerX + playerY * playerY <= reach * reach)
        {
            chargeHit = true;
            if (player.shield_counter <= 0)
                player.point.HP -= 25.0f;
        }
    }

    void UpdatePulse(System::Int64 now, const attacker_profile& boss, profile& player)
    {
        const float previousRadius = pulseRadius;
        const float progress = System::Math::Min(1.0f,
            static_cast<float>(now - pulseStartedAt) / PulseDurationMs);
        pulseRadius = 34.0f + (MaxPulseRadius() - 34.0f) * progress;
        const float dx = player.pos.X - boss.pos.X;
        const float dy = player.pos.Y - boss.pos.Y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        if (!pulseHit && distance + 10.0f >= previousRadius &&
            distance - 10.0f <= pulseRadius)
        {
            pulseHit = true;
            if (player.shield_counter <= 0)
                player.point.HP -= 18.0f;
        }

        if (progress >= 1.0f)
        {
            phase = Phase::Recovery;
            transitionAt = now + (enraged ? 950 : 1400);
        }
    }
};
}

