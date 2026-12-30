/*
* This file is part of the Legends of Azeroth Pandaria Project. See THANKS file for Copyright information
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

#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "MapManager.h"
#include "Spell.h"
#include "Vehicle.h"
#include "Cell.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "CreatureTextMgr.h"
#include "Unit.h"
#include "Player.h"
#include "Creature.h"
#include "TemporarySummon.h"
#include "InstanceScript.h"
#include "Map.h"
#include "VehicleDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "AreaTrigger.h"
#include "Timer.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "siege_of_orgrimmar.h"

enum Yells
{
    // Rook
    TALK_ROOK_AGGRO = 3,
    TALK_ROOK_DESPERATE_ANN,
    TALK_ROOK_DESPERATE,
    TALK_ROOK_BOND_OF_GOLDEN_LOTUS_ANN,
    TALK_ROOK_BOND_OF_GOLDEN_LOTUS,
    ROOK_SAY_CORRUPTION_KICK,

    // Sun
    TALK_SUN_DESPERATE_ANN = 1,
    TALK_SUN_DESPERATE,
    TALK_SUN_BOND_OF_GOLDEN_LOTUS,
    TALK_SUN_BOND_OF_GOLDEN_LOTUS_ANN,
    TALK_SUN_CALAMITY, 
    TALK_SUN_ANNOUNCE_CALAMITY,

    // He
    TALK_HE_DESPERATE_ANN = 0,
    TALK_HE_DESPERATE,
    TALK_HE_BOND_OF_GOLDEN_LOTUS_ANN,
    TALK_HE_BOND_OF_GOLDEN_LOTUS,
    TALK_HE_GOUGE_ANN,
    TALK_HE_ANNOUNCE_INSTANT_POISON,
    TALK_HE_ANNOUNCE_NOXIOUS_POISON,
};

enum Spells
{
    // General

    SPELL_BOND_OF_THE_GOLDEN_LOTUS = 143497,

    SPELL_ROOT_GENERIC             = 42716,
    SPELL_PROTECTORS_VISUAL        = 144942, // Not used - Black & White Dummy.
    SPELL_BERSERK                  = 144369,

    SPELL_ROOK_REACH              = 190101,
    SPELL_HE_REACH                = 190102,
    SPELL_SUN_REACH               = 190103,

    //============================================================================================================================================================================//

    // Rook Stonetoe
    SPELL_VENGEFUL_STRIKES         = 144396, // Stun, Damage, trigger 144397 each 0.5s.
    SPELL_VENGEFUL_STRIKES_DAMAGE  = 144397,
    SPELL_VENGEFUL_STRIKES_VISUAL  = 145584,

    SPELL_CORRUPTED_BREW           = 143019, // Dummy on efect 0 to cast SPELL_CORRUPTED_BREW_MISSILE (1, 3, 2, 6 targets).
    SPELL_CORRUPTED_BREW_MISSILE   = 143021, // Triggers SPELL_CORRUPTED_BREW_DAMAGE.
    SPELL_CORRUPTED_BREW_DAMAGE    = 143023, // Ground impact damage.
    SPELL_CORRUPTED_BREW_OVERPOWER = 145605,
    SPELL_CORRUPTED_BREW_X1        = 145608, // depend of stack amount
    SPELL_CORRUPTED_BREW_X2        = 145609,
    SPELL_CORRUPTED_BREW_X3        = 145610,
    SPELL_CORRUPTED_BREW_x4        = 145611,
    SPELL_CORRUPTED_BREW_X5        = 145612,
    SPELL_CORRUPTED_BREW_X6        = 145615,
    SPELL_CORRUPTED_BREW_x7        = 145617,

    SPELL_CLASH                    = 143027, // Dummy on Effect 0 to cast SPELL_CLASH_ROOK + SPELL_CLASH_TARGET.
    SPELL_CLASH_BY_PLAYER          = 143030, // Player charge to Rook.
    SPELL_CLASH_BY_ROOK            = 143028, // Rook Jump to Player.

    SPELL_CORRUPTION_KICK          = 143007, // Immediately after Clash. Triggers damage and aura apply.
    SPELL_CORRUPTION_KICK_EFF      = 143010,

    SPELL_MISSERY_SORROW_GLOOM     = 143955, // Dummy aura, "Meditating" tooltip.

    //============================================================================================================================================================================//

    // He Softfoot
    SPELL_SHADOWSTEP               = 143048, // Triggers SPELL_HE_GARROTE and Teleport 2y behind target.
    SPELL_SHADOWSTEP_SELECTOR      = 143050,
    SPELL_HE_GARROTE               = 143198, // Damage every 2 seconds.

    SPELL_HE_GOUGE                 = 143330, // Dummy of Effect 0. Checks for SPELL_HE_GOUGE_DMG_STUN / SPELL_HE_GOUGE_KB.
    SPELL_HE_GOUGE_DMG_STUN        = 143301, // Damage and a short stun.
    SPELL_HE_GOUGE_KB              = 143331, // Knockback.

    SPELL_INSTANT_POISON           = 143210, // Applies Proc aura on melee atack for Instant Poison damage (Effect 1) and Script Effect for removal for SPELL_NOXIOUS_POISON on Effect 2.
    SPELL_INSTANCE_POISON_EFF      = 143224,

    SPELL_NOXIOUS_POISON           = 143225, // Applies Proc aura on melee atack for SPELL_NOXIOUS_POISON_MISSILE (Effect 1) and Script Effect for removal for SPELL_INSTANT_POISON on Effect 2.
    SPELL_NOXIOUS_POISON_MISSILE   = 143245, // Triggers SPELL_NOXIOUS_POISON_AT_MISS.
    SPELL_NOXIOUS_POISON_AT_MISS   = 143276, // Triggers SPELL_NOXIOUS_POISON_AT.
    SPELL_NOXIOUS_POISON_AT        = 143235, // Creates Areatrigger 1013 (Pool of Noxious Poison).
    SPELL_NOXIOUS_POISON_AURA      = 143239, // Player periodic damage trigger aura (From Areatrigger).

    SPELL_MARK_OF_ANGUISH          = 143822, // Dummy on Effect 0 for SPELL_MARK_OF_ANGUISH_MAIN aura apply on random target.
    SPELL_MARK_OF_ANGUISH_MAIN     = 143840, // Periodic damage and fixate.
    SPELL_MARK_OF_ANGUISH_DAMAGE   = 144365, // Damage.
    SPELL_MARK_OF_ANGUISH_TRANSFER = 143842, // Mechanic Abilities button, Dummy on Effect 0 for SPELL_MARK_OF_ANGUISH_MAIN aura apply on selected friendly target.
    SPELL_MARK_OF_ANGUISH_VISUAL   = 143812, // Kneel boss visual, "Meditating" tooltip.
    SPELL_DEBILITATION             = 147383, // Possessing the Mark of Anguish debilitates targets, decreasing their armor by 50% for 2 min.
    SPELL_HE_FIXATE                = 143292, // in case if our target got gouge - fixate on anyone - until taunt or 30s duration.

    //============================================================================================================================================================================//

    // Sun Tenderheart
    SPELL_SHA_SHEAR                = 143423, // Triggers SPELL_SHA_SHEAR_DAMAGE each sec.
    SPELL_SHA_SHEAR_DAMAGE         = 143424, // Damage.

    SPELL_SHADOW_WORD_BANE         = 143446, // Cast time and Dumy on Effect 0 for targets apply of SPELL_SHADOW_WORD_BANE_HIT (2, 5, 4, 10 targets).
    SPELL_SHADOW_WORD_BANE_HIT     = 143434, // Dummy for Jump on Effect 0, Periodic Damage aura apply (Effect 1).
    SPELL_SHADOW_WORD_BANE_JUMP    = 143443, // Jump spell between players on tick. Dummy on Effect 0 to apply SPELL_SHADOW_WORD_BANE_HIT.
    SPELL_SHADOW_WORD_BANE_SELECT  = 143438,

    SPELL_CALAMITY                 = 143491, // Cast time and Dummy on Effect 0 for SPELL_CALAMITY_DAMAGE.
    SPELL_CALAMITY_DAMAGE          = 143493, // Fixed percent of maximum health.

    SPELL_DARK_MEDITATION          = 143546, // Creates Areatrigger 1032 (Dark Meditation) Effect 0, Periodic Dummy (Effect 1) for SPELL_DARK_MEDITATION_DAMAGE trigger every 0.5 seconds.
    SPELL_DARK_MEDITATION_DAMAGE   = 143559, // Damage.
    SPELL_DARK_MEDITATION_VISUAL   = 143843, // Visual area and Dummy Effect 0 (Unk).
    SPELL_DARK_MEDITATION_DMG_RED  = 143564, // Damage reduction aura on players inside the field.

    // ! On HEROIC difficulty, Sun Tenderheart periodically fires a bolt of dark energy !
    SPELL_MEDITATION_SPIKE_MISSILE = 143599, // Triggers SPELL_MEDITATION_SPIKE_DAMAGE.
    SPELL_MEDITATION_SPIKE_DAMAGE  = 143602, // Damage.

    // Embodied Misery
    SPELL_DEFILED_GROUND           = 143961, // Damage, Knockback and trigger SPELL_DEFILED_GROUND_AT (Effect 1).
    SPELL_DEFILED_GROUND_AT        = 143960, // Creates Areatrigger 1053 (Defiled Ground).
    SPELL_DEFILED_GROUND_AURA      = 143959, // Triggers Periodic Damage (Player aura).

    // Embodied Sorrow
    SPELL_INFERNO_STRIKE           = 143962, // Damage in an 8-yard circle around the ground marker.

    // Embodied Gloom 
    SPELL_CORRUPTION_SHOCK         = 143958, // Dummy on Effect 0 for SPELL_CORRUPTION_SHOCK_MISSILE (2, 5, 4, 10 targets).
    SPELL_CORRUPTION_SHOCK_MISSILE = 144020, // Triggers SPELL_CORRUPTION_SHOCK_DAMAGE at location.
    SPELL_CORRUPTION_SHOCK_DAMAGE  = 144018, // Damage.

    // ! On HEROIC difficulty, Corruption Chain replaces Corruption Shock !
    SPELL_CORRUPTION_CHAIN         = 145653, // Cast time and dummy on Effect 0 for SPELL_CORRUPTION_CHAIN_DAMAGE.
    SPELL_CORRUPTION_CHAIN_DAMAGE  = 145631, // Damage and chain.

    // All three above.
    SPELL_SHARED_TORMENT           = 145655, // All three NPC's share health.

    // Embodied Anguish
    SPELL_SHADOW_WEAKNESS          = 144176,
    SPELL_SHADOW_WEAKNESS_TRANSFER = 144081, // Dummy on Effect 0 to apply a stack of SPELL_SHADOW_WEAKNESS on all players when using SPELL_MARK_OF_ANGUISH_TRANSFER.

    // Manifest Emotions � Embodied Despair and Embodied Desperation focus their negative emotions, creating Sha manifestations which attack players. 
    // Any damage taken by these manifested emotions will also be suffered by the creature that spawned them.

    // Achievement
    SPELL_GO_LONG                  = 145538,
};

enum Events
{
    EVENT_ROOK_DESPERATE_MEASURES = 1,
    EVENT_HE_DESPERATE_MEASURES,
    EVENT_SUN_DESPERATE_MEASURES,
    EVENT_ROOK_CLOSE_STRIKES,
    EVENT_SUN_CLOSE_SHOCK,

    EVENT_BERSERK,                           // 900 seconds Normal. 600 seconds Heroic.

    // Embodied Misery
    EVENT_DEFILED_GROUND,                    // Every 10.5 seconds.

    // Embodied Sorrow
    EVENT_INFERNO_STRIKE,                    // Every 9.5 seconds.

    // Embodied Gloom 
    EVENT_CORRUPTION_SHOCK_CHAIN,            // Shock -> Chain HEROIC!
};

enum Actions
{
    ACTION_REMOVE_CLASH = 3,
};

const std::vector<uint32> protectorsList =
{
    NPC_ROOK_STONETOE,
    NPC_HE_SOFTFOOT,
    NPC_SUN_TENDERHEART,
};

namespace
{
    constexpr uint32 DATA_PROTECTOR_MEASURES = 100001;
    constexpr uint32 POINT_MEDITATION_SPAWN = 100002;
    constexpr int32 MeditationSpawnsPerSpirit = 3;
    constexpr uint8 FirstMeasuresHealthPct = 66;
    constexpr uint8 SecondMeasuresHealthPct = 33;
    constexpr uint32 ProtectorMeasuresRetryMs = 250;
    constexpr int32 GougeDurationMs = 2000;
    constexpr Milliseconds InfernoWarningDelay(1500);
    constexpr Milliseconds AnguishWarning = 2s;
    constexpr Milliseconds AnguishChase = 20s;
    constexpr Milliseconds AnguishLifetime = AnguishWarning + AnguishChase;
    constexpr float AnguishRunSpeed = 0.85f;
    constexpr float AnguishTargetRange = 100.0f;

    enum class MeasuresState : uint8
    {
        FirstReady,
        FirstPending,
        FirstActive,
        SecondReady,
        SecondPending,
        SecondActive,
        Finished
    };

    bool IsMeasuresPending(MeasuresState state)
    {
        return state == MeasuresState::FirstPending || state == MeasuresState::SecondPending;
    }

    bool IsMeasuresActive(MeasuresState state)
    {
        return state == MeasuresState::FirstActive || state == MeasuresState::SecondActive;
    }

    void CompleteProtectorMeasures(MeasuresState& state)
    {
        state = state == MeasuresState::FirstActive ? MeasuresState::SecondReady : MeasuresState::Finished;
    }

    Creature* GetProtector(Creature& source, uint32 entry)
    {
        InstanceScript* instance = source.GetInstanceScript();
        return instance ? ObjectAccessor::GetCreature(source, instance->GetGuidData(entry)) : nullptr;
    }

    bool HasProtectorMeasures(Creature& source, bool includePending = false)
    {
        for (uint32 entry : protectorsList)
            if (Creature* protector = GetProtector(source, entry))
                if (protector->IsAlive() && protector->IsAIEnabled)
                {
                    MeasuresState const state = MeasuresState(protector->AI()->GetData(DATA_PROTECTOR_MEASURES));
                    if (IsMeasuresActive(state) || (includePending && IsMeasuresPending(state)))
                        return true;
                }

        return false;
    }

    bool StartProtectorMeasures(Creature& source, EventMap& events, uint32 event, MeasuresState& state)
    {
        if (!IsMeasuresPending(state))
            return false;

        if (HasProtectorMeasures(source))
        {
            events.ScheduleEvent(event, ProtectorMeasuresRetryMs);
            return false;
        }

        state = state == MeasuresState::FirstPending ? MeasuresState::FirstActive : MeasuresState::SecondActive;
        return true;
    }

    bool HandleProtectorDamage(Creature& protector, uint32& damage, EventMap& events, uint32 event,
        MeasuresState& state, bool& defeated)
    {
        if (defeated || IsMeasuresPending(state) || IsMeasuresActive(state))
        {
            damage = 0;
            return false;
        }

        if (state == MeasuresState::FirstReady || state == MeasuresState::SecondReady)
        {
            uint8 const pct = state == MeasuresState::FirstReady ? FirstMeasuresHealthPct : SecondMeasuresHealthPct;
            uint32 const threshold = std::max<uint32>(1, protector.CountPctFromMaxHealth(pct));
            uint32 const health = protector.GetHealth();
            uint32 const damageToThreshold = health > threshold ? health - threshold : 0;
            if (damage && damage >= damageToThreshold)
            {
                damage = damageToThreshold;
                state = state == MeasuresState::FirstReady ? MeasuresState::FirstPending : MeasuresState::SecondPending;
                events.ScheduleEvent(event, 1);
            }

            return false;
        }

        if (damage < protector.GetHealth())
            return false;

        damage = 0;
        defeated = true;
        protector.SetHealth(1);
        protector.InterruptNonMeleeSpells(true);
        protector.AttackStop();
        protector.SetReactState(REACT_PASSIVE);
        protector.StopMoving();
        protector.GetMotionMaster()->MoveIdle();
        protector.SetStandState(UNIT_STAND_STATE_KNEEL);
        protector.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        events.Reset();
        return true;
    }

    constexpr float FormationRadius = 25.0f;
    constexpr Milliseconds FormationWarning(1500);
    constexpr Milliseconds BrewFlightTime = FormationWarning + Seconds(2);
    constexpr uint32 BrewMissileVisual = 39841;
    constexpr uint32 CalamityRayVisual = 39842;
    constexpr uint32 BrewPoolVisual = 39843;
    constexpr uint32 NymueFrontalVisualKit = 45106;
    constexpr uint32 BrewLandingVisualKit = 45108;
    constexpr uint32 PoisonLineVisualKit = 45109;
    constexpr uint32 FormationFirstAttack = 4000;
    constexpr uint32 FormationAttackInterval = 6500;
    constexpr uint32 FirstCalamityDelay = FormationFirstAttack + 2 * FormationAttackInterval;
    constexpr uint32 CalamityInterval = 25000;
    constexpr int32 GroundDamageBonusPct = 25;
    constexpr int32 PoisonLineDamage = 175000 * (100 + GroundDamageBonusPct) / 100;
    constexpr float PoisonLineLength = 56.0f;
    constexpr float PoisonLineHalfWidth = 3.0f;
    constexpr float CalamityInitialRadius = 3.0f;
    constexpr float CalamityMaxRadius = 60.0f;
    constexpr float CalamitySpeed = 14.0f;
    constexpr float CalamityHalfAngle = float(M_PI / 2.0);
    constexpr float RoomFloorTolerance = 3.5f;

    bool GetArenaGround(Unit const& source, float x, float y, Position& ground)
    {
        float const floor = fallenProtectorsCenterPos.GetPositionZ();
        float const z = source.GetMap()->GetHeight(source.GetPhaseMask(), x, y, floor + RoomFloorTolerance);
        if (!std::isfinite(z) || std::abs(z - floor) > RoomFloorTolerance)
            return false;

        ground.Relocate(x, y, z, 0.0f);
        return true;
    }

    bool ProjectToArenaGround(Unit const& source, Position const& from, float angle, float radius, Position& ground)
    {
        return GetArenaGround(source, from.GetPositionX() + radius * std::cos(angle),
            from.GetPositionY() + radius * std::sin(angle), ground);
    }

    Creature* SummonGroundMarker(Creature& owner, Position const& pos, Milliseconds lifetime)
    {
        // SummonTrigger changes the level after the client has seen the creature appear.
        Creature* marker = owner.SummonCreature(WORLD_TRIGGER, pos, TEMPSUMMON_TIMED_DESPAWN, lifetime);
        if (marker)
            marker->SetFaction(owner.GetFaction());
        return marker;
    }

    void RelocateProtector(Creature& protector, Position const& position)
    {
        protector.StopMoving();
        protector.GetMotionMaster()->MoveIdle();
        protector.NearTeleportTo(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
    }

    void PlaceProtectorAtStation(Creature& protector)
    {
        // Choose the same orientation and radius for all three positions.
        std::array<Position, 3> stations;
        for (float radius : { FormationRadius, 22.0f, 19.0f })
        {
            for (uint8 rotation = 0; rotation < 8; ++rotation)
            {
                bool fits = true;
                for (uint8 i = 0; i < stations.size(); ++i)
                {
                    float const angle = float(M_PI / 12.0) * rotation + float(2.0 * M_PI / 3.0) * i;
                    Position& station = stations[i];
                    if (!ProjectToArenaGround(protector, fallenProtectorsCenterPos, angle, radius, station) ||
                        !protector.GetMap()->isInLineOfSight(fallenProtectorsCenterPos.GetPositionX(),
                            fallenProtectorsCenterPos.GetPositionY(), fallenProtectorsCenterPos.GetPositionZ() + 2.0f,
                            station.GetPositionX(), station.GetPositionY(), station.GetPositionZ() + 2.0f,
                            protector.GetPhaseMask(), VMAP::ModelIgnoreFlags::Nothing))
                    {
                        fits = false;
                        break;
                    }
                    station.SetOrientation(station.GetAngle(&fallenProtectorsCenterPos));
                }

                if (!fits)
                    continue;

                for (uint8 i = 0; i < stations.size(); ++i)
                    if (protector.GetEntry() == protectorsList[i])
                    {
                        RelocateProtector(protector, stations[i]);
                        return;
                    }
            }
        }

        RelocateProtector(protector, protector.GetHomePosition());
    }

    bool IsFormationPlayer(Creature const& caster, Player const& player)
    {
        return player.IsAlive() && !player.IsGameMaster() && caster.InSamePhase(&player) &&
            std::abs(player.GetPositionZ() - fallenProtectorsCenterPos.GetPositionZ()) <= RoomFloorTolerance;
    }

    constexpr float ProtectorCloseRange = 10.0f;
    constexpr uint32 ReachCheckInterval = 200;
    constexpr int32 PressureStackInterval = 2000;
    constexpr int32 PressureDuration = 12 * IN_MILLISECONDS;
    constexpr uint8 MaxPressureStacks = 8;
    constexpr uint32 PressureBonusPerStack = 15;
    constexpr uint32 LocalAttackRetry = 500;
    constexpr uint32 SunShockCooldown = 30 * IN_MILLISECONDS;
    constexpr int32 SunShockDamagePct = 70;
    constexpr int32 DATA_SUN_SHOCK_TARGET = 100003;
    constexpr uint32 RookStrikeDamage = 119000;
    constexpr float RookStrikeAngle = float(M_PI / 2.0);

    struct ProtectorReachAura
    {
        uint32 entry;
        uint32 spell;
    };

    constexpr ProtectorReachAura ProtectorReachAuras[] =
    {
        { NPC_ROOK_STONETOE, SPELL_ROOK_REACH },
        { NPC_HE_SOFTFOOT, SPELL_HE_REACH },
        { NPC_SUN_TENDERHEART, SPELL_SUN_REACH },
    };

    bool IsWithinProtectorRange(Unit const& protector, Unit const& target)
    {
        return protector.InSamePhase(&target) && protector.GetExactDist(target) <= ProtectorCloseRange;
    }

    Player* GetProtectorAttacker(Unit* attacker)
    {
        return attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    }

    SpellMissInfo CheckProtectorSpellRange(Unit const& protector, Unit* attacker, SpellInfo const* spell)
    {
        Player* player = GetProtectorAttacker(attacker);
        if (!player || !spell || IsWithinProtectorRange(protector, *player) || spell->HasEffect(SPELL_EFFECT_INTERRUPT_CAST))
            return SPELL_MISS_NONE;

        if (spell->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || spell->HasEffect(SPELL_EFFECT_WEAPON_DAMAGE) ||
            spell->HasEffect(SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL) || spell->HasEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE) ||
            spell->HasEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG) || spell->HasEffect(SPELL_EFFECT_DAMAGE_FROM_MAX_HEALTH_PCT) ||
            spell->HasEffect(SPELL_EFFECT_HEALTH_LEECH) || spell->HasAura(SPELL_AURA_PERIODIC_DAMAGE))
            return SPELL_MISS_IMMUNE;

        return SPELL_MISS_NONE;
    }

    Player* FindPlayerInProtectorRange(Creature& protector)
    {
        Player* closest = nullptr;
        float closestDistance = ProtectorCloseRange;
        for (auto const& reference : protector.GetMap()->GetPlayers())
            if (Player* player = reference.GetSource())
                if (player->IsAlive() && !player->IsGameMaster() && IsWithinProtectorRange(protector, *player))
                {
                    float const distance = protector.GetExactDist(player);
                    if (distance <= closestDistance)
                    {
                        closest = player;
                        closestDistance = distance;
                    }
                }

        return closest;
    }

    void StackProtectorPressure(Creature& protector, Player& player, uint32 spell)
    {
        if (Aura* pressure = player.GetAura(spell, protector.GetGUID()))
        {
            if (pressure->GetDuration() > PressureDuration - PressureStackInterval)
                return;

            if (pressure->GetStackAmount() < MaxPressureStacks)
                pressure->SetStackAmount(pressure->GetStackAmount() + 1);
            pressure->SetDuration(PressureDuration);
        }
        else if (Aura* pressure = protector.AddAura(spell, &player))
        {
            pressure->SetMaxDuration(PressureDuration);
            pressure->SetDuration(PressureDuration);
        }
    }

    uint32 ScaleProtectorPressure(Creature const& protector, Unit const& victim, uint32 spell, uint32 damage)
    {
        if (Aura const* pressure = victim.GetAura(spell, protector.GetGUID()))
            return uint32(uint64(damage) * (100u + PressureBonusPerStack * pressure->GetStackAmount()) / 100u);

        return damage;
    }

    bool IsInPoisonLine(Position const& origin, float direction, float length, Position const& target)
    {
        float const x = target.GetPositionX() - origin.GetPositionX();
        float const y = target.GetPositionY() - origin.GetPositionY();
        float const along = x * std::cos(direction) + y * std::sin(direction);
        float const across = y * std::cos(direction) - x * std::sin(direction);
        return along >= 0.0f && along <= length && std::abs(across) <= PoisonLineHalfWidth;
    }

    bool IsInCalamityArc(float angle, float direction)
    {
        return std::abs(std::remainder(angle - direction, float(2.0 * M_PI))) <= CalamityHalfAngle;
    }

    bool IsCalamityRay(Unit const& source)
    {
        return source.GetEntry() == WORLD_TRIGGER && source.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SPELL_CALAMITY;
    }

    bool IsBrewPool(Unit const& source)
    {
        return source.GetEntry() == WORLD_TRIGGER &&
            source.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SPELL_CORRUPTED_BREW_DAMAGE;
    }

    void StartCalamityVisual(Unit& caster, AreaTrigger& area)
    {
        Position const start = caster.GetPosition();
        float const direction = start.GetOrientation();
        std::vector<Position> path = { start };
        for (float distance = 4.0f; distance <= CalamityMaxRadius - CalamityInitialRadius; distance += 4.0f)
        {
            Position point;
            if (!ProjectToArenaGround(caster, start, direction, distance, point))
                break;
            path.push_back(point);
        }

        if (path.size() > 1)
        {
            float const distance = start.GetExactDist2d(path.back());
            area.SetVisualRadius(3.0f);
            area.InitSpline(path, int32(distance * IN_MILLISECONDS / CalamitySpeed));
        }
        else
            area.SetDuration(0);
    }

    const std::map<uint32, Position> invRookDespairType =
    {
        { NPC_EMBODIED_SORROW, { 1217.1f, 1030.7f, 418.08f, 3.26f } },
        { NPC_EMBODIED_MISERY, { 1211.1f, 1026.7f, 418.08f, 0.17f } },
        { NPC_EMBODIED_GLOOM, { 1209.1f, 1030.7f, 418.08f, 0.17f } },
    };
}

const std::map<uint32, uint32> invCorruptedBrewType =
{
    { 0, SPELL_CORRUPTED_BREW_MISSILE },
    { 1, SPELL_CORRUPTED_BREW_X1      },
    { 2, SPELL_CORRUPTED_BREW_X2      },
    { 3, SPELL_CORRUPTED_BREW_X3      },
    { 4, SPELL_CORRUPTED_BREW_x4      },
    { 5, SPELL_CORRUPTED_BREW_X5      },
    { 6, SPELL_CORRUPTED_BREW_X6      },
    { 7, SPELL_CORRUPTED_BREW_x7      },
};

// Rook Stonetoe 71475 - Acts as controller!
class boss_rook_stonetoe : public CreatureScript
{
    public:
        boss_rook_stonetoe() : CreatureScript("boss_rook_stonetoe") { }

        struct boss_rook_stonetoeAI : public BossAI
        {
            boss_rook_stonetoeAI(Creature* creature) : BossAI(creature, DATA_FALLEN_PROTECTORS) 
            {
                eventComplete = false;
            }

            MeasuresState measuresState = MeasuresState::FirstReady;
            bool lotusScheduled = false;
            bool preparingFrontal = false;
            TaskScheduler formationAttacks;
            uint32 formationTimer = FormationFirstAttack;
            uint32 calamityTimer = FirstCalamityDelay;
            uint8 formationSlot = 0;
            bool formationPaused = false;
            bool eventComplete;
            bool hasEvade;
            uint32 wipeCheckTimer = 1000;
            uint32 reachCheckTimer = 0;

            void Reset() override
            {
                events.Reset();
                summons.DespawnAll();
                scheduler.CancelAll();
                formationAttacks.CancelAll();
                formationTimer = FormationFirstAttack;
                calamityTimer = FirstCalamityDelay;
                formationSlot = 0;
                formationPaused = false;
                me->SetReactState(REACT_DEFENSIVE);
                SetCombatMovement(false);

                measuresState = MeasuresState::FirstReady;
                lotusScheduled = false;
                preparingFrontal = false;
                me->SetStandState(UNIT_STAND_STATE_STAND);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                hasEvade       = false;
                eventComplete = false;
                wipeCheckTimer = 1000;
                reachCheckTimer = 0;

                if (instance)
                    instance->SetData(DATA_FALLEN_PROTECTORS, NOT_STARTED);

                _Reset();

                scheduler
                    .Schedule(Seconds(1), [this](TaskContext context)
                {
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_NON_ATTACKABLE);
                });
            }

            void JustEngagedWith(Unit* /*who*/) override
            {
                PlaceProtectorAtStation(*me);
                me->SetReactState(REACT_AGGRESSIVE);

                if (Creature* heSoftfoot = me->FindNearestCreature(NPC_HE_SOFTFOOT, 300.0f, true))
                    if (!heSoftfoot->IsInCombat())
                        heSoftfoot->AI()->DoZoneInCombat();
                if (Creature* sunTenderheart = me->FindNearestCreature(NPC_SUN_TENDERHEART, 300.0f, true))
                    if (!sunTenderheart->IsInCombat())
                        sunTenderheart->AI()->DoZoneInCombat();

                if (instance)
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

                Talk(TALK_ROOK_AGGRO);

                events.ScheduleEvent(EVENT_BERSERK, (!IsHeroic() ? 15 : 10) * MINUTE * IN_MILLISECONDS);

                if (instance)
                    instance->SetData(DATA_FALLEN_PROTECTORS, IN_PROGRESS);

                events.ScheduleEvent(EVENT_ROOK_CLOSE_STRIKES, 8000);
                _JustEngagedWith();
            }

            void DamageDealt(Unit* victim, uint32& damage, DamageEffectType damageType) override
            {
                if (victim && victim->ToPlayer() && damageType != NODAMAGE)
                    damage = ScaleProtectorPressure(*me, *victim, SPELL_ROOK_REACH, damage);
            }

            SpellMissInfo SpellHitResult(Unit* attacker, SpellInfo const* spell, Spell const* /*instance*/) override
            {
                return CheckProtectorSpellRange(*me, attacker, spell);
            }

            void DamageTaken(Unit* attacker, uint32& damage) override
            {
                Player* player = GetProtectorAttacker(attacker);
                if (!player || !IsWithinProtectorRange(*me, *player))
                {
                    damage = 0;
                    return;
                }

                bool const defeated = HandleProtectorDamage(*me, damage, events, EVENT_ROOK_DESPERATE_MEASURES, measuresState, lotusScheduled);
                if (!defeated)
                    return;

                preparingFrontal = false;

                Talk(TALK_ROOK_BOND_OF_GOLDEN_LOTUS_ANN);
                Talk(TALK_ROOK_BOND_OF_GOLDEN_LOTUS);
                scheduler.CancelAll();
            }

            void JustSummoned(Creature* summon) override
            {
                summons.Summon(summon);
            }

            void SummonedCreatureDespawn(Creature* summon) override
            {
                summons.Despawn(summon);
            }

            void DespawnSummon(uint32 entry)
            {
                std::list<Creature*> summonsList;
                GetCreatureListWithEntryInGrid(summonsList, me, entry, 200.0f);

                for (auto&& itr : summonsList)
                    itr->DespawnOrUnsummon();
            }

            void KilledUnit(Unit* victim) override
            {
                /*if (victim->GetTypeId() == TYPEID_PLAYER)
                    Talk(ROOK_SAY_KILL);*/
            }

            void EnterEvadeMode(EvadeReason why = EVADE_REASON_OTHER) override
            {
                if (hasEvade)
                    return;

                hasEvade = true;
                formationAttacks.CancelAll();

                if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);

                _EnterEvadeMode();
                BossAI::EnterEvadeMode();
                me->RemoveAllAreasTrigger();
                scheduler.CancelAll();

                if (instance)
                {
                    instance->SetData(DATA_FALLEN_PROTECTORS, FAIL);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORRUPTED_BREW_DAMAGE);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORRUPTION_KICK_EFF);
                    RemoveProtectorReachAuras();
                    instance->DoRemoveBloodLustDebuffSpellOnPlayers();
                }

                // Evade Encounter
                for (auto&& itr : protectorsList)
                    if (Creature* fallenProtector = ObjectAccessor::GetCreature(*me, instance ? instance->GetGuidData(itr) : ObjectGuid::Empty))
                        fallenProtector->AI()->EnterEvadeMode();

                _EnterEvadeMode();

                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_NON_ATTACKABLE);
                _DespawnAtEvade();
            }

            uint32 GetData(uint32 type) const override
            {
                if (type == TYPE_BOND_OF_LOTUS)
                    return lotusScheduled ? 1 : 0;
                if (type == DATA_PROTECTOR_MEASURES)
                    return uint32(measuresState);

                return 0;
            }

            void JustReachedHome() override
            {
                me->ClearUnitState(UNIT_STATE_EVADE);

                _JustReachedHome();
            }

            void JustDied(Unit* killer) override
            {
                formationAttacks.CancelAll();
                _JustDied();

                if (instance)
                {
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                    RemoveProtectorReachAuras();
                    instance->DoRemoveBloodLustDebuffSpellOnPlayers();

                    if (!instance->GetData(DATA_LFR))
                        instance->DoUpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET, SPELL_GO_LONG);
                }
            }

            void UpdateAI(uint32 diff) override
            {
                scheduler.Update(diff);

                if (!eventComplete && instance && instance->GetBossState(DATA_FALLEN_PROTECTORS) == IN_PROGRESS)
                {
                    if (wipeCheckTimer <= diff)
                    {
                        wipeCheckTimer = 1000;
                        if (!FindLivingRaidPlayer())
                        {
                            EnterEvadeMode();
                            return;
                        }
                    }
                    else
                        wipeCheckTimer -= diff;

                    if (AreAllProtectorsDefeated())
                    {
                        if (Player* player = FindLivingRaidPlayer())
                        {
                            eventComplete = true;
                            FinishEncounter(*player);
                        }
                        return;
                    }

                    UpdateFormationAttacks(diff);
                    UpdateProtectorReachAuras(diff);
                }

                if (lotusScheduled || (!preparingFrontal && !UpdateVictim()))
                    return;

                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                events.Update(diff);

                while (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_ROOK_CLOSE_STRIKES:
                            if (!HasProtectorMeasures(*me, true))
                                if (Player* target = FindPlayerInProtectorRange(*me))
                                {
                                    BeginFrontal(*target);
                                    events.ScheduleEvent(EVENT_ROOK_CLOSE_STRIKES, 16000);
                                    break;
                                }
                            events.ScheduleEvent(EVENT_ROOK_CLOSE_STRIKES, LocalAttackRetry);
                            break;

                        case EVENT_ROOK_DESPERATE_MEASURES:
                            if (!StartProtectorMeasures(*me, events, EVENT_ROOK_DESPERATE_MEASURES, measuresState))
                                break;

                            preparingFrontal = false;

                            Talk(TALK_ROOK_DESPERATE_ANN);
                            Talk(TALK_ROOK_DESPERATE);

                            me->RemoveAurasDueToSpell(SPELL_CORRUPTED_BREW_OVERPOWER);
                            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);

                            me->AddAura(SPELL_ROOT_GENERIC, me);

                            DoCast(me, SPELL_MISSERY_SORROW_GLOOM);

                            for (auto const& [entry, landing] : invRookDespairType)
                                if (Creature* spirit = me->SummonCreature(entry, fallenProtectorsCenterPos.GetPositionX() + frand(-2.0f, 2.0f), fallenProtectorsCenterPos.GetPositionY() + frand(-2.0f, 2.0f), 450.5f, 0.0f, TEMPSUMMON_CORPSE_DESPAWN, 1000ms))
                                    spirit->GetMotionMaster()->MoveJump(landing, 15.0f, 15.0f);


                            scheduler
                                .Schedule(Seconds(2), [this](TaskContext context)
                            {
                                if (!HasLivingMeasuresSpirit())
                                {
                                    me->RemoveAurasDueToSpell(SPELL_ROOT_GENERIC);
                                    me->RemoveAurasDueToSpell(SPELL_MISSERY_SORROW_GLOOM);
                                    CompleteProtectorMeasures(measuresState);

                                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);

                                    if (measuresState == MeasuresState::Finished)
                                    {
                                        SetCombatMovement(true);
                                        DoStartMovement(me->GetVictim());
                                    }
                                    else
                                        PlaceProtectorAtStation(*me);
                                }
                                else
                                    context.Repeat(Seconds(1));
                            });
                            break;

                        case EVENT_BERSERK:
                            DoCast(me, SPELL_BERSERK);
                            if (Creature* heSoftfoot = me->FindNearestCreature(NPC_HE_SOFTFOOT, 300.0f, true))
                                heSoftfoot->CastSpell(heSoftfoot, SPELL_BERSERK, false);
                            if (Creature* sunTenderheart = me->FindNearestCreature(NPC_SUN_TENDERHEART, 300.0f, true))
                                sunTenderheart->CastSpell(sunTenderheart, SPELL_BERSERK, false);
                            break;
                    }
                }

                if (!IsMeasuresActive(measuresState) && !IsMeasuresPending(measuresState) && !preparingFrontal)
                    DoMeleeAttackIfReady();

                EnterEvadeIfOutOfCombatArea(diff);
            }

            private:
                void BeginFrontal(Player const& target)
                {
                    preparingFrontal = true;
                    Position const origin = me->GetPosition();
                    float const facing = origin.GetAngle(&target);
                    me->StopMoving();
                    me->GetMotionMaster()->MoveIdle();
                    me->SetFacingTo(facing);
                    me->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
                    me->TextEmote("Rook prepares Vengeful Strikes. Move out of his front!", nullptr, true);
                    for (float distance : { 4.0f, 8.0f })
                        for (float offset : { -RookStrikeAngle / 2.5f, 0.0f, RookStrikeAngle / 2.5f })
                        {
                            Position marker;
                            if (ProjectToArenaGround(*me, origin, facing + offset, distance, marker))
                                ShowGroundTelegraph(marker, NymueFrontalVisualKit, FormationWarning);
                        }

                    scheduler.Schedule(FormationWarning, [this, facing](TaskContext)
                    {
                        if (!preparingFrontal)
                            return;

                        preparingFrontal = false;
                        if (!HasProtectorMeasures(*me, true))
                        {
                            me->SetFacingTo(facing);
                            DoCast(me, SPELL_VENGEFUL_STRIKES_DAMAGE, true);
                        }

                        if (measuresState == MeasuresState::Finished)
                            DoStartMovement(me->GetVictim());
                    });
                }

                Creature* GetStationedProtector(uint32 entry)
                {
                    if (Creature* protector = GetProtector(*me, entry))
                        if (protector->IsAlive() && protector->IsAIEnabled)
                        {
                            MeasuresState const state = MeasuresState(protector->AI()->GetData(DATA_PROTECTOR_MEASURES));
                            if (state == MeasuresState::FirstReady || state == MeasuresState::SecondReady)
                                return protector;
                        }

                    return nullptr;
                }

                void RemoveProtectorReachAuras()
                {
                    for (ProtectorReachAura const& reach : ProtectorReachAuras)
                        instance->DoRemoveAurasDueToSpellOnPlayers(reach.spell);
                }

                void UpdateProtectorReachAuras(uint32 diff)
                {
                    if (reachCheckTimer > diff)
                    {
                        reachCheckTimer -= diff;
                        return;
                    }

                    reachCheckTimer = ReachCheckInterval;
                    if (HasProtectorMeasures(*me, true))
                    {
                        RemoveProtectorReachAuras();
                        return;
                    }

                    for (ProtectorReachAura const& reach : ProtectorReachAuras)
                    {
                        Creature* protector = GetProtector(*me, reach.entry);
                        if (!protector || !protector->IsAlive() || !protector->IsAIEnabled || !protector->IsInCombat() ||
                            protector->AI()->GetData(TYPE_BOND_OF_LOTUS))
                        {
                            instance->DoRemoveAurasDueToSpellOnPlayers(reach.spell);
                            continue;
                        }

                        for (auto const& reference : me->GetMap()->GetPlayers())
                        {
                            Player* player = reference.GetSource();
                            if (!player)
                                continue;

                            if (player->IsAlive() && !player->IsGameMaster() && IsWithinProtectorRange(*protector, *player))
                                StackProtectorPressure(*protector, *player, reach.spell);
                        }
                    }
                }

                void UpdateFormationAttacks(uint32 diff)
                {
                    if (HasProtectorMeasures(*me, true))
                    {
                        if (!formationPaused)
                        {
                            formationAttacks.CancelAll();
                            summons.DespawnEntry(WORLD_TRIGGER);
                            formationPaused = true;
                        }
                        return;
                    }

                    if (formationPaused)
                    {
                        formationPaused = false;
                        formationTimer = std::max(formationTimer, 2000u);
                        calamityTimer = std::max(calamityTimer, 2000u);
                    }

                    formationAttacks.Update(diff);
                    UpdateCalamity(diff);
                    if (formationTimer > diff)
                    {
                        formationTimer -= diff;
                        return;
                    }

                    formationTimer = FormationAttackInterval;
                    uint32 const entry = protectorsList[formationSlot];
                    formationSlot = (formationSlot + 1) % protectorsList.size();
                    // This slot preserves Rook and He's cadence. Calamity has its own timer.
                    if (entry == NPC_SUN_TENDERHEART)
                        return;

                    Creature* caster = GetStationedProtector(entry);
                    Player* target = FindLivingRaidPlayer();
                    if (!caster || !target)
                        return;

                    switch (entry)
                    {
                        case NPC_ROOK_STONETOE:
                            caster->TextEmote("Rook throws two barrels. Watch where they land!", nullptr, true);
                            WarnBrewImpact(*target);
                            formationAttacks.Schedule(Milliseconds(950), [this](TaskContext)
                            {
                                if (Player* player = FindLivingRaidPlayer())
                                    WarnBrewImpact(*player);
                            });
                            break;
                        case NPC_HE_SOFTFOOT:
                            WarnPoisonLine(*caster, *target);
                            break;
                    }
                }

                void UpdateCalamity(uint32 diff)
                {
                    if (calamityTimer > diff)
                    {
                        calamityTimer -= diff;
                        return;
                    }

                    calamityTimer = CalamityInterval;
                    if (Creature* sun = GetStationedProtector(NPC_SUN_TENDERHEART))
                        if (Player* target = FindLivingRaidPlayer())
                            WarnCalamity(*sun, *target);
                }

                ObjectGuid ShowGroundTelegraph(Position const& pos, uint32 visualKit, Milliseconds lifetime)
                {
                    if (Creature* marker = SummonGroundMarker(*me, pos, lifetime))
                    {
                        marker->SendPlaySpellVisualKit(visualKit, uint32(lifetime.count()), 0);
                        return marker->GetGUID();
                    }
                    return ObjectGuid::Empty;
                }

                void CreateFormationArea(Position const& pos, uint32 sourceSpell, Milliseconds lifetime)
                {
                    Map* map = me->GetMap();
                    SpellInfo const* areaSpell = sSpellMgr->GetSpellInfo(SPELL_NOXIOUS_POISON_AT, map->GetDifficulty());
                    if (!areaSpell)
                        return;

                    Creature* marker = SummonGroundMarker(*me, pos, lifetime);
                    if (!marker)
                        return;

                    marker->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, sourceSpell);
                    uint32 const entry = uint32(areaSpell->Effects[EFFECT_0].MiscValue);
                    AreaTrigger* area = new AreaTrigger;
                    if (!area->CreateAreaTrigger(map->GenerateLowGuid<HighGuid::AreaTrigger>(), entry, marker, areaSpell, pos))
                    {
                        delete area;
                        marker->DespawnOrUnsummon();
                        return;
                    }

                    if (area->GetDuration() > lifetime.count())
                        area->SetDuration(int32(lifetime.count()));
                }

                void WarnBrewImpact(Player const& target)
                {
                    Creature* rook = GetStationedProtector(NPC_ROOK_STONETOE);
                    Position ground;
                    if (!rook || !GetArenaGround(*rook, target.GetPositionX(), target.GetPositionY(), ground))
                        return;

                    ObjectGuid const warningGuid = ShowGroundTelegraph(ground, BrewLandingVisualKit, BrewFlightTime + Seconds(1));
                    float const distance = std::max(rook->GetExactDist(ground), 0.1f);
                    float const speed = distance * float(IN_MILLISECONDS) / float(BrewFlightTime.count());
                    rook->SendPlaySpellVisual(BrewMissileVisual, ground.GetPositionX(), ground.GetPositionY(), ground.GetPositionZ(), speed);
                    formationAttacks.Schedule(BrewFlightTime, [this, ground, warningGuid](TaskContext)
                    {
                        if (Creature* source = GetStationedProtector(NPC_ROOK_STONETOE))
                        {
                            source->CastSpell(ground.GetPositionX(), ground.GetPositionY(), ground.GetPositionZ(),
                                SPELL_CORRUPTED_BREW_DAMAGE, true);
                            CreateFormationArea(ground, SPELL_CORRUPTED_BREW_DAMAGE, Seconds(5));
                        }

                        if (Creature* warning = ObjectAccessor::GetCreature(*me, warningGuid))
                            warning->DespawnOrUnsummon();
                    });
                }

                void WarnPoisonLine(Creature& he, Player& target)
                {
                    Position const origin = he.GetPosition();
                    float const direction = origin.GetAngle(&target);
                    he.SetFacingTo(direction);
                    he.TextEmote("He prepares a line of poison. Step sideways!", nullptr, true);
                    float markedLength = 0.0f;
                    for (float distance = 2.5f; distance <= PoisonLineLength; distance += 5.0f)
                    {
                        Position marker;
                        if (!ProjectToArenaGround(he, origin, direction, distance, marker))
                            break;
                        marker.SetOrientation(direction);
                        ShowGroundTelegraph(marker, PoisonLineVisualKit, FormationWarning);
                        markedLength = std::min(PoisonLineLength, distance + 2.5f);
                    }

                    if (markedLength == 0.0f)
                        return;

                    formationAttacks.Schedule(FormationWarning, [this, origin, direction, markedLength](TaskContext)
                    {
                        if (Creature* source = GetStationedProtector(NPC_HE_SOFTFOOT))
                        {
                            for (auto const& reference : source->GetMap()->GetPlayers())
                                if (Player* player = reference.GetSource())
                                    if (IsFormationPlayer(*source, *player) && IsInPoisonLine(origin, direction, markedLength, *player))
                                        source->CastCustomSpell(player, SPELL_MARK_OF_ANGUISH_DAMAGE, &PoisonLineDamage, nullptr, nullptr, true);
                        }
                    });
                }

                void WarnCalamity(Creature& sun, Player const& target)
                {
                    Position const origin = sun.GetPosition();
                    float const direction = origin.GetAngle(&target);
                    sun.SetFacingTo(direction);
                    sun.TextEmote("Calamity is gathering. Move behind Sun!", nullptr, true);
                    for (uint8 i = 0; i <= 6; ++i)
                    {
                        float const angle = direction - CalamityHalfAngle + float(M_PI) * i / 6.0f;
                        Position marker;
                        if (ProjectToArenaGround(sun, origin, angle, CalamityInitialRadius, marker))
                            ShowGroundTelegraph(marker, NymueFrontalVisualKit, FormationWarning);
                    }

                    formationAttacks.Schedule(FormationWarning, [this, origin, direction](TaskContext)
                    {
                        if (Creature* source = GetStationedProtector(NPC_SUN_TENDERHEART))
                            StartCalamity(*source, origin, direction);
                    });
                }

                void StartCalamity(Creature& sun, Position const& origin, float direction)
                {
                    sun.SetFacingTo(direction);
                    for (uint8 i = 0; i <= 24; ++i)
                    {
                        float const angle = direction - CalamityHalfAngle + float(M_PI) * i / 24.0f;
                        Position marker;
                        if (!ProjectToArenaGround(sun, origin, angle, CalamityInitialRadius, marker))
                            continue;

                        marker.SetOrientation(angle);
                        CreateFormationArea(marker, SPELL_CALAMITY, Seconds(5));
                    }

                    formationAttacks.Schedule(Milliseconds(100), [this, origin, direction, radius = CalamityInitialRadius,
                        hitPlayers = std::vector<ObjectGuid>()](TaskContext context) mutable
                    {
                        Creature* source = GetStationedProtector(NPC_SUN_TENDERHEART);
                        if (!source)
                            return;

                        SpellInfo const* wave = sSpellMgr->GetSpellInfo(SPELL_CALAMITY_DAMAGE, source->GetMap()->GetDifficulty());
                        if (!wave)
                            return;

                        int32 const waveDamagePct = wave->Effects[EFFECT_0].BasePoints * (100 + GroundDamageBonusPct) / 100;
                        float const nextRadius = std::min(CalamityMaxRadius, radius + CalamitySpeed / 10.0f);
                        for (auto const& reference : source->GetMap()->GetPlayers())
                            if (Player* player = reference.GetSource())
                            {
                                float const distance = origin.GetExactDist2d(player);
                                if (IsFormationPlayer(*source, *player) && distance >= radius - 1.5f &&
                                    distance <= nextRadius + 1.5f && IsInCalamityArc(origin.GetAngle(player), direction) &&
                                    std::find(hitPlayers.begin(), hitPlayers.end(), player->GetGUID()) == hitPlayers.end())
                                {
                                    source->CastCustomSpell(player, SPELL_CALAMITY_DAMAGE, &waveDamagePct, nullptr, nullptr, true);
                                    hitPlayers.push_back(player->GetGUID());
                                }
                            }

                        radius = nextRadius;
                        if (radius < CalamityMaxRadius)
                            context.Repeat(Milliseconds(100));
                    });
                }

                Player* FindLivingRaidPlayer()
                {
                    for (auto const& reference : me->GetMap()->GetPlayers())
                        if (Player* player = reference.GetSource())
                            if (player->IsAlive() && !player->IsGameMaster() && me->IsWithinDistInMap(player, 200.0f))
                                return player;

                    return nullptr;
                }

                bool AreAllProtectorsDefeated()
                {
                    for (uint32 entry : protectorsList)
                    {
                        Creature* protector = GetProtector(*me, entry);
                        if (!protector || !protector->IsAlive() || !protector->IsAIEnabled || !protector->AI()->GetData(TYPE_BOND_OF_LOTUS))
                            return false;
                    }

                    return true;
                }

                void FinishEncounter(Player& player)
                {
                    for (uint32 entry : protectorsList)
                        if (entry != me->GetEntry())
                            if (Creature* protector = GetProtector(*me, entry))
                                player.Kill(protector);

                    player.Kill(me);
                    if (Creature* lorewalkerCho = me->FindNearestCreature(NPC_LOREWALKER_CHO, 100.0f))
                        lorewalkerCho->AI()->DoAction(ACTION_CHO_PAST_PROTECTORS);
                }

                bool HasLivingMeasuresSpirit() const
                {
                    for (ObjectGuid const& guid : summons)
                        if (Creature* spirit = ObjectAccessor::GetCreature(*me, guid))
                            if (spirit->IsAlive() && invRookDespairType.count(spirit->GetEntry()))
                                return true;

                    return false;
                }
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new boss_rook_stonetoeAI(creature);
        }
};

