#pragma once

#include <cstdlib>
#include "data_format.h"

namespace CppCLRWinFormsProject
{
class SupplySpawner
{
public:
    static constexpr int SlotsPerKind = 2;
    static constexpr int SlotCount = 2 * SlotsPerKind;
    static bool IsAmmoSlot(int slot) { return slot < SlotsPerKind; }

    const item_profile& Get(int slot) const { return slots[slot]; }

    void Reset()
    {
        for (item_profile& supply : slots)
            supply = {};

        nextAmmoAtMs = (10 + std::rand() % 6) * 1000; //10-15s
		nextWrenchAtMs = (15 + std::rand() % 8) * 1000; //15-22s
    }

    void Update(System::Int64 now, const position& player)
    {
        if (now >= nextAmmoAtMs)
        {
            TrySpawn(0, player); //ammo
            nextAmmoAtMs = now + (10 + std::rand() % 6) * 1000;
        }

        if (now >= nextWrenchAtMs)
        {
			TrySpawn(SlotsPerKind, player); //wrench
            nextWrenchAtMs = now + (15 + std::rand() % 8) * 1000;
        }
    }

    void Collect(profile& player)
    {
        for (int i = 0; i < SlotCount; ++i)
        {
            item_profile& supply = slots[i];
            if (!supply.enable)
                continue;

            const float dx = player.pos.X - supply.pos.X;
            const float dy = player.pos.Y - supply.pos.Y;
            const float reach = 10.0f + supply.diameter / 2.0f;
            if (dx * dx + dy * dy > reach * reach)
                continue;

            float& resource = IsAmmoSlot(i) ? player.point.SP : player.point.HP;
            if (resource >= 100.0f)
                continue;

            resource = System::Math::Min(100.0f, resource + 25.0f);
            supply.enable = false;
        }
    }

private:
    static constexpr int SupplyDiameter = 32;
    item_profile slots[SlotCount]{};
    System::Int64 nextAmmoAtMs = 0;
    System::Int64 nextWrenchAtMs = 0;

    void TrySpawn(int firstSlot, const position& player)
    {
        int slot = firstSlot;
        while (slot < firstSlot + SlotsPerKind && slots[slot].enable)
            ++slot;
        if (slot == firstSlot + SlotsPerKind)
            return;

        for (int attempt = 0; attempt < 12; ++attempt)
        {
			const float x = static_cast<float>(-75 + std::rand() % 551); //[-75, 475]
			const float y = static_cast<float>(-275 + std::rand() % 551); //[-275, 275]
            const float dx = x - player.X;
            const float dy = y - player.Y;
            if (dx * dx + dy * dy < 80.0f * 80.0f || OverlapsSupply(x, y))
				continue; // cancel if too close to player or other supply

            item_profile& supply = slots[slot];
            supply.pos.X = x;
            supply.pos.Y = y;
            supply.diameter = SupplyDiameter;
            supply.enable = true;
            return;
        }
    }

    bool OverlapsSupply(float x, float y) const
    {
        for (const item_profile& supply : slots)
        {
            if (!supply.enable)
				continue; // skip disabled supply

            const float dx = x - supply.pos.X;
            const float dy = y - supply.pos.Y;
            if (dx * dx + dy * dy < 45.0f * 45.0f)
				return true; // overlap detected
        }
		return false; // no overlap
    }
};
}

