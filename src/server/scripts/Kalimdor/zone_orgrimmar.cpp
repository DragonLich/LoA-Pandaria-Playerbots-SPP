/*
* This file is part of the Pandaria 5.4.8 Project. See THANKS file for Copyright information
*
* This program is free software; you can redistribute it and/or modify it
* under the terms of the GNU General Public License as published by the
* Free Software Foundation; either version 2 of the License, or (at your
* option) any later version.
*
* This program is distributed in the hope that it will be useful, but WITHOUT
* ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
* FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
* more details.
*
* You should have received a copy of the GNU General Public License along
* with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#include "GameObject.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "AreaTrigger.h"
#include "LFGMgr.h"
#include "Player.h"
#include "CinematicMgr.h"

#include <map>

namespace
{
    enum FarseeingConstants : uint32
    {
        SPELL_WATERS_OF_FARSEEING = 94687,
        QUEST_EYE_OF_STORM_HORDE = 28805,
        QUEST_EYE_OF_STORM_ALLIANCE = 28826,
        NPC_FARSEEING_CREDIT = 50054,
        MAP_MAELSTROM = 730,
        CINEMATIC_MAELSTROM = 173
    };

    struct FarseeingState
    {
        enum Stage : uint8 { Teleporting, WaitingToStart, Playing, Returning } stage = Teleporting;
        uint32 returnMap = 0;
        float x = 0.0f, y = 0.0f, z = 0.0f, o = 0.0f;
        uint32 elapsedMs = 0;
        bool cameraObserved = false;
    };

    // This is deliberately a prototype, not persistent storage.
    std::map<ObjectGuid, FarseeingState> farseeingStates;

    void ReturnFromFarseeing(Player* player, FarseeingState& state)
    {
        if (CinematicMgr* cinematic = player->GetCinematicMgr())
            cinematic->EndCinematic();

        player->RemoveAurasDueToSpell(SPELL_WATERS_OF_FARSEEING);
        state.stage = FarseeingState::Returning;
        state.elapsedMs = 0;

        if (!player->TeleportTo(state.returnMap, state.x, state.y, state.z, state.o))
        {
            // Keep the state so OnUpdate can retry, rather than losing the saved position.
            state.stage = FarseeingState::Playing;
            state.elapsedMs = 180000;
        }
    }
}

class spell_waters_of_farseeing_94687 : public SpellScriptLoader
{
public:
    spell_waters_of_farseeing_94687() : SpellScriptLoader("spell_waters_of_farseeing_94687") {}

    class spell_waters_of_farseeing_94687_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_waters_of_farseeing_94687_AuraScript);

        void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            Unit* caster = GetCaster();
            Player* player = caster ? caster->ToPlayer() : nullptr;
            if (!player)
                return;

            if (player->GetQuestStatus(QUEST_EYE_OF_STORM_HORDE) != QUEST_STATUS_INCOMPLETE &&
                player->GetQuestStatus(QUEST_EYE_OF_STORM_ALLIANCE) != QUEST_STATUS_INCOMPLETE)
                return;

            // Avoid simultaneous or duplicate teleports from repeated bowl clicks.
            if (farseeingStates.find(player->GetGUID()) != farseeingStates.end())
                return;

            FarseeingState state;
            state.returnMap = player->GetMapId();
            state.x = player->GetPositionX();
            state.y = player->GetPositionY();
            state.z = player->GetPositionZ();
            state.o = player->GetOrientation();

            farseeingStates.emplace(player->GetGUID(), state);

            // Retain existing quest behavior. Credit is not tied to camera completion yet.
            player->KilledMonsterCredit(NPC_FARSEEING_CREDIT);

            if (!player->TeleportTo(MAP_MAELSTROM, 851.307f, 1067.76f, -10.0183f, 4.50656f))
                farseeingStates.erase(player->GetGUID());
        }

        void Register()
        {
            OnEffectApply += AuraEffectApplyFn(
                spell_waters_of_farseeing_94687_AuraScript::OnApply,
                EFFECT_0, SPELL_AURA_SCREEN_EFFECT, AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const override
    {
        return new spell_waters_of_farseeing_94687_AuraScript();
    }
};

class player_waters_of_farseeing : public PlayerScript
{
public:
    player_waters_of_farseeing() : PlayerScript("player_waters_of_farseeing") {}

    void OnMapChanged(Player* player) override
    {
        auto itr = farseeingStates.find(player->GetGUID());
        if (itr == farseeingStates.end())
            return;

        FarseeingState& state = itr->second;
        if (state.stage == FarseeingState::Teleporting)
        {
            if (player->GetMapId() == MAP_MAELSTROM)
            {
                state.stage = FarseeingState::WaitingToStart;
                state.elapsedMs = 0;
            }
            else
                farseeingStates.erase(itr);
        }
        else if (state.stage == FarseeingState::Returning && player->GetMapId() == state.returnMap)
            farseeingStates.erase(itr);
    }

    void OnUpdate(Player* player, uint32 diff) override
    {
        auto itr = farseeingStates.find(player->GetGUID());
        if (itr == farseeingStates.end())
            return;

        FarseeingState& state = itr->second;
        state.elapsedMs += diff;

        if (state.stage == FarseeingState::Teleporting)
        {
            // Recover if transfer never completes.
            if (state.elapsedMs > 15000)
                farseeingStates.erase(itr);
            return;
        }

        if (state.stage == FarseeingState::WaitingToStart)
        {
            if (player->GetMapId() != MAP_MAELSTROM)
            {
                farseeingStates.erase(itr);
                return;
            }

            if (state.elapsedMs < 1000)
                return;

            // Blackout effect from 94687 otherwise obscures the cinematic.
            player->RemoveAurasDueToSpell(SPELL_WATERS_OF_FARSEEING);
            state.stage = FarseeingState::Playing;
            state.elapsedMs = 0;
            player->SendCinematicStart(CINEMATIC_MAELSTROM);
            return;
        }

        if (state.stage == FarseeingState::Playing)
        {
            if (player->GetMapId() != MAP_MAELSTROM)
            {
                farseeingStates.erase(itr);
                return;
            }

            bool active = player->GetCinematicMgr() && player->GetCinematicMgr()->IsOnCinematic();
            if (active)
                state.cameraObserved = true;

            // The client has ended/skipped the camera, or the camera never started.
            if ((state.cameraObserved && !active && state.elapsedMs > 1500) ||
                (!state.cameraObserved && state.elapsedMs > 10000) ||
                state.elapsedMs > 180000)
                ReturnFromFarseeing(player, state);
            return;
        }

        if (state.stage == FarseeingState::Returning && state.elapsedMs > 15000)
        {
            // Cross-map return stalled; retry.
            ReturnFromFarseeing(player, state);
        }
    }

    void OnLogout(Player* player) override
    {
        auto itr = farseeingStates.find(player->GetGUID());
        if (itr == farseeingStates.end())
            return;

        FarseeingState state = itr->second;
        if (player->GetMapId() == MAP_MAELSTROM)
        {
            if (CinematicMgr* cinematic = player->GetCinematicMgr())
                cinematic->EndCinematic();
            player->RemoveAurasDueToSpell(SPELL_WATERS_OF_FARSEEING);
            // Best-effort only: teleport during logout needs validation on this core.
            player->TeleportTo(state.returnMap, state.x, state.y, state.z, state.o);
        }
        farseeingStates.erase(itr);
    }
};

void AddSC_orgrimmar()
{
    new spell_waters_of_farseeing_94687();
    new player_waters_of_farseeing();
}