// He Softfoot 71479.
class boss_he_softfoot : public CreatureScript
{
    public:
        boss_he_softfoot() : CreatureScript("boss_he_softfoot") { }

        struct boss_he_softfootAI : public BossAI
        {
            boss_he_softfootAI(Creature* creature) : BossAI(creature, DATA_FALLEN_PROTECTORS) { }

            MeasuresState measuresState = MeasuresState::FirstReady;
            bool lotusScheduled = false;
            bool hasEvade;
            ObjectGuid noxGUID;

            void Reset() override
            {
                events.Reset();
                summons.DespawnAll();
                scheduler.CancelAll();
                me->SetReactState(REACT_DEFENSIVE);
                SetCombatMovement(false);

                measuresState = MeasuresState::FirstReady;
                lotusScheduled = false;
                me->SetStandState(UNIT_STAND_STATE_STAND);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                hasEvade = false;
                noxGUID = ObjectGuid::Empty;

                _Reset();

                scheduler
                    .Schedule(Seconds(1), [this](TaskContext context)
                {
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_NON_ATTACKABLE);
                });

                // Heroic
                if (IsHeroic())
                {
                    me->SetTotalAuraEffectValue(SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK, 1.35f);
                    me->UpdateCastingSpeed();
                    me->UpdateHasteRegen();
                }
            }

            void JustEngagedWith(Unit* /*who*/) override
            {
                PlaceProtectorAtStation(*me);
                me->SetReactState(REACT_AGGRESSIVE);

                if (Creature* rookStonetoe = me->FindNearestCreature(NPC_ROOK_STONETOE, 300.0f, true))
                    if (!rookStonetoe->IsInCombat())
                        rookStonetoe->AI()->DoZoneInCombat();
                if (Creature* sunTenderheart = me->FindNearestCreature(NPC_SUN_TENDERHEART, 300.0f, true))
                    if (!sunTenderheart->IsInCombat())
                        sunTenderheart->AI()->DoZoneInCombat();

                if (instance)
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

                _JustEngagedWith();
            }

            void SpellHit(Unit* caster, const SpellInfo* spell) override
            {
                if (instance && spell->HasEffect(SPELL_EFFECT_ATTACK_ME))
                {
                    me->RemoveAurasDueToSpell(SPELL_HE_FIXATE);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_HE_FIXATE);
                }

            }

            void SetGUID(ObjectGuid guid, int32 /*type*/) override
            {
                noxGUID = guid;
            }

            ObjectGuid GetGUID(int32 /*type*/) const override
            {
                return noxGUID;
            }

            void DamageDealt(Unit* victim, uint32& damage, DamageEffectType damageType) override
            {
                if (!victim)
                    return;

                if (victim->GetGUID() != GetGUID(0))
                    SetGUID(victim->GetGUID(), 0);
                if (victim->ToPlayer() && damageType != NODAMAGE)
                    damage = ScaleProtectorPressure(*me, *victim, SPELL_HE_REACH, damage);
            }

            SpellMissInfo SpellHitResult(Unit* attacker, SpellInfo const* spell, Spell const* /*instance*/) override
            {
                return CheckProtectorSpellRange(*me, attacker, spell);
            }

            void DamageTaken(Unit* attacker, uint32& damage) override
            {
                Player* player = GetProtectorAttacker(attacker);
                if (!player || !IsWithinProtectorRange(*me, *player))
                {
                    damage = 0;
                    return;
                }

                bool const defeated = HandleProtectorDamage(*me, damage, events, EVENT_HE_DESPERATE_MEASURES, measuresState, lotusScheduled);
                if (!defeated)
                    return;

                Talk(TALK_HE_BOND_OF_GOLDEN_LOTUS_ANN);
                Talk(TALK_HE_BOND_OF_GOLDEN_LOTUS);
                scheduler.CancelAll();
                me->RemoveAllAreasTrigger();
                if (instance)
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_HE_GARROTE);
            }

            void JustSummoned(Creature* summon) override
            {
                summons.Summon(summon);
                summon->setActive(true);

                if (summon->GetEntry() != NPC_EMBODIED_ANGUISH && me->IsInCombat())
                    summon->SetInCombatWithZone();
            }

            void DespawnSummon(uint32 entry)
            {
                std::list<Creature*> summonsList;
                GetCreatureListWithEntryInGrid(summonsList, me, entry, 200.0f);

                for (auto&& itr : summonsList)
                    itr->DespawnOrUnsummon();
            }

            uint32 GetData(uint32 type) const override
            {
                if (type == TYPE_BOND_OF_LOTUS)
                    return lotusScheduled ? 1 : 0;
                if (type == DATA_PROTECTOR_MEASURES)
                    return uint32(measuresState);

                return 0;
            }

            void EnterEvadeMode(EvadeReason why = EVADE_REASON_OTHER) override
            {
                if (hasEvade)
                    return;

                hasEvade = true;

                if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);

                me->AddUnitState(UNIT_STATE_EVADE);

                _EnterEvadeMode();
                BossAI::EnterEvadeMode();
                me->RemoveAllAreasTrigger();
                scheduler.CancelAll();

                summons.DespawnAll();

                if (instance)
                {
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_HE_GARROTE);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_HE_GOUGE_DMG_STUN);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MARK_OF_ANGUISH_MAIN);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MARK_OF_ANGUISH_TRANSFER);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHADOW_WEAKNESS);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEBILITATION);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                    instance->DoRemoveBloodLustDebuffSpellOnPlayers();
                }

                // Evade Encounter
                for (auto&& itr : protectorsList)
                    if (Creature* fallenProtector = ObjectAccessor::GetCreature(*me, instance ? instance->GetGuidData(itr) : ObjectGuid::Empty))
                        fallenProtector->AI()->EnterEvadeMode();

                _EnterEvadeMode();

                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_NON_ATTACKABLE);
                _DespawnAtEvade();
            }

            void JustReachedHome() override
            {
                me->ClearUnitState(UNIT_STATE_EVADE);

                _JustReachedHome();
            }

            void JustDied(Unit* killer) override
            {
                events.Reset();
                summons.DespawnAll();
                scheduler.CancelAll();

                if (instance)
                {
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_HE_GARROTE);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_HE_GOUGE_DMG_STUN);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MARK_OF_ANGUISH_MAIN);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MARK_OF_ANGUISH_TRANSFER);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHADOW_WEAKNESS);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEBILITATION);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                    instance->DoRemoveBloodLustDebuffSpellOnPlayers();
                }

                me->RemoveAllAreasTrigger();
            }

            void UpdateAI(uint32 diff) override
            {
                scheduler.Update(diff);

                if (lotusScheduled || !UpdateVictim())
                    return;

                events.Update(diff);

                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                while (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_HE_DESPERATE_MEASURES:
                            if (!StartProtectorMeasures(*me, events, EVENT_HE_DESPERATE_MEASURES, measuresState))
                                break;

                            Talk(TALK_HE_DESPERATE);
                            Talk(TALK_HE_DESPERATE_ANN);

                            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);

                            me->AddAura(SPELL_ROOT_GENERIC, me);

                            me->AddAura(SPELL_MARK_OF_ANGUISH_VISUAL, me);

                            me->SummonCreature(NPC_EMBODIED_ANGUISH, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);

                            scheduler.Schedule(AnguishLifetime, [this](TaskContext)
                            {
                                summons.DespawnEntry(NPC_EMBODIED_ANGUISH);
                                me->RemoveAurasDueToSpell(SPELL_ROOT_GENERIC);
                                me->RemoveAurasDueToSpell(SPELL_MARK_OF_ANGUISH_VISUAL);
                                CompleteProtectorMeasures(measuresState);
                                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);

                                if (measuresState == MeasuresState::Finished)
                                {
                                    SetCombatMovement(true);
                                    DoStartMovement(me->GetVictim());
                                }
                                else
                                    PlaceProtectorAtStation(*me);
                            });
                            break;
                    }
                }

                if (!IsMeasuresActive(measuresState) && !IsMeasuresPending(measuresState))
                    DoMeleeAttackIfReady();

                EnterEvadeIfOutOfCombatArea(diff);
            }
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new boss_he_softfootAI(creature);
        }
};

// Sun Tenderheart 71480.
class boss_sun_tenderheart : public CreatureScript
{
    public:
        boss_sun_tenderheart() : CreatureScript("boss_sun_tenderheart") { }

        struct boss_sun_tenderheartAI : public BossAI
        {
            boss_sun_tenderheartAI(Creature* creature) : BossAI(creature, DATA_FALLEN_PROTECTORS) 
            {
                SetCombatMovement(false);
            }

            MeasuresState measuresState = MeasuresState::FirstReady;
            bool lotusScheduled = false;
            ObjectGuid shadowWordTargetGUID;
            ObjectGuid closeShockTarget;
            bool hasEvade;

            void Reset() override
            {
                events.Reset();
                summons.DespawnAll();
                scheduler.CancelAll();
                me->SetReactState(REACT_DEFENSIVE);
                SetCombatMovement(false);

                measuresState = MeasuresState::FirstReady;
                lotusScheduled = false;
                me->SetStandState(UNIT_STAND_STATE_STAND);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                hasEvade       = false;
                shadowWordTargetGUID = ObjectGuid::Empty;
                closeShockTarget = ObjectGuid::Empty;

                _Reset();

                scheduler
                    .Schedule(Seconds(1), [this](TaskContext context)
                {
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_NON_ATTACKABLE);
                });
            }

            void SetGUID(ObjectGuid guid, int32 /*type*/) override
            {
                shadowWordTargetGUID = guid;
            }

            ObjectGuid GetGUID(int32 type) const override
            {
                return type == DATA_SUN_SHOCK_TARGET ? closeShockTarget : shadowWordTargetGUID;
            }

            void JustEngagedWith(Unit* /*who*/) override
            {
                PlaceProtectorAtStation(*me);
                me->SetReactState(REACT_AGGRESSIVE);

                if (Creature* rookStonetoe = me->FindNearestCreature(NPC_ROOK_STONETOE, 300.0f, true))
                    if (!rookStonetoe->IsInCombat())
                        rookStonetoe->AI()->DoZoneInCombat();
                if (Creature* heSoftfoot = me->FindNearestCreature(NPC_HE_SOFTFOOT, 300.0f, true))
                    if (!heSoftfoot->IsInCombat())
                        heSoftfoot->AI()->DoZoneInCombat();

                if (instance)
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

                events.ScheduleEvent(EVENT_SUN_CLOSE_SHOCK, SunShockCooldown);
                _JustEngagedWith();
            }

            void DamageDealt(Unit* victim, uint32& damage, DamageEffectType damageType) override
            {
                if (victim && victim->ToPlayer() && damageType != NODAMAGE)
                    damage = ScaleProtectorPressure(*me, *victim, SPELL_SUN_REACH, damage);
            }

            SpellMissInfo SpellHitResult(Unit* attacker, SpellInfo const* spell, Spell const* /*instance*/) override
            {
                return CheckProtectorSpellRange(*me, attacker, spell);
            }

            void DamageTaken(Unit* attacker, uint32& damage) override
            {
                Player* player = GetProtectorAttacker(attacker);
                if (!player || !IsWithinProtectorRange(*me, *player))
                {
                    damage = 0;
                    return;
                }

                bool const defeated = HandleProtectorDamage(*me, damage, events, EVENT_SUN_DESPERATE_MEASURES, measuresState, lotusScheduled);
                if (IsMeasuresPending(measuresState))
                    me->InterruptNonMeleeSpells(false, SPELL_CORRUPTION_SHOCK);
                if (!defeated)
                    return;

                Talk(TALK_SUN_BOND_OF_GOLDEN_LOTUS_ANN);
                Talk(TALK_SUN_BOND_OF_GOLDEN_LOTUS);
                scheduler.CancelAll();
                me->RemoveAllAreasTrigger();
                if (instance)
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHADOW_WORD_BANE_HIT);
            }

            void JustSummoned(Creature* summon) override
            {
                summons.Summon(summon);
                summon->setActive(true);

                if (me->IsInCombat())
                    summon->SetInCombatWithZone();
            }

            void DespawnSummon(uint32 entry)
            {
                std::list<Creature*> summonsList;
                GetCreatureListWithEntryInGrid(summonsList, me, entry, 200.0f);

                for (auto&& itr : summonsList)
                    itr->DespawnOrUnsummon();
            }

            void KilledUnit(Unit* victim) override
            {
                /*if (victim->GetTypeId() == TYPEID_PLAYER)
                    Talk(SUN_SAY_KILL);*/
            }

            uint32 GetData(uint32 type) const override
            {
                if (type == TYPE_BOND_OF_LOTUS)
                    return lotusScheduled ? 1 : 0;
                if (type == DATA_PROTECTOR_MEASURES)
                    return uint32(measuresState);

                return 0;
            }

            void EnterEvadeMode(EvadeReason why = EVADE_REASON_OTHER) override
            {
                if (hasEvade)
                    return;

                hasEvade = true;

                if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);

                DespawnSummon(NPC_DESPAIR_SPAWN);
                DespawnSummon(NPC_DESPERATION_SPAWN);

                _EnterEvadeMode();
                BossAI::EnterEvadeMode();

                summons.DespawnAll();
                me->RemoveAllAreasTrigger();
                scheduler.CancelAll();

                if (instance)
                {
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHADOW_WORD_BANE_HIT);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHADOW_WORD_BANE_JUMP);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                    instance->DoRemoveBloodLustDebuffSpellOnPlayers();
                }

                // Evade Encounter
                for (auto&& itr : protectorsList)
                    if (Creature* fallenProtector = ObjectAccessor::GetCreature(*me, instance ? instance->GetGuidData(itr) : ObjectGuid::Empty))
                        fallenProtector->AI()->EnterEvadeMode();

                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_NON_ATTACKABLE);
                _DespawnAtEvade();
            }

            void JustReachedHome() override
            {
                me->ClearUnitState(UNIT_STATE_EVADE);

                _JustReachedHome();
            }

            void JustDied(Unit* killer) override
            {
                events.Reset();
                summons.DespawnAll();
                scheduler.CancelAll();

                if (instance)
                {
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHADOW_WORD_BANE_HIT);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHADOW_WORD_BANE_JUMP);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                    instance->DoRemoveBloodLustDebuffSpellOnPlayers();
                }
            }

            void UpdateAI(uint32 diff) override
            {
                scheduler.Update(diff);

                if (lotusScheduled || !UpdateVictim())
                    return;

                events.Update(diff);

                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                while (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_SUN_CLOSE_SHOCK:
                            if (!HasProtectorMeasures(*me, true))
                                if (Player* target = FindPlayerInProtectorRange(*me))
                                {
                                    closeShockTarget = target->GetGUID();
                                    me->TextEmote("Interrupt Sun's Corruption Shock!", target, true);
                                    DoCast(me, SPELL_CORRUPTION_SHOCK);
                                    events.ScheduleEvent(EVENT_SUN_CLOSE_SHOCK, SunShockCooldown);
                                    break;
                                }
                            events.ScheduleEvent(EVENT_SUN_CLOSE_SHOCK, LocalAttackRetry);
                            break;

                        case EVENT_SUN_DESPERATE_MEASURES:
                        {
                            if (!StartProtectorMeasures(*me, events, EVENT_SUN_DESPERATE_MEASURES, measuresState))
                                break;

                            Talk(TALK_SUN_DESPERATE_ANN);

                            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);

                            // Both meditation phases use the open center of the arena.
                            RelocateProtector(*me, fallenProtectorsCenterPos);
                            me->AddAura(SPELL_ROOT_GENERIC, me);

                            me->AddAura(SPELL_DARK_MEDITATION_VISUAL, me);

                            DoCast(me, SPELL_DARK_MEDITATION, true);

                            for (uint32 entry : { NPC_EMBODIED_DESPAIR, NPC_EMBODIED_DESPERATION })
                            {
                                float const direction = entry == NPC_EMBODIED_DESPAIR ? 1.0f : -1.0f;
                                Position const landing = { me->GetPositionX() + 7.0f * direction, me->GetPositionY(), me->GetPositionZ(), me->GetOrientation() };
                                if (Creature* spirit = me->SummonCreature(entry, landing.GetPositionX(), landing.GetPositionY(),
                                    landing.GetPositionZ() + 10.0f, landing.GetOrientation(), TEMPSUMMON_CORPSE_DESPAWN))
                                    spirit->GetMotionMaster()->MoveJump(landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ(),
                                        15.0f, 15.0f, EVENT_JUMP);
                            }

                            scheduler
                                .Schedule(Seconds(1), [this](TaskContext context)
                            {
                                if (!me->FindNearestCreature(NPC_EMBODIED_DESPAIR, 300.0f, true) && !me->FindNearestCreature(NPC_EMBODIED_DESPERATION, 300.0f, true))
                                {
                                    me->RemoveAurasDueToSpell(SPELL_ROOT_GENERIC);

                                    me->RemoveAurasDueToSpell(SPELL_DARK_MEDITATION_VISUAL);
                                    CompleteProtectorMeasures(measuresState);
                                    me->RemoveAurasDueToSpell(SPELL_DARK_MEDITATION);
                                    me->RemoveAllAreasTrigger();

                                    // Remove Meditative Field effect from players.
                                    if (instance)
                                        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DARK_MEDITATION_DMG_RED);

                                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);

                                    if (measuresState == MeasuresState::Finished)
                                    {
                                        SetCombatMovement(true);
                                        DoStartMovement(me->GetVictim());
                                    }
                                    else
                                        PlaceProtectorAtStation(*me);
                                }
                                else
                                    context.Repeat(Seconds(1));
                            });
                            break;
                        }
                    }
                }

                if (!IsMeasuresActive(measuresState) && !IsMeasuresPending(measuresState))
                    DoMeleeAttackIfReady();
            }

        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new boss_sun_tenderheartAI(creature);
        }
};

struct npc_rook_measures_spirit : public ScriptedAI
{
    npc_rook_measures_spirit(Creature* creature, uint32 firstEvent, Milliseconds firstDelay)
        : ScriptedAI(creature), firstEvent(firstEvent), firstDelay(firstDelay) { }

    void Reset() override
    {
        scheduler.CancelAll();
        events.Reset();
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);

        if (activated)
        {
            events.ScheduleEvent(firstEvent, firstDelay);
            return;
        }

            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_IMMUNE_TO_PC);
        if (combatSpirit)
            WaitForLanding();
    }

    void IsSummonedBy(Unit* summoner) override
    {
        if (summoner->GetEntry() != NPC_ROOK_STONETOE)
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            return;
        }

        auto const landing = invRookDespairType.find(me->GetEntry());
        if (landing == invRookDespairType.end())
            return;

        combatSpirit = true;
        me->SetHomePosition(landing->second);
        WaitForLanding();
    }

    uint32 GetData(uint32 type) const override
    {
        return type == TYPE_EMBODIED_TRIGGER && !combatSpirit;
    }

    void JustEngagedWith(Unit* /*who*/) override { }

    void JustDied(Unit* /*killer*/) override
    {
        RemoveEncounterFrame();
    }

    void Unsummoned() override
    {
        RemoveEncounterFrame();
    }

protected:
    TaskScheduler scheduler;
    EventMap events;

private:
    static constexpr Milliseconds LandingCheckInterval = 200ms;
    static constexpr Milliseconds LandingTimeout = 3s;
    static constexpr float LandingTolerance = 1.0f;

    uint32 const firstEvent;
    Milliseconds const firstDelay;
    bool combatSpirit = false;
    bool activated = false;
    bool hasEncounterFrame = false;

    void WaitForLanding()
    {
        if (IsHeroic())
            scheduler.Schedule(Seconds(1), [this](TaskContext) { DoCast(me, SPELL_SHARED_TORMENT); });

        // Check position independently of the jump's movement callback.
        scheduler.Schedule(LandingCheckInterval, [this](TaskContext context)
        {
            Position const& landing = me->GetHomePosition();
            if (me->GetExactDist(landing) > LandingTolerance)
            {
                if (LandingCheckInterval * (context.GetRepeatCounter() + 1) < LandingTimeout)
                {
                    context.Repeat(LandingCheckInterval);
                    return;
                }

                me->GetMotionMaster()->Clear();
                RelocateProtector(*me, landing);
            }

            activated = true;
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC |
                UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            me->SetVisible(true);

            if (Creature* sun = GetProtector(*me, NPC_SUN_TENDERHEART))
                me->SetFacingTo(me->GetAngle(sun));

            me->SetReactState(REACT_AGGRESSIVE);
            DoZoneInCombat(me, 100.0f);
            events.ScheduleEvent(firstEvent, firstDelay);
            if (InstanceScript* instance = me->GetInstanceScript())
            {
                instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
                hasEncounterFrame = true;
            }
        });
    }

    void RemoveEncounterFrame()
    {
        if (hasEncounterFrame)
            if (InstanceScript* instance = me->GetInstanceScript())
            {
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                hasEncounterFrame = false;
            }
    }
};

// Embodied Misery 71476.
struct npc_embodied_misery : public npc_rook_measures_spirit
{
    npc_embodied_misery(Creature* creature)
        : npc_rook_measures_spirit(creature, EVENT_DEFILED_GROUND, 8s) { }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_DEFILED_GROUND:
                    if (Unit* target = me->GetVictim())
                        DoCast(target, SPELL_DEFILED_GROUND);

                    events.ScheduleEvent(EVENT_DEFILED_GROUND, 10500);
                    break;

                default: break;
            }
        }

        DoMeleeAttackIfReady();
    }
};

// Embodied Sorrow 71481.
struct npc_embodied_sorrow : public npc_rook_measures_spirit
{
    npc_embodied_sorrow(Creature* creature)
        : npc_rook_measures_spirit(creature, EVENT_INFERNO_STRIKE, 3s)
    {
        SetCombatMovement(false);
    }

    void StartInfernoStrike(Unit& target)
    {
        Creature* marker = SummonGroundMarker(*me, target.GetPosition(), Milliseconds(2500));
        if (!marker)
            return;

        if (SpellInfo const* strike = sSpellMgr->GetSpellInfo(SPELL_INFERNO_STRIKE, me->GetMap()->GetDifficulty()))
            if (strike->SpellVisual[0])
                me->SendPlaySpellVisual(strike->SpellVisual[0], marker->GetGUID(), 1.0f);
        me->TextEmote("Inferno Strike is about to hit the marked ground!", nullptr, true);

        ObjectGuid const markerGuid = marker->GetGUID();
        scheduler.Schedule(InfernoWarningDelay, [this, markerGuid](TaskContext)
        {
            if (Creature* strikeTarget = ObjectAccessor::GetCreature(*me, markerGuid))
                DoCast(strikeTarget, SPELL_INFERNO_STRIKE, true);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_INFERNO_STRIKE:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                        StartInfernoStrike(*target);

                    events.ScheduleEvent(EVENT_INFERNO_STRIKE, 9500);
                    break;

                default: break;
            }
        }
    }
};

// Embodied Gloom 71477.
struct npc_embodied_gloom : public npc_rook_measures_spirit
{
    npc_embodied_gloom(Creature* creature)
        : npc_rook_measures_spirit(creature, EVENT_CORRUPTION_SHOCK_CHAIN, 1500ms) { }

    void AttackStart(Unit* target) override
    {
        if (!target)
            return;

        if (me->Attack(target, false))
            DoStartNoMovement(target);
    }

    void CastInterrupted(SpellInfo const* spell) override
    {
        events.RescheduleEvent(EVENT_CORRUPTION_SHOCK_CHAIN, 6 * IN_MILLISECONDS);

        if (Unit* vict = me->GetVictim())
            me->GetMotionMaster()->MoveChase(vict);
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CORRUPTION_SHOCK_CHAIN:
                    me->StopMoving();

                    if (Unit* vict = me->GetVictim())
                    {
                        if (me->GetExactDist2d(vict) > 50.0f)
                            DoStartMovement(vict);
                        else
                            DoStartNoMovement(vict);
                    }

                    if (!IsHeroic()) // Corruption Shock on Normal.
                        DoCast(me, SPELL_CORRUPTION_SHOCK);
                    else // Corruption Chain on Heroic.
                    {
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, CasterSpecTargetSelector()))
                            DoCast(target, SPELL_CORRUPTION_CHAIN);
                        else if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                            DoCast(target, SPELL_CORRUPTION_CHAIN);
                    }
                    events.ScheduleEvent(EVENT_CORRUPTION_SHOCK_CHAIN, 3 * IN_MILLISECONDS);
                    break;
                
                default: break;
            }
        }

        DoMeleeAttackIfReady();
    }
};

// Embodied Anguish 71478.
struct npc_embodied_anguish : public ScriptedAI
{
    npc_embodied_anguish(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_DISABLE_MOVE);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
        me->SetWalk(false);
        me->SetSpeed(MOVE_RUN, AnguishRunSpeed);
    }

    void IsSummonedBy(Unit* summoner) override
    {
        if (summoner->GetEntry() != NPC_HE_SOFTFOOT)
            return;

        startedAt = getMSTime();
        active = true;
        me->TextEmote("Embodied Anguish is about to give chase. Run!", nullptr, true);
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override
    {
        damage = 0;
    }

    void AttackStart(Unit* /*target*/) override { }

    void JustDied(Unit* /*killer*/) override { EndPursuit(); }
    void Unsummoned() override { EndPursuit(); }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!active)
            return;

        Milliseconds const elapsed(getMSTimeDiff(startedAt, getMSTime()));
        if (elapsed < AnguishWarning || elapsed >= AnguishLifetime)
            return;

        Player* target = ObjectAccessor::GetPlayer(*me, targetGuid);
        if (!target || !target->IsAlive() || target->IsGameMaster() || !me->InSamePhase(target))
        {
            target = FindPursuitTarget();
            if (!target)
            {
                me->AttackStop();
                me->GetMotionMaster()->MoveIdle();
                return;
            }

            targetGuid = target->GetGUID();
            me->TextEmote("Embodied Anguish pursues its prey!", target, true);
        }

        if (me->GetVictim() != target)
        {
            if (me->Attack(target, false))
                me->GetMotionMaster()->MoveChase(target);
        }
        else if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != CHASE_MOTION_TYPE)
            me->GetMotionMaster()->MoveChase(target);

        if (me->IsWithinMeleeRange(target) && me->IsWithinLOSInMap(target))
        {
            me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK2HTIGHT);
            me->Kill(target, true, sSpellMgr->GetSpellInfo(SPELL_MARK_OF_ANGUISH_DAMAGE));
        }
    }

private:
    uint32 startedAt = 0;
    bool active = false;
    ObjectGuid targetGuid;

    Player* FindPursuitTarget() const
    {
        Player* nearest = nullptr;
        float nearestDistance = AnguishTargetRange;
        for (auto const& reference : me->GetMap()->GetPlayers())
            if (Player* player = reference.GetSource())
                if (IsFormationPlayer(*me, *player))
                {
                    float const distance = me->GetExactDist(player);
                    if (distance < nearestDistance)
                    {
                        nearest = player;
                        nearestDistance = distance;
                    }
                }

        return nearest;
    }

    void EndPursuit()
    {
        if (!active)
            return;

        active = false;
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }
};

// Embodied Despair and Desperation.
struct npc_meditation_spirit : public ScriptedAI
{
    npc_meditation_spirit(Creature* creature, uint32 spawnEntry)
        : ScriptedAI(creature), summons(me), spawnEntry(spawnEntry)
    {
        SetCombatMovement(false);
    }

    SummonList summons;
    uint32 const spawnEntry;

    void Reset() override
    {
        summons.DespawnAll();
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE | UNIT_FLAG_NON_ATTACKABLE);
    }

    void MovementInform(uint32 /*type*/, uint32 pointId) override
    {
        if (pointId != EVENT_JUMP)
            return;

        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        Creature* sun = GetProtector(*me, NPC_SUN_TENDERHEART);
        if (!sun)
            return;

        float const side = spawnEntry == NPC_DESPAIR_SPAWN ? 1.0f : -1.0f;
        for (int32 column = 0; column < MeditationSpawnsPerSpirit; ++column)
        {
            float const offset = float(column - MeditationSpawnsPerSpirit / 2) * 2.0f;
            if (Creature* spawn = me->SummonCreature(spawnEntry, me->GetPositionX(), me->GetPositionY() + offset,
                me->GetPositionZ(), me->GetOrientation(), TEMPSUMMON_CORPSE_DESPAWN))
                spawn->GetMotionMaster()->MovePoint(POINT_MEDITATION_SPAWN, sun->GetPositionX() + 2.0f * side,
                    sun->GetPositionY() + offset, sun->GetPositionZ(), false);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        summons.DespawnAll();
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void Unsummoned() override
    {
        summons.DespawnAll();
        if (me->IsAlive())
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

struct npc_embodied_despair : public npc_meditation_spirit
{
    npc_embodied_despair(Creature* creature) : npc_meditation_spirit(creature, NPC_DESPAIR_SPAWN) { }
};

struct npc_embodied_desperation : public npc_meditation_spirit
{
    npc_embodied_desperation(Creature* creature) : npc_meditation_spirit(creature, NPC_DESPERATION_SPAWN) { }
};

struct npc_meditation_spawn : public ScriptedAI
{
    npc_meditation_spawn(Creature* creature) : ScriptedAI(creature) { SetCombatMovement(false); }

    ObjectGuid summonerGuid;

    void IsSummonedBy(Unit* summoner) override
    {
        summonerGuid = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || pointId != POINT_MEDITATION_SPAWN)
            return;

        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (Creature* spirit = ObjectAccessor::GetCreature(*me, summonerGuid))
            if (attacker && spirit->IsAlive())
            {
                // Each of the three spawns can take off a third of its parent's full health.
                uint32 const spawnHealth = me->GetMaxHealth();
                uint32 const damageTaken = std::min<uint32>(damage, me->GetHealth());
                uint32 const priorDamage = spawnHealth - me->GetHealth();
                uint64 const share = (uint64(spirit->GetMaxHealth()) + MeditationSpawnsPerSpirit - 1) / MeditationSpawnsPerSpirit;
                uint32 const mirroredDamage = uint32((priorDamage + damageTaken) * share / spawnHealth - priorDamage * share / spawnHealth);
                if (mirroredDamage < spirit->GetHealth())
                {
                    spirit->ModifyHealth(-int32(mirroredDamage));
                    return;
                }

                Player* owner = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
                ObjectGuid const attackerGuid = owner ? owner->GetGUID() : attacker->GetGUID();
                spirit->AddDelayedEvent(1, [spirit, attackerGuid]()
                {
                    if (!spirit->IsAlive())
                        return;

                    Unit* killer = ObjectAccessor::GetUnit(*spirit, attackerGuid);
                    (killer ? killer : spirit)->Kill(spirit, false);
                });
            }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }
};

// Golden Lotus Trigger 71711, 71684, 71686
struct npc_golden_lotus_trigger : public ScriptedAI
{
    npc_golden_lotus_trigger(Creature* creature) : ScriptedAI(creature), summons(me) { }

    TaskScheduler scheduler;
    SummonList summons;

    void Reset() override
    {
        scheduler.CancelAll();
        summons.DespawnAll();
        me->SetDisplayFromModel(1);
        me->SetVisible(false);

        scheduler
            .Schedule(Milliseconds(2500), [this](TaskContext context)
        {
            if (Creature* embodiedSpirit = me->SummonCreature(goldenLotusCorrupedType.find(me->GetEntry())->second, *me, TEMPSUMMON_MANUAL_DESPAWN))
                embodiedSpirit->CastSpell(me, VEHICLE_SPELL_RIDE_HARDCODED, true);

            if (Creature* sun = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(NPC_SUN_TENDERHEART) : ObjectGuid::Empty))
            {
                float dist = me->GetExactDist2d(sun);
                float x, y;

                // spin round sun traj
                Movement::MoveSplineInit init(me);
                for (uint8 i = 1; i < 25; ++i)
                {
                    x = sun->GetPositionX() + dist * cos(Position::NormalizeOrientation(me->GetAngle(sun->GetPositionX(), sun->GetPositionY()) + (i * M_PI / 12) - M_PI));
                    y = sun->GetPositionY() + dist * sin(Position::NormalizeOrientation(me->GetAngle(sun->GetPositionX(), sun->GetPositionY()) + (i * M_PI / 12) - M_PI));
                    init.Path().push_back(G3D::Vector3(x, y, me->GetPositionZ()));
                }

                init.SetUncompressed();
                init.SetWalk(true);
                init.SetCyclic();
                init.Launch();
            }
        });
    }

    void JustSummoned(Creature* spirit) override
    {
        summons.Summon(spirit);
        spirit->SetVisible(false);
        spirit->SetReactState(REACT_PASSIVE);
    }

    void SummonedCreatureDespawn(Creature* spirit) override
    {
        summons.Despawn(spirit);
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }
};

// Corrupted Brew (Boss cast) 143019.
class spell_rook_corrupted_brew : public SpellScript
{
    PrepareSpellScript(spell_rook_corrupted_brew);

    std::list<WorldObject*> m_targets;

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
        {
            if (GetCaster()->GetMap()->IsHeroic())
            {
                uint32 power = GetCaster()->GetAura(SPELL_CORRUPTED_BREW_OVERPOWER) ? GetCaster()->GetAura(SPELL_CORRUPTED_BREW_OVERPOWER)->GetStackAmount() : 0;
                
                if (power > 7)
                    power = 7;

                uint32 spellId = invCorruptedBrewType.find(power)->second;
                GetCaster()->CastSpell(target, spellId, true);

            }
            else
                GetCaster()->CastSpell(target, SPELL_CORRUPTED_BREW_MISSILE, true);
        }
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector());
        targets.remove_if(MeeleSpecTargetSelector());

        uint8 targetsCount = GetCaster()->GetMap()->Is25ManRaid() ? 3 : 1;

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetsCount = 1; // min 1, max 3
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 14)
                targetsCount++;

            if (totalPlayersCount > 19)
                targetsCount++;

            if (targets.size() > targetsCount)
                Trinity::Containers::RandomResizeList(targets, targetsCount); // should be there for flex
        }

        if (targets.size() >= targetsCount) // doesn`t matter count - MaxAffect is 1(3)
            return;

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetsCount = 1; // min 1, max 3
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 14)
                targetsCount++;

            if (totalPlayersCount > 19)
                targetsCount++;

            if (targets.size() > targetsCount)
                Trinity::Containers::RandomResizeList(targets, targetsCount); // should be there for flex
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rook_corrupted_brew::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rook_corrupted_brew::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class clashDistanceOrderPred
{
    public:
        clashDistanceOrderPred(const WorldObject* object, bool ascending = true) : m_object(object), m_ascending(ascending) {}
        bool operator() (const WorldObject* a, const WorldObject* b) const
        {
            return m_ascending ? a->GetDistance(m_object) < b->GetDistance(m_object) :
                a->GetDistance(m_object) > b->GetDistance(m_object);
        }
    private:
        const WorldObject* m_object;
        const bool m_ascending;
};

// Clash (Boss cast) 143027.
class spell_rook_clash : public SpellScript
{
    PrepareSpellScript(spell_rook_clash);

    std::list<WorldObject*> m_targets;

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
        {
            if (Unit* target = GetHitUnit())
            {
                float dist = caster->GetExactDist2d(target);

                // lower not calculate
                if (dist < 2.0f)
                {
                    caster->CastSpell(target, SPELL_CLASH_BY_ROOK, true);
                    target->CastSpell(caster, SPELL_CLASH_BY_PLAYER, true);
                }
                else // calculate middle
                {
                    GetPositionWithDistInOrientation(caster, dist / 2.0f, caster->GetAngle(target), x, y);
                    caster->CastSpell(x, y, caster->GetPositionZ(), SPELL_CLASH_BY_ROOK, true);
                    target->CastSpell(x, y, target->GetPositionZ(), SPELL_CLASH_BY_PLAYER, true);
                }
            }
        }
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector());

        if (!targets.empty())
        {
            targets.sort(clashDistanceOrderPred(GetCaster(), false));
            targets.resize(1);
            return;
        }

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);
    }

    private:
        float x, y;

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rook_clash::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rook_clash::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Gouge (Boss Cast) 143330.
class spell_he_gouge : public SpellScript
{
    PrepareSpellScript(spell_he_gouge);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (!caster || !target)
            return;

        if (target->isInFront(caster, 2.5f))
        {
            caster->CastSpell(target, SPELL_HE_GOUGE_DMG_STUN, true);
            if (Aura* gouge = target->GetAura(SPELL_HE_GOUGE_DMG_STUN, caster->GetGUID()))
            {
                gouge->SetMaxDuration(GougeDurationMs);
                gouge->SetDuration(GougeDurationMs);
            }
        }
        else
            caster->CastSpell(target, SPELL_HE_GOUGE_KB, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_he_gouge::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Instant Poison 143210.
class spell_he_instant_poison : public SpellScript
{
    PrepareSpellScript(spell_he_instant_poison);

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        if (!caster)
            return;

        caster->RemoveAurasDueToSpell(SPELL_NOXIOUS_POISON);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_he_instant_poison::HandleScript, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Noxious Poison 143225.
class spell_he_noxious_poison : public SpellScript
{
    PrepareSpellScript(spell_he_noxious_poison);

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        if (!caster)
            return;

        caster->RemoveAurasDueToSpell(SPELL_INSTANT_POISON);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_he_noxious_poison::HandleScript, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Mark of Anguish (Boss cast) 143822.
class spell_he_mark_of_anguish : public SpellScript
{
    PrepareSpellScript(spell_he_mark_of_anguish);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* caster = GetCaster()->ToCreature())
        {
            if (Unit* target = GetHitUnit())
            {
                caster->CastSpell(target, GetSpellInfo()->Effects[EFFECT_0].BasePoints, true);
                caster->AI()->AttackStart(target);
                caster->SetReactState(REACT_PASSIVE);
            }
        }
    }

    std::list<WorldObject*> m_targets;

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        targets.remove_if([](WorldObject* target) { return !target || !target->ToPlayer(); });
        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector());
        targets.remove_if(MeeleSpecTargetSelector());

        if (targets.size() >= 1) // doesn`t matter count - MaxAffect is 2(5)
            return;

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_he_mark_of_anguish::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_he_mark_of_anguish::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Mark of Anguish (Main target spell) 143840.
class spell_he_mark_of_anguish_main : public AuraScript
{
    PrepareAuraScript(spell_he_mark_of_anguish_main);

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();

        if (!caster || !target)
            return;

        if (caster->ToCreature())
            caster->ToCreature()->AI()->SetGUID(target->GetGUID());

        // Make the Embodied Anguish attack this target.
        if (caster->ToCreature())
        {
            caster->ToCreature()->AI()->AttackStart(target);
            caster->ToCreature()->ClearUnitState(UNIT_STATE_CASTING);
        }
    }

    void OnTick(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
            if (Unit* target = GetTarget())
                caster->CastSpell(target, SPELL_MARK_OF_ANGUISH_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_he_mark_of_anguish_main::OnApply, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_he_mark_of_anguish_main::OnTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// Mark of Anguish (Transfer spell) 143842.
class spell_he_mark_of_anguish_transfer : public SpellScript
{
    PrepareSpellScript(spell_he_mark_of_anguish_transfer);

    void HandleDummyLaunchTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (!caster || !target)
            return;

        if (Creature* anguish = caster->FindNearestCreature(NPC_EMBODIED_ANGUISH, 300.0f, true))
        {
            anguish->AddAura(SPELL_MARK_OF_ANGUISH_MAIN, target);
            anguish->CastSpell(anguish, SPELL_SHADOW_WEAKNESS_TRANSFER, true);
            anguish->AI()->AttackStart(target);
            anguish->SetReactState(REACT_PASSIVE);
        }

        caster->RemoveAurasDueToSpell(SPELL_MARK_OF_ANGUISH_MAIN);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_he_mark_of_anguish_transfer::HandleDummyLaunchTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Sha Shear (Damage spell) 143424.
class spell_sun_sha_shear_eff : public SpellScript
{
    PrepareSpellScript(spell_sun_sha_shear_eff);

    void CalculateDamage(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            if (AuraEffect const* shearAurEff = target->GetAuraEffect(SPELL_SHA_SHEAR, EFFECT_0))
                SetHitDamage(int32(GetHitDamage() + ((GetHitDamage() * shearAurEff->GetTickNumber()) / 4))); // Increases by 25% each tick.
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sun_sha_shear_eff::CalculateDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Sha Shear 143423
class spell_sun_sha_shear : public SpellScript
{
    PrepareSpellScript(spell_sun_sha_shear);

    std::list<WorldObject*> m_targets;

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector());
        targets.remove_if(MeeleSpecTargetSelector());

        if (targets.size() >= 1) // doesn`t matter count - MaxAffect is 1
            return;

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sun_sha_shear::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Shadow Word : Bane (Boss cast) 143446.
class spell_sun_shadow_word_bane : public SpellScript
{
    PrepareSpellScript(spell_sun_shadow_word_bane);

    std::list<WorldObject*> m_targets;

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* caster = GetCaster()->ToCreature())
        {
            if (Unit* target = GetHitUnit())
            {
                caster->CastSpell(target, SPELL_SHADOW_WORD_BANE_HIT, true);
                caster->AI()->SetGUID(target->GetGUID());
            }
        }
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector());

        uint8 targetCount = GetCaster()->GetMap()->Is25ManRaid() ? 5 : 2;

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetCount = 2; // min 2, max 5
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 14)
                targetCount++;

            if (totalPlayersCount > 19)
                targetCount++;

            if (totalPlayersCount > 24)
                targetCount++;

            if (targets.size() > targetCount)
                Trinity::Containers::RandomResizeList(targets, targetCount); // should be there for flex
        }

        if (targets.size() >= targetCount) // doesn`t matter count - MaxAffect is 2(5)
            return;

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetCount = 2; // min 2, max 5
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 14)
                targetCount++;

            if (totalPlayersCount > 19)
                targetCount++;

            if (totalPlayersCount > 24)
                targetCount++;

            if (targets.size() > targetCount)
                Trinity::Containers::RandomResizeList(targets, targetCount); // should be there for flex
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sun_shadow_word_bane::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sun_shadow_word_bane::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Shadow Word : Bane (Main target spell) 143434.
class spell_sun_shadow_word_bane_main : public AuraScript
{
    PrepareAuraScript(spell_sun_shadow_word_bane_main)

    void OnPeriodic(AuraEffect const* aurEff)
    {
        // not jump if not main target
        if (GetCaster() && GetCaster()->GetEntry() != NPC_SUN_TENDERHEART)
            return;

        if (Unit* owner = GetOwner()->ToUnit())
            // First 3 ticks, it jumps to another player not having the main spell.
            if (aurEff->GetTickNumber() <= 3)
                if (Creature* sun = ObjectAccessor::GetCreature(*owner, owner->GetInstanceScript() ? owner->GetInstanceScript()->GetGuidData(NPC_SUN_TENDERHEART) : ObjectGuid::Empty))
                    sun->CastSpell(owner, SPELL_SHADOW_WORD_BANE_SELECT, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sun_shadow_word_bane_main::OnPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// Shadow Word Bane Jump Selector 143438
class spell_shadow_word_bane_jump_selector : public SpellScript
{
    PrepareSpellScript(spell_shadow_word_bane_jump_selector);

    std::list<WorldObject*> m_targets;

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
        {
            if (Unit* target = GetHitUnit())
            {
                // Prevent Hit Effect for main target cuz it`s only area selector
                if (target->HasAura(SPELL_SHADOW_WORD_BANE_HIT))
                    return;

                caster->CastSpell(target, SPELL_SHADOW_WORD_BANE_JUMP, true);
            }
        }
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector());
        targets.remove_if([=](WorldObject* target) { return target && target->ToPlayer() && target->ToPlayer()->HasAura(SPELL_SHADOW_WORD_BANE_HIT); });

        if (targets.size() >= 1) // doesn`t matter count - MaxAffect is 1
            return;

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        targets.remove_if([=](WorldObject* target) { return target && target->ToUnit() && target->ToUnit()->HasAura(SPELL_SHADOW_WORD_BANE_HIT); });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_shadow_word_bane_jump_selector::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shadow_word_bane_jump_selector::SelectTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// Shadow Word : Bane (Jump spell) 143443.
class spell_sun_shadow_word_bane_jump : public SpellScript
{
    PrepareSpellScript(spell_sun_shadow_word_bane_jump);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            target->AddAura(SPELL_SHADOW_WORD_BANE_HIT, target);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sun_shadow_word_bane_jump::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Calamity 143491.
class spell_sun_calamity : public SpellScript
{
    PrepareSpellScript(spell_sun_calamity);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
        {
            GetCaster()->CastSpell(target, SPELL_CALAMITY_DAMAGE, true);
            target->RemoveAurasDueToSpell(SPELL_SHADOW_WORD_BANE_HIT);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sun_calamity::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Dark Meditation 143546.
class spell_sun_dark_meditation : public AuraScript
{
    PrepareAuraScript(spell_sun_dark_meditation);

    void OnTick(AuraEffect const* aurEff)
    {
        if (Unit* owner = GetOwner()->ToUnit())
            owner->CastSpell(owner, SPELL_DARK_MEDITATION_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sun_dark_meditation::OnTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// Corruption Shock (Boss cast) 143958.
class spell_embodied_gloom_corruption_shock : public SpellScript
{
    PrepareSpellScript(spell_embodied_gloom_corruption_shock);

    std::list<WorldObject*> m_targets;

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        if (caster->GetEntry() == NPC_SUN_TENDERHEART)
        {
            if (target->ToPlayer() && target->IsAlive() && !HasProtectorMeasures(*caster->ToCreature(), true))
                caster->CastCustomSpell(target, SPELL_CALAMITY_DAMAGE, &SunShockDamagePct, nullptr, nullptr, true);
            return;
        }

        caster->CastSpell(target, GetSpellInfo()->Effects[EFFECT_0].BasePoints, true);
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        if (Creature* caster = GetCaster()->ToCreature())
            if (caster->GetEntry() == NPC_SUN_TENDERHEART)
            {
                targets.clear();
                if (Player* player = ObjectAccessor::GetPlayer(*caster, caster->AI()->GetGUID(DATA_SUN_SHOCK_TARGET)))
                    if (player->IsAlive() && !player->IsGameMaster() && caster->InSamePhase(player))
                        targets.push_back(player);
                return;
            }

        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector());

        uint8 targetsCount = GetCaster()->GetMap()->Is25ManRaid() ? 5 : 2;

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetsCount = 2; // min 2, max 5
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 14)
                targetsCount++;

            if (totalPlayersCount > 19)
                targetsCount++;

            if (totalPlayersCount > 24)
                targetsCount++;

            if (targets.size() > targetsCount)
                Trinity::Containers::RandomResizeList(targets, targetsCount); // should be there for flex
        }

        if (targets.size() >= targetsCount) // doesn`t matter count - MaxAffect is 2(5)
            return;

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetsCount = 2; // min 2, max 5
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 14)
                targetsCount++;

            if (totalPlayersCount > 19)
                targetsCount++;

            if (totalPlayersCount > 24)
                targetsCount++;

            if (targets.size() > targetsCount)
                Trinity::Containers::RandomResizeList(targets, targetsCount); // should be there for flex
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_embodied_gloom_corruption_shock::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_embodied_gloom_corruption_shock::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Corruption Chain (Boss cast) 145653.
class spell_embodied_gloom_corruption_chain : public SpellScript
{
    PrepareSpellScript(spell_embodied_gloom_corruption_chain);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_CORRUPTION_CHAIN_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_embodied_gloom_corruption_chain::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Shadow Weakness (Transfer spell) 144081.
class spell_embodied_anguish_shadow_weakness_transfer : public SpellScript
{
    PrepareSpellScript(spell_embodied_anguish_shadow_weakness_transfer);

    void HandleDummy(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
            if (Unit* target = GetHitUnit())
                caster->CastSpell(target, GetSpellInfo()->Effects[effIndex].BasePoints, true);
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        targets.remove_if([=](WorldObject* target) { return target && !target->ToPlayer(); });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_embodied_anguish_shadow_weakness_transfer::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_embodied_anguish_shadow_weakness_transfer::SelectTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// Shadowstep Selector 143050
class spell_he_shadowstep_selector : public SpellScript
{
    PrepareSpellScript(spell_he_shadowstep_selector);

    std::list<WorldObject*> m_targets;

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* caster = GetCaster()->ToCreature())
        {
            if (Unit* target = GetHitUnit())
            {
                caster->CastSpell(target, SPELL_SHADOWSTEP, true);

                // Apply poison effect by hit
                if (caster->GetMap()->IsHeroic())
                {
                    if (caster->HasAura(SPELL_INSTANT_POISON))
                        caster->CastSpell(target, SPELL_INSTANCE_POISON_EFF, true);
                    else if (caster->HasAura(SPELL_NOXIOUS_POISON))
                    {
                        caster->AI()->SetGUID(target->GetGUID());
                        caster->CastSpell(target, SPELL_NOXIOUS_POISON_MISSILE, true);
                    }
                }
            }
        }
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector());
        targets.remove_if([=](WorldObject* target) { return target && target->ToUnit() && target->ToUnit()->HasAura(SPELL_HE_GARROTE); });

        uint8 targetsCount = GetCaster()->GetMap()->Is25ManRaid() ? 3 : 1;

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetsCount = 1; // min 1, max 3
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 14)
                targetsCount++;

            if (totalPlayersCount > 19)
                targetsCount++;

            if (targets.size() > targetsCount)
                Trinity::Containers::RandomResizeList(targets, targetsCount); // should be there for flex
        }

        if (targets.size() >= targetsCount) // doesn`t matter count - MaxAffect is 1(3)
            return;

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        targets.remove_if([=](WorldObject* target) { return target && target->ToUnit() && target->ToUnit()->HasAura(SPELL_HE_GARROTE); });

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetsCount = 1; // min 1, max 3
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 14)
                targetsCount++;

            if (totalPlayersCount > 19)
                targetsCount++;

            if (targets.size() > targetsCount)
                Trinity::Containers::RandomResizeList(targets, targetsCount); // should be there for flex
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_he_shadowstep_selector::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_he_shadowstep_selector::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Mark of Anguish Eff 144365
class spell_he_mark_of_anguish_eff : public SpellScript
{
    PrepareSpellScript(spell_he_mark_of_anguish_eff);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
        {
            float mod = target->GetAura(SPELL_SHADOW_WEAKNESS) ? ((target->GetAura(SPELL_SHADOW_WEAKNESS)->GetStackAmount() - 1) * sSpellMgr->GetSpellInfo(SPELL_SHADOW_WEAKNESS, GetCaster()->GetMap()->GetDifficulty())->Effects[EFFECT_0].BasePoints) / 100.0f : 0;
            int32 recalculatedEff = (int32)(GetHitDamage() + GetHitDamage() * mod);
            SetHitDamage(recalculatedEff);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_he_mark_of_anguish_eff::HandleDummy, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Inferno Strike 143962
class spell_sorrow_inferno_strike : public SpellScript
{
    PrepareSpellScript(spell_sorrow_inferno_strike);

    void SelectTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !target->ToPlayer(); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sorrow_inferno_strike::SelectTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// Brew impact, Inferno Strike, Corruption Shock and the persistent ground pools.
class spell_fallen_protectors_ground_damage : public SpellScript
{
    PrepareSpellScript(spell_fallen_protectors_ground_damage);

    bool Load() override
    {
        if (GetCaster()->GetMapId() != 1136)
            return false;

        InstanceScript* instance = GetCaster()->GetInstanceScript();
        return instance && instance->GetBossState(DATA_FALLEN_PROTECTORS) == IN_PROGRESS;
    }

    void IncreaseDamage()
    {
        int32 damage = GetHitDamage();
        if (damage > 0)
            SetHitDamage(AddPct(damage, GroundDamageBonusPct));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_fallen_protectors_ground_damage::IncreaseDamage);
    }
};

// Bond of the Golden Lotus 143497
class spell_bond_of_the_golden_lotus : public SpellScript
{
    PrepareSpellScript(spell_bond_of_the_golden_lotus);

    void HandleDummy(SpellEffIndex effectIndex)
    {
        PreventHitDefaultEffect(effectIndex);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_bond_of_the_golden_lotus::HandleDummy, EFFECT_0, SPELL_EFFECT_HEAL_PCT);
    }
};

// Noxious Poison Missle 143245
class spell_noxious_poison_missle : public SpellScript
{
    PrepareSpellScript(spell_noxious_poison_missle);

    void SelectTargets(SpellDestination& dest)
    {
        if (Creature* caster = GetCaster()->ToCreature())
        {
            if (Unit* noxTarget = ObjectAccessor::GetUnit(*caster, caster->AI()->GetGUID()))
            {
                Position newPos = { noxTarget->GetPositionX(), noxTarget->GetPositionY(), dest._position.GetPositionZ(), 0 };
                dest.Relocate(newPos);
            }
        }
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_noxious_poison_missle::SelectTargets, EFFECT_0, TARGET_DEST_DEST_RANDOM);
    }
};

// Instant Poison 143210
class spell_he_instance_poison : public AuraScript
{
    PrepareAuraScript(spell_he_instance_poison);

    void HandleOnProc(ProcEventInfo& eventInfo)
    {
        if (Unit* owner = GetOwner()->ToUnit())
            if (Unit* target = eventInfo.GetProcTarget())
                owner->CastSpell(target, SPELL_INSTANCE_POISON_EFF, true);
    }

    void Register()
    {
        OnProc += AuraProcFn(spell_he_instance_poison::HandleOnProc);
    }
};

// Shared Torment 145655
class spell_fallen_protectors_shared_torment : public SpellScript
{
    PrepareSpellScript(spell_fallen_protectors_shared_torment);

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        targets.remove_if([=](WorldObject* target) { return target->GetEntry() != NPC_EMBODIED_SORROW && target->GetEntry() != NPC_EMBODIED_GLOOM && target->GetEntry() != NPC_EMBODIED_MISERY; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_fallen_protectors_shared_torment::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// Debilitation 147383
class spell_fallen_protectors_debilitation : public AuraScript
{
    PrepareAuraScript(spell_fallen_protectors_debilitation);

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetOwner() && GetOwner()->ToUnit() && GetOwner()->ToUnit()->GetMap()->IsHeroic())
            SetDuration(4 * MINUTE * IN_MILLISECONDS);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_fallen_protectors_debilitation::OnApply, EFFECT_0, SPELL_AURA_MOD_RESISTANCE_PCT, AURA_EFFECT_HANDLE_REAL);
    }
};

// Fixate 143292
class spell_he_fixate : public AuraScript
{
    PrepareAuraScript(spell_he_fixate);

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetCaster() && GetCaster()->ToCreature())
        {
            if (Unit* target = GetOwner()->ToUnit())
            {
                GetCaster()->ToCreature()->AI()->AttackStart(target);
                GetCaster()->ToCreature()->SetReactState(REACT_PASSIVE);
                GetCaster()->ToCreature()->ClearUnitState(UNIT_STATE_CASTING);
            }
        }
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* owner = GetOwner()->ToCreature())
            owner->SetReactState(REACT_AGGRESSIVE);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_he_fixate::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_he_fixate::OnRemove, EFFECT_3, SPELL_AURA_MOD_SPEED_NOT_STACK, AURA_EFFECT_HANDLE_REAL);
    }
};

// Corruptiong Chain Eff 145631
class spell_rook_corruptiong_chain_eff : public SpellScript
{
    PrepareSpellScript(spell_rook_corruptiong_chain_eff);

    void HandleDummy(SpellEffIndex effIndex)
    {
        if (GetHitUnit() && GetHitUnit()->GetTypeId() != TYPEID_PLAYER)
            SetHitDamage(0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rook_corruptiong_chain_eff::HandleDummy, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Vengeful Strikes 144397
class spell_rook_vengeful_strikes : public SpellScript
{
    PrepareSpellScript(spell_rook_vengeful_strikes);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (caster->GetEntry() != NPC_ROOK_STONETOE)
        {
            targets.remove_if([](WorldObject* target) { return !target || !target->ToPlayer(); });
            return;
        }

        targets.clear();
        for (auto const& reference : caster->GetMap()->GetPlayers())
            if (Player* player = reference.GetSource())
                if (player->IsAlive() && !player->IsGameMaster() && IsWithinProtectorRange(*caster, *player) &&
                    caster->HasInArc(RookStrikeAngle, player))
                    targets.push_back(player);
    }

    void HitFrontal(SpellEffIndex /*effectIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || caster->GetEntry() != NPC_ROOK_STONETOE)
            return;

        SetHitDamage(int32(RookStrikeDamage));
        if (SpellInfo const* strike = sSpellMgr->GetSpellInfo(SPELL_VENGEFUL_STRIKES, caster->GetMap()->GetDifficulty()))
            if (Aura* stun = caster->AddAura(strike, 1u << EFFECT_1, target))
            {
                stun->SetMaxDuration(GougeDurationMs);
                stun->SetDuration(GougeDurationMs);
            }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rook_vengeful_strikes::HitFrontal, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rook_vengeful_strikes::FilterTargets, EFFECT_1, TARGET_UNIT_CONE_ENEMY_104);
    }
};

// Corruption Kick 143007
class spell_rook_corruption_kick : public AuraScript
{
    PrepareAuraScript(spell_rook_corruption_kick);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* owner = GetOwner()->ToCreature())
            owner->AI()->DoAction(ACTION_REMOVE_CLASH);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rook_corruption_kick::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// Vengeful Strikes 144396
class spell_rook_vengeful_strikes_periodic : public AuraScript
{
    PrepareAuraScript(spell_rook_vengeful_strikes_periodic);

    bool Load() override
    {
        tickCount = 0;
        return true;
    }

    void OnTick(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
        {
            if (++tickCount % 2 == 0)
                caster->CastSpell(caster, SPELL_VENGEFUL_STRIKES_VISUAL, true); // just additional visual effect each 1s
        }
    }

    private:
        uint8 tickCount;

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rook_vengeful_strikes_periodic::OnTick, EFFECT_2, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 1032. Summoned by 143546 - Dark Meditation
class sat_dark_meditation : public IAreaTriggerAura
{
    bool CheckTriggering(WorldObject* triggering) override
    {
        return triggering && triggering->ToPlayer() && triggering->ToPlayer()->IsAlive();
    }

    void OnTriggeringApply(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            itr->CastSpell(itr, SPELL_DARK_MEDITATION_DMG_RED, true);
    }

    void OnTriggeringRemove(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            itr->RemoveAurasDueToSpell(SPELL_DARK_MEDITATION_DMG_RED);
    }
};

// 1013. Summoned by 143235 - Noxious Poison
class sat_noxious_poison : public IAreaTriggerAura
{
    void OnInit() override
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (InstanceScript* instance = caster->GetInstanceScript())
            if (instance->GetBossState(DATA_FALLEN_PROTECTORS) != IN_PROGRESS)
            {
                GetAreaTrigger()->SetDuration(0);
                return;
            }

        if (IsCalamityRay(*caster))
        {
            GetAreaTrigger()->SetUInt32Value(AREATRIGGER_FIELD_SPELL_VISUAL_ID, CalamityRayVisual);
            StartCalamityVisual(*caster, *GetAreaTrigger());
        }
        else if (IsBrewPool(*caster))
        {
            GetAreaTrigger()->SetUInt32Value(AREATRIGGER_FIELD_SPELL_VISUAL_ID, BrewPoolVisual);
            SetRange(5.0f);
        }
    }

    bool CheckTriggering(WorldObject* triggering) override
    {
        Unit* caster = GetCaster();
        if (!caster || !triggering || !triggering->ToPlayer() || !triggering->ToPlayer()->IsAlive())
            return false;

        // The world triggers used for warning markers and the wave are visual only.
        return caster->GetEntry() != WORLD_TRIGGER || IsBrewPool(*caster);
    }

    void OnTriggeringApply(WorldObject* triggering) override
    {
        if (Player* player = triggering->ToPlayer())
            if (Unit* caster = GetCaster())
            {
                if (IsBrewPool(*caster))
                    caster->AddAura(SPELL_DEFILED_GROUND_AURA, player);
                else
                    player->CastSpell(player, SPELL_NOXIOUS_POISON_AURA, true);
            }
    }

    void OnTriggeringRemove(WorldObject* triggering) override
    {
        if (Player* player = triggering->ToPlayer())
            if (Unit* caster = GetCaster())
            {
                if (IsBrewPool(*caster))
                    player->RemoveAurasDueToSpell(SPELL_DEFILED_GROUND_AURA, caster->GetGUID());
                else
                    player->RemoveAurasDueToSpell(SPELL_NOXIOUS_POISON_AURA);
            }
    }
};

// 1053. Summoned by 143960 - Defiled Ground
class sat_rook_defiled_ground : public IAreaTriggerAura
{
    bool CheckTriggering(WorldObject* triggering) override
    {
        return triggering && triggering->ToPlayer() && triggering->ToPlayer()->IsAlive() && GetAreaTrigger() && GetAreaTrigger()->HasInArc(M_PI / 3, triggering->ToPlayer());
    }

    void OnTriggeringApply(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            itr->CastSpell(itr, SPELL_DEFILED_GROUND_AURA, true);
    }

    void OnTriggeringRemove(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            itr->RemoveAurasDueToSpell(SPELL_DEFILED_GROUND_AURA);
    }
};

void AddSC_fallen_protectors()
{
    new boss_rook_stonetoe();
    new boss_he_softfoot();
    new boss_sun_tenderheart();
    new creature_script<npc_embodied_misery>("npc_embodied_misery");
    new creature_script<npc_embodied_sorrow>("npc_embodied_sorrow");
    new creature_script<npc_embodied_gloom>("npc_embodied_gloom");
    new creature_script<npc_embodied_anguish>("npc_embodied_anguish");
    new creature_script<npc_embodied_despair>("npc_embodied_despair");
    new creature_script<npc_embodied_desperation>("npc_embodied_desperation");
    new creature_script<npc_meditation_spawn>("npc_despair_spawn");
    new creature_script<npc_meditation_spawn>("npc_desperation_spawn");
    new creature_script<npc_golden_lotus_trigger>("npc_golden_lotus_trigger");

    new spell_script<spell_rook_corrupted_brew>("spell_rook_corrupted_brew");
    new spell_script<spell_rook_clash>("spell_rook_clash");
    new spell_script<spell_he_gouge>("spell_he_gouge");
    new spell_script<spell_he_instant_poison>("spell_he_instant_poison");
    new spell_script<spell_he_noxious_poison>("spell_he_noxious_poison");
    new spell_script<spell_he_mark_of_anguish>("spell_he_mark_of_anguish");
    new aura_script<spell_he_mark_of_anguish_main>("spell_he_mark_of_anguish_main");
    new spell_script<spell_he_mark_of_anguish_transfer>("spell_he_mark_of_anguish_transfer");
    new spell_script<spell_sun_sha_shear_eff>("spell_sun_sha_shear_eff");
    new spell_script<spell_sun_sha_shear>("spell_sun_sha_shear");
    new spell_script<spell_sun_shadow_word_bane>("spell_sun_shadow_word_bane");
    new aura_script<spell_sun_shadow_word_bane_main>("spell_sun_shadow_word_bane_main");
    new spell_script<spell_sun_shadow_word_bane_jump>("spell_sun_shadow_word_bane_jump");
    new spell_script<spell_shadow_word_bane_jump_selector>("spell_shadow_word_bane_jump_selector");
    new spell_script<spell_sun_calamity>("spell_sun_calamity");
    new aura_script<spell_sun_dark_meditation>("spell_sun_dark_meditation");
    new spell_script<spell_embodied_gloom_corruption_shock>("spell_embodied_gloom_corruption_shock");
    new spell_script<spell_embodied_gloom_corruption_chain>("spell_embodied_gloom_corruption_chain");
    new spell_script<spell_embodied_anguish_shadow_weakness_transfer>("spell_embodied_anguish_shadow_weakness_transfer");
    new spell_script<spell_he_shadowstep_selector>("spell_he_shadowstep_selector");
    new spell_script<spell_he_mark_of_anguish_eff>("spell_he_mark_of_anguish_eff");
    new spell_script<spell_sorrow_inferno_strike>("spell_sorrow_inferno_strike");
    new spell_script<spell_fallen_protectors_ground_damage>("spell_fallen_protectors_ground_damage");
    new spell_script<spell_bond_of_the_golden_lotus>("spell_bond_of_the_golden_lotus");
    new spell_script<spell_noxious_poison_missle>("spell_noxious_poison_missle");
    new aura_script<spell_he_instance_poison>("spell_he_instance_poison");
    new spell_script<spell_fallen_protectors_shared_torment>("spell_fallen_protectors_shared_torment");
    new aura_script<spell_fallen_protectors_debilitation>("spell_fallen_protectors_debilitation");
    new aura_script<spell_he_fixate>("spell_he_fixate");
    new spell_script<spell_rook_corruptiong_chain_eff>("spell_rook_corruptiong_chain_eff");
    new spell_script<spell_rook_vengeful_strikes>("spell_rook_vengeful_strikes");
    new aura_script<spell_rook_corruption_kick>("spell_rook_corruption_kick");
    new aura_script<spell_rook_vengeful_strikes_periodic>("spell_rook_vengeful_strikes_periodic");
    new atrigger_script<sat_dark_meditation>("sat_dark_meditation");
    new atrigger_script<sat_noxious_poison>("sat_noxious_poison");
    new atrigger_script<sat_rook_defiled_ground>("sat_rook_defiled_ground");
}
