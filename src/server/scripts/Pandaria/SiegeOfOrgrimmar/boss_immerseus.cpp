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
#include "MoveSplineInit.h"
#include "Unit.h"
#include "Player.h"
#include "Creature.h"
#include "TemporarySummon.h"
#include "AreaTrigger.h"
#include "InstanceScript.h"
#include "Map.h"
#include "VehicleDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "siege_of_orgrimmar.h"

#include <algorithm>
#include <cmath>
#include <vector>

enum Yells
{
    ANN_SPLIT,  // Immerseus [Splits]!
    ANN_REFORM, // Immerseus [Reforms]!
    ANN_SWIRL,  // Immerseus begins to cast [Swirl]!
    TALK_WATER_DEFENDERS_FALLEN,
};

enum Spells
{
    // Misc - General.
    SPELL_ZERO_POWER            =  72242, // No Energy (Corruption) Regen.
    SPELL_SUBMERGE              = 121541, // Submerge visual (when casted makes boss submerge).
    SPELL_EMERGE                = 139832, // Submerged visual (when removed makes boss emerge).

    SPELL_SHA_BOLT_DUMMY        = 143290, // Dummy for SPELL_SHA_BOLT on eff 0 to cast it on all players in 500 yd.
    SPELL_SHA_BOLT              = 143293, // Triggers missile 143295 (summons NPC_SHA_BOLT).
    SPELL_SWIRL                 = 143309, // Applies Areatrigger 1018 (eff 1) on summoned NPC_SWIRL_TARGET - seems visual for water burst on boss. Eff 0 dummy aura.
    SPELL_SWIRL_EFF             = 143412, // Damage on contact with Immerseus's rotating jet.
    SPELL_SWIRL_SPRAY           = 143415, // Script effect (eff 0) for casting SPELL_SWIRL_ROOM on all triggers in room (NPC_SWIRL - "cracks in the ground").
    SPELL_SWIRL_SPRAY_AT        = 143410, // Applies Areatrigger 1024 on all NPC_SWIRL ground crack trigger mobs (visual).
    SPELL_SWIRL_SPRAY_EFF       = 143413, // Periodic damage from moving ground waves.
    SPELL_CORROSIVE_BLAST       = 143436, // Frontal damage and increased Shadow damage taken.

    // Swelling Corruption - Heroic only!
    // Handled directly in the script, left here as reminder of spells connections.
    SPELL_SWELLING_CORRUPTION   = 143574, // Heroic only! Boss aura for checking player ability attacks (Summons Congealed Sha). Stacks = boss Corruption level. Dummy on eff 0 + 1.
    SPELL_SWELLING_CORRUPTION_A = 143578, // Announce for DBM
    SPELL_SHA_CORRUPTION_DMG    = 143579, // Periodic damage aura on players when they strike Immerseus with abilities. Stacks.
    SPELL_SHA_CORRUPTION_SUMM   = 143580, // Triggers SPELL_SWELLING_CORRUPTION_S missile when players strike Immerseus with abilities. Eff 1 on SPELL_SWELLING_CORUPTION.
    SPELL_SWELLING_CORRUPTION_S = 143581, // Summons NPC_CONGEALED_SHA.

    // Phase 2 - Split.

    // Split.
    SPELL_SPLIT                 = 143020, // On eff. 0 stun, eff. 1 Script Effect for add - summoning missiles.
    SPELL_REFORM                = 143469, // On eff. 0 Script Effect for setting Health and Corruption points.

    // Missiles and corresponding add - summoning spells.
    SPELL_SPLIT_SHA_MISSILE     = 143022, // Triggers SPELL_SPLIT_SHA.
    SPELL_SPLIT_SHA             = 143453, // Summons Sha Puddle at location.

    SPELL_SPLIT_CONTAM_MISSILE  = 143024, // Triggers SPELL_SPLIT_CONTAM.
    SPELL_SPLIT_CONTAM          = 143454, // Summons Contaminated Puddle at location.

    // When any Puddle reaches Immerseus, it triggers an eruption, inflicting:
    SPELL_ERRUPTING_SHA         = 143498, // 73125 to 76875 Shadow damage to all players for a Sha or Contaminated Puddle;
    SPELL_ERRUPTING_WATER       = 145377, // 29250 to 30750 Frost damage to all players for a Purified Puddle.

    // When the puddles are destroyed (Sha) / healed fully (Contaminated) before they reach Immerseus, the give to players:
    SPELL_SHA_RESIDUE           = 143459, // Sha Puddle. Applies Sha Residue to enemies within 10 yards. Increases damage dealt to Sha Puddles by 25%. Stacks.
    SPELL_PURIFIED_RESIDUE      = 143524, // Contaminated Puddle. Restores 25% of allies within 10 yards mana. Increases healing done by 75% (also 10 yd).
    SPELL_SHA_SLIME             = 143458,

    // Sha Pool - Heroic only!.
    SPELL_SHA_POOL_AURA         = 143462, // Triggers 143460 Periodic damage aura on eff 0, SPELL_SHA_POOL_CHECK_GROW script effect 100 yd on eff 1 (check players and grow / shrink).
    SPELL_SHA_POOL_CHECK_GROW   = 143461,

    // Phase 1 + Phase 2 (General).
    SPELL_SEEPING_SHA           = 143281, // Create Areatrigger 1016 (around Immerseus). 40 yards diameter, base water visual.
    SPELL_SEEPING_SHA_EFF       = 143286, // Coming into contact with the Seeping Sha that surrounds Immerseus inflicts 97500 to 102500 Shadow damage and knocks players back. 

    SPELL_BERSERK               =  64238, // Berserk, Enrage, Bye - Bye or, simply put, a wipe. :)

    SPELL_SHA_SPLASH            = 143298, // Creates Areatrigger 1017.
    SPELL_SHA_SPLASH_EFF        = 143297, // Periodic damage aura on player when splash occurs.

    SPELL_CONGEALING_AURA       = 143538, // Check health every 500 ms (Periodic Dummy eff 0) and add SPELL_CONGEALING stacks.
    SPELL_CONGEALING            = 143540, // 5% Size mod. Movement speed reduced by 10%. Speed wanes as it increases in health (1 stack / 10% hp).
    SPELL_PURIFIED              = 143523, // Applied when it's healed to full (Dummy visual aura).
    SPELL_IMMERSEUS_KILL_CREDIT = 145889,

    // Achievement
    SPELL_CRY_CRY_CRY           = 148251,
};

enum Events
{
    // First phase (Normal).
    EVENT_SHA_BOLT              = 1,
    EVENT_SWIRL,
    EVENT_CORROSIVE_BLAST,
    EVENT_SWELLING_CORRUPTION,

    // Second phase (Split).
    EVENT_SPLIT,
    EVENT_SUMMON_PUDDLES,
    EVENT_SPLIT_WAVE,
    EVENT_REFORM,

    // Both phases.
    EVENT_BERSERK,

    EVENT_SHA_BOLT_ROOM_CHECK,

    EVENT_SWIRL_ROOM_CHECK,

    EVENT_MOVE_CIRCLE,
    EVENT_SWIRL_TARGET_CHECK,

    EVENT_MOVE_CENTER,
    EVENT_CHECK_WIPE,
};

enum Actions
{
    ACTION_SHA_SPLASH_MOVE_CENTER = 1,
    ACTION_STOP_SPLASH_CHECK,
    ACTION_RESET_SWIRLS,
};

enum Phases
{
    PHASE_IMMERSEUS_NORMAL       = 1,
    PHASE_IMMERSEUS_SPLIT        = 2,
    PHASE_IMMERSEUS_COMPLETE     = 3
};

namespace
{
    constexpr uint8 ImmerseusHealthByRound[] = { 100, 70, 40 };
    constexpr uint8 ImmerseusSplitCount = sizeof(ImmerseusHealthByRound) / sizeof(ImmerseusHealthByRound[0]) - 1;
    constexpr uint8 ImmerseusPuddlesPerSplit = 8;
    constexpr uint32 ImmerseusCongealedSha = 71642;
    constexpr float ImmerseusPuddleSpawnRadius = 6.0f;
    constexpr int32 ImmerseusCorrosiveBlastDebuffMs = 12 * IN_MILLISECONDS;
    constexpr uint8 ShaCorruptionDamageStackCap = 5;
    constexpr uint8 ShaSplashPoolsPerWave = 24;
    constexpr float ShaSplashInnerRadius = 22.0f;
    constexpr float ShaSplashMiddleRadius = 36.0f;
    constexpr float ShaSplashOuterRadius = 58.0f;
    constexpr float ShaSplashMinimumSpacing = 9.0f;
    constexpr float ShaSplashFloorTolerance = 4.0f;
    constexpr Milliseconds ShaSplashPoolDuration = Seconds(16);
    constexpr float ShaSplashMoveSpeed = 4.5f;
    constexpr int32 SwirlWaveDurationMs = 6 * IN_MILLISECONDS;
    constexpr Milliseconds SwirlRotationDelay = Milliseconds(500);
    constexpr float SwirlJetHalfAngle = float(M_PI / 12.0);
    constexpr float SwirlJetFloorTolerance = 4.0f;
}

class boss_immerseus : public CreatureScript
{
    public:
        boss_immerseus() : CreatureScript("boss_immerseus") { }

        struct boss_immerseusAI : public BossAI
        {
            boss_immerseusAI(Creature* creature) : BossAI(creature, DATA_IMMERSEUS), vehicle(creature->GetVehicleKit())
            {
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED);
                hasDefendersFallen = false;
                me->setActive(true);
                ASSERT(vehicle);                // Purple energy bar. Vehicle Id 2116.
            }

            Vehicle* vehicle;
            EventMap berserkerEvents;
            uint8 phase = PHASE_IMMERSEUS_NORMAL;
            uint8 round = 0;
            uint8 puddlesRemaining = 0;
            uint32 tearsSlainCount = 0;
            ObjectGuid targetGUID;
            ObjectGuid swirlTargetGUID;
            bool hasDefendersFallen;

            void Reset() override
            {
                // Encounter has Done
                if (instance && instance->GetBossState(DATA_IMMERSEUS) == DONE)
                {
                    me->DespawnOrUnsummon();
                    return;
                }

                events.Reset();
                berserkerEvents.Reset();
                scheduler.CancelAll();
                phase = PHASE_IMMERSEUS_NORMAL;
                round = 0;
                puddlesRemaining = 0;
                swirlTargetGUID = ObjectGuid::Empty;
                summons.DespawnAll();

                me->SetFullHealth();
                me->SetPowerType(POWER_ENERGY);
                me->SetMaxPower(POWER_ENERGY, 100);
                me->SetPower(POWER_ENERGY, 100);

                DoCast(me, SPELL_ZERO_POWER);
                me->SetReactState(REACT_DEFENSIVE);

                me->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_REGENERATE_POWER);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
                me->SetAnimTier(AnimTier::Fly);
                me->SetDisableGravity(true);
                me->OverrideInhabitType(INHABIT_AIR);
                me->UpdateMovementFlags();
                me->NearTeleportTo(me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY(), me->GetHomePosition().GetPositionZ(), me->GetHomePosition().GetOrientation());

                targetGUID = ObjectGuid::Empty;
                tearsSlainCount = 0;

                me->GetMap()->SetWorldState(WORLDSTATE_NO_MORE_TEARS, 0);

                if (instance)
                    instance->SetData(DATA_IMMERSEUS, NOT_STARTED);

                _Reset();

                scheduler
                    .Schedule(Seconds(1), [this](TaskContext context)
                {
                    if (me->GetInstanceScript() && me->GetInstanceScript()->GetData(DATA_AQUEOUS_DEFENDERS_FALLEN) == DONE)
                        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_NON_ATTACKABLE);
                });
            }

            void JustEngagedWith(Unit* /*who*/) override
            {
                DoCast(me, SPELL_SEEPING_SHA, true);
                ScheduleBossAbilities();
                berserkerEvents.ScheduleEvent(EVENT_BERSERK, 605000); // 6 minutes, 5 seconds according to logs.
                berserkerEvents.ScheduleEvent(EVENT_CHECK_WIPE, 1 * IN_MILLISECONDS);

                if (instance)
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

                _JustEngagedWith();

                // Disable Pre-Event
                if (Creature* oozeController = ObjectAccessor::GetCreature(*me, instance ? instance->GetGuidData(NPC_OOZE_CONTROLLER) : ObjectGuid::Empty))
                    oozeController->AI()->DoAction(ACTION_START_INTRO);
            }

            void SetData(uint32 type, uint32 data) override
            {
                if (type == TYPE_NO_MORE_TEARS && ++tearsSlainCount > 9)
                    me->GetMap()->SetWorldState(WORLDSTATE_NO_MORE_TEARS, 1);
            }

            void DamageTaken(Unit* /*attacker*/, uint32& damage) override
            {
                if (phase != PHASE_IMMERSEUS_NORMAL)
                {
                    damage = 0;
                    return;
                }

                if (damage < me->GetHealth())
                    return;

                damage = 0;
                if (round == ImmerseusSplitCount)
                    HandleFinishEncounter();
                else
                    BeginSplit();
            }

            void SpellHitTarget(Unit* target, SpellInfo const* spell) override
            {
                if (spell->Id == SPELL_CORROSIVE_BLAST)
                    if (Aura* aura = target->GetAura(SPELL_CORROSIVE_BLAST, me->GetGUID()))
                    {
                        aura->SetMaxDuration(ImmerseusCorrosiveBlastDebuffMs);
                        aura->SetDuration(ImmerseusCorrosiveBlastDebuffMs);
                    }
            }

            void DoAction(int32 actionId) override
            {
                if (actionId == ACTION_AQUEOUS_DEFENDERS && !hasDefendersFallen)
                {
                    hasDefendersFallen = true;
                    Talk(TALK_WATER_DEFENDERS_FALLEN);
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED);
                }
            }

            void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
            {
                if (!instance)
                    return;

                if (instance->GetData(DATA_IMMERSEUS) == DONE)
                    return;

                // Handle Emerge / Submerge mechanics.
                if (spell->Id == SPELL_SUBMERGE)
                {
                    me->AddAura(SPELL_EMERGE, me);
                    me->RemoveAurasDueToSpell(SPELL_SUBMERGE);
                }
            }

            void JustSummoned(Creature* summon) override
            {
                summons.Summon(summon);
                summon->setActive(true);

                if (summon->GetEntry() != NPC_SHA_BOLT && me->IsInCombat())
                    summon->SetInCombatWithZone();
            }

            void SummonedCreatureDespawn(Creature* summon) override
            {
                summons.Despawn(summon);
                if (summon->GetGUID() == swirlTargetGUID)
                    swirlTargetGUID = ObjectGuid::Empty;

                if (phase != PHASE_IMMERSEUS_SPLIT || summon->GetEntry() != NPC_SHA_PUDDLE || !puddlesRemaining)
                    return;

                if (--puddlesRemaining == 0)
                    events.ScheduleEvent(EVENT_REFORM, 200);
            }

            // Used to despawn all summons having a specific entry.
            void DespawnSummon(uint32 entry)
            {
                std::list<Creature*> summonsList;
                GetCreatureListWithEntryInGrid(summonsList, me, entry, 200.0f);

                for (auto&& itr : summonsList)
                    itr->DespawnOrUnsummon();
            }

            void ScheduleBossAbilities()
            {
                events.ScheduleEvent(EVENT_SHA_BOLT, 5000);
                events.ScheduleEvent(EVENT_CORROSIVE_BLAST, 10000);
                events.ScheduleEvent(EVENT_SWIRL, 20000);

                if (IsHeroic())
                    events.ScheduleEvent(EVENT_SWELLING_CORRUPTION, 9900);
            }

            void ScatterShaSplash()
            {
                std::list<Creature*> existingPools;
                GetCreatureListWithEntryInGrid(existingPools, me, NPC_SHA_BOLT, ShaSplashOuterRadius * 2.0f);

                std::vector<Position> occupied;
                occupied.reserve(existingPools.size() + ShaSplashPoolsPerWave);
                for (Creature* pool : existingPools)
                    occupied.push_back(*pool);

                float const sectorSize = float(2.0 * M_PI / ShaSplashPoolsPerWave);
                float const rotation = frand(0.0f, sectorSize * ShaSplashPoolsPerWave);
                float const centerZ = ImmerseusCenterPos.GetPositionZ();
                for (uint8 sector = 0; sector < ShaSplashPoolsPerWave; ++sector)
                {
                    bool const inner = sector % 2 == 0;
                    float const minRadius = inner ? ShaSplashInnerRadius : ShaSplashMiddleRadius;
                    float const maxRadius = inner ? ShaSplashMiddleRadius : ShaSplashOuterRadius;
                    for (uint8 attempt = 0; attempt < 24; ++attempt)
                    {
                        bool const useSector = attempt < 8;
                        float const angle = useSector ? rotation + sectorSize * (sector + frand(0.0f, 1.0f))
                                                      : frand(0.0f, sectorSize * ShaSplashPoolsPerWave);
                        float const startRadius = useSector ? minRadius : ShaSplashInnerRadius;
                        float const endRadius = useSector ? maxRadius : ShaSplashOuterRadius;
                        float const radius = std::sqrt(frand(startRadius * startRadius, endRadius * endRadius));
                        float const x = ImmerseusCenterPos.GetPositionX() + radius * std::cos(angle);
                        float const y = ImmerseusCenterPos.GetPositionY() + radius * std::sin(angle);
                        float const z = me->GetMap()->GetHeight(me->GetPhaseMask(), x, y, centerZ + ShaSplashFloorTolerance);
                        if (!std::isfinite(z) || std::abs(z - centerZ) > ShaSplashFloorTolerance)
                            continue;

                        Position const position = { x, y, z, 0.0f };
                        if (std::any_of(occupied.begin(), occupied.end(), [&position](Position const& other)
                        {
                            return position.GetExactDist2dSq(other) < ShaSplashMinimumSpacing * ShaSplashMinimumSpacing;
                        }))
                            continue;

                        if (me->SummonCreature(NPC_SHA_BOLT, position, TEMPSUMMON_TIMED_DESPAWN, ShaSplashPoolDuration))
                        {
                            occupied.push_back(position);
                            break;
                        }
                    }
                }
            }

            void BeginSplit()
            {
                phase = PHASE_IMMERSEUS_SPLIT;
                puddlesRemaining = 0;
                me->SetHealth(1);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                events.Reset();
                scheduler.CancelAll();

                if (targetGUID)
                    me->RemoveChanneledCast(targetGUID);
                targetGUID = ObjectGuid::Empty;
                me->InterruptNonMeleeSpells(false);
                ClearBossPhaseEffects(/*keepShaSplash=*/true);
                summons.DoAction(NPC_SHA_BOLT, ACTION_SHA_SPLASH_MOVE_CENTER);

                events.ScheduleEvent(EVENT_SPLIT, 200);
            }

            void ClearBossPhaseEffects(bool keepShaSplash = false)
            {
                swirlTargetGUID = ObjectGuid::Empty;
                me->RemoveAurasDueToSpell(SPELL_SWIRL);
                summons.DespawnEntry(NPC_SWIRL_TARGET);
                if (!keepShaSplash)
                    DespawnSummon(NPC_SHA_BOLT);
                DespawnSummon(ImmerseusCongealedSha);
                me->RemoveAurasDueToSpell(SPELL_SWELLING_CORRUPTION);

                StopGroundWaves();

                if (instance)
                {
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORROSIVE_BLAST);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SEEPING_SHA_EFF);
                    if (!keepShaSplash)
                        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHA_SPLASH_EFF);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHA_CORRUPTION_DMG);
                }
            }

            void StopGroundWaves()
            {
                std::list<Creature*> swirls;
                GetCreatureListWithEntryInGrid(swirls, me, NPC_SWIRL, 200.0f);
                for (Creature* swirl : swirls)
                    swirl->AI()->DoAction(ACTION_RESET_SWIRLS);

                if (instance)
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SWIRL_SPRAY_EFF);
            }

            void SummonSplitPuddles()
            {
                Player* target = nullptr;
                if (Unit* victim = me->GetVictim())
                    target = victim->GetCharmerOrOwnerPlayerOrPlayerItself();

                if (!target || !target->IsAlive())
                {
                    target = nullptr;
                    for (auto const& reference : me->GetMap()->GetPlayers())
                    {
                        Player* player = reference.GetSource();
                        if (player && player->IsAlive() && !player->IsGameMaster())
                        {
                            target = player;
                            break;
                        }
                    }
                }

                if (!target)
                {
                    EnterEvadeMode();
                    return;
                }

                for (uint8 i = 0; i < ImmerseusPuddlesPerSplit; ++i)
                {
                    float const angle = float(2.0 * M_PI * i / ImmerseusPuddlesPerSplit);
                    Position const spawn = target->GetFirstCollisionPosition(ImmerseusPuddleSpawnRadius, angle);
                    Creature* puddle = me->SummonCreature(NPC_SHA_PUDDLE, spawn, TEMPSUMMON_CORPSE_DESPAWN);
                    if (!puddle)
                        puddle = me->SummonCreature(NPC_SHA_PUDDLE, *target, TEMPSUMMON_CORPSE_DESPAWN);
                    if (!puddle)
                    {
                        EnterEvadeMode();
                        return;
                    }

                    ++puddlesRemaining;
                    puddle->SetFullHealth();
                    if (puddle->AI())
                        puddle->AI()->AttackStart(target);
                }
            }

            void Reform()
            {
                if (phase != PHASE_IMMERSEUS_SPLIT || puddlesRemaining || round >= ImmerseusSplitCount)
                    return;

                events.CancelEvent(EVENT_SPLIT_WAVE);
                StopGroundWaves();

                ++round;
                phase = PHASE_IMMERSEUS_NORMAL;
                uint8 const healthPct = ImmerseusHealthByRound[round];
                auto const health = me->CountPctFromMaxHealth(healthPct);
                me->SetHealth(health ? health : 1);
                me->SetPower(POWER_ENERGY, healthPct);

                me->RemoveAurasDueToSpell(SPELL_SPLIT);
                me->RemoveAurasDueToSpell(SPELL_EMERGE);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                ScheduleBossAbilities();
            }

            void HandleFinishEncounter()
            {
                phase = PHASE_IMMERSEUS_COMPLETE;
                events.Reset();
                scheduler.CancelAll();
                if (targetGUID)
                    me->RemoveChanneledCast(targetGUID);
                targetGUID = ObjectGuid::Empty;
                me->InterruptNonMeleeSpells(false);
                ClearBossPhaseEffects();

                if (Player* player = me->GetMap()->GetFirstPlayerInInstance())
                {
                    player->RewardPersonalLootAndCurrency(me);
                    JustDied(player);
                    me->GetMap()->ToInstanceMap()->PermBindAllPlayers(player);

                    if (Group* group = player->GetGroup())
                        group->UpdateGuildAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET, SPELL_IMMERSEUS_KILL_CREDIT, 0, 0, me, me);
                }

                me->SetFaction(35);
                me->RemoveAllAuras();
                me->GetThreatManager().RemoveMeFromThreatLists();
                me->GetThreatManager().ClearAllThreat();
                me->CombatStop(true);
                me->SetFullHealth();
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);

                if (!instance)
                    return;

                instance->UpdateEncounterState(ENCOUNTER_CREDIT_CAST_SPELL, SPELL_IMMERSEUS_KILL_CREDIT, me);
                instance->DoUpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET, SPELL_IMMERSEUS_KILL_CREDIT);

                // Cho Event
                me->SummonCreature(NPC_LOREWALKER_CHO, choPastImmerseusEvent[0], TEMPSUMMON_MANUAL_DESPAWN);

                if (!instance->GetData(DATA_LFR))
                    if (GameObject* go = ObjectAccessor::GetGameObject(*me, instance ? instance->GetGuidData(IsHeroic() ? GO_TEARS_OF_THE_VALE_HC : GO_TEARS_OF_THE_VALE) : ObjectGuid::Empty))
                        instance->DoRespawnGameObject(go->GetGUID(), 7 * DAY);
            }

            void KilledUnit(Unit* victim) override { }

            void EnterEvadeMode(EvadeReason why = EVADE_REASON_OTHER) override
            {
                ClearBossPhaseEffects();

                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
                me->AddUnitState(UNIT_STATE_EVADE);

                berserkerEvents.Reset();
                scheduler.CancelAll();
                me->RemoveAllAuras();
                Reset();
                me->GetThreatManager().RemoveMeFromThreatLists();
                me->GetThreatManager().ClearAllThreat();
                me->CombatStop(true);
                me->GetMotionMaster()->MovementExpired();
                me->GetMotionMaster()->MoveTargetedHome();

                if (instance)
                {
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SEEPING_SHA_EFF);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHA_SPLASH_EFF);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORROSIVE_BLAST);
                    instance->SetData(DATA_IMMERSEUS, FAIL);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me); // Remove.
                    instance->DoRemoveBloodLustDebuffSpellOnPlayers();
                }

                _EnterEvadeMode(why);

                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_NON_ATTACKABLE);
                _DespawnAtEvade();
            }

            void JustReachedHome() override
            {
                // Prevent calling this if boss is not in Evade mode.
                if (!me->HasUnitState(UNIT_STATE_EVADE))
                    return;

                me->ClearUnitState(UNIT_STATE_EVADE);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);

                DoCast(me, SPELL_ZERO_POWER);
                me->SetPower(POWER_ENERGY, 100);

                _JustReachedHome();
            }

            void JustDied(Unit* killer) override
            {
                summons.DespawnAll();
                DespawnSummon(NPC_SHA_BOLT);
                berserkerEvents.Reset();

                if (instance)
                {
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SEEPING_SHA_EFF);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHA_SPLASH_EFF);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORROSIVE_BLAST);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me); // Remove.
                    instance->SetData(DATA_IMMERSEUS, DONE);
                    instance->DoRemoveBloodLustDebuffSpellOnPlayers();
                }

                _JustDied();
            }

            void CheckSwirlHits()
            {
                if (phase != PHASE_IMMERSEUS_NORMAL || !swirlTargetGUID || !me->HasAura(SPELL_SWIRL))
                    return;

                Creature const* swirlTarget = ObjectAccessor::GetCreature(*me, swirlTargetGUID);
                if (!swirlTarget || !swirlTarget->IsAlive() || !swirlTarget->IsSplineEnabled())
                    return;

                float const jetAngle = me->GetAngle(swirlTarget);
                float const jetLengthSquared = me->GetExactDist2dSq(swirlTarget);
                SpellInfo const* hitSpell = sSpellMgr->GetSpellInfo(SPELL_SWIRL_EFF);
                for (auto const& reference : me->GetMap()->GetPlayers())
                {
                    Player* player = reference.GetSource();
                    if (!player || !player->IsAlive() || player->IsGameMaster())
                        continue;

                    if (std::abs(player->GetPositionZ() - ImmerseusCenterPos.GetPositionZ()) > SwirlJetFloorTolerance ||
                        me->GetExactDist2dSq(player) > jetLengthSquared ||
                        std::abs(std::remainder(me->GetAngle(player) - jetAngle, float(2.0 * M_PI))) > SwirlJetHalfAngle)
                        continue;

                    if (hitSpell)
                        me->SendSpellNonMeleeDamageLog(player, hitSpell->Id, player->GetHealth(), hitSpell->GetSchoolMask(), 0, 0, false, 0);
                    me->Kill(player, true, hitSpell);
                }
            }

            void UpdateAI(uint32 diff) override
            {
                scheduler.Update(diff);

                if (phase == PHASE_IMMERSEUS_COMPLETE || (phase == PHASE_IMMERSEUS_NORMAL && !me->IsInCombat()))
                    return;

                berserkerEvents.Update(diff);
                events.Update(diff);

                while (uint32 eventId = berserkerEvents.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_BERSERK:
                            DoCast(me, SPELL_BERSERK, true);
                            break;
                        case EVENT_CHECK_WIPE:
                            if (instance && instance->IsWipe(100.0f, me))
                            {
                                EnterEvadeMode();
                                return;
                            }

                            berserkerEvents.ScheduleEvent(EVENT_CHECK_WIPE, 1 * IN_MILLISECONDS);
                            break;
                    }
                }

                CheckSwirlHits();

                if ((phase == PHASE_IMMERSEUS_NORMAL && !UpdateVictim()) || me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                while (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        // Phase 1 - Tears of the Vale.

                        case EVENT_SHA_BOLT:
                        {
                            if (phase == PHASE_IMMERSEUS_NORMAL)
                                ScatterShaSplash();

                            events.ScheduleEvent(EVENT_SHA_BOLT, urand(11000, 15000)); // 6 - 20 seconds in logs.
                            break;
                        }

                        case EVENT_SWIRL:
                        {
                            if (phase == PHASE_IMMERSEUS_NORMAL)
                            {
                                Talk(ANN_SWIRL);
                                

                                if (Unit* target = me->GetVictim())
                                    targetGUID = target->GetGUID();
                                
                                scheduler  // Should wait a few seconds on the postision before casting spell 
                                    .Schedule(Milliseconds(2000), [this](TaskContext context)
                                {
                                    DoCast(me, SPELL_SWIRL_SPRAY, true);
                                });

                                float x, y;
                                float sOri = Position::NormalizeOrientation(frand(0.0f, 2 * M_PI));
                                GetPositionWithDistInOrientation(me, 65.0f, sOri, x, y);

                                if (Creature* swirlTarget = me->SummonCreature(NPC_SWIRL_TARGET, x, y, 246.83f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(13100)))
                                {
                                    swirlTargetGUID = swirlTarget->GetGUID();
                                    me->PrepareChanneledCast(sOri, SPELL_SWIRL);
                                    me->SetGuidValue(UNIT_FIELD_CHANNEL_OBJECT, swirlTargetGUID);
                                    me->SetTarget(swirlTargetGUID);
                                }

                                scheduler
                                    .Schedule(Milliseconds(13500), [this](TaskContext context)
                                {
                                    me->RemoveChanneledCast(targetGUID);
                                    targetGUID = ObjectGuid::Empty;
                                });
                            }
                            events.ScheduleEvent(EVENT_SWIRL, urand(46500, 50500)); // 48.5 seconds in logs.
                            break;
                        }

                        case EVENT_CORROSIVE_BLAST:
                        {
                            if (phase == PHASE_IMMERSEUS_NORMAL)
                                if (Unit* mainTarget = me->GetVictim())
                                    DoCast(mainTarget, SPELL_CORROSIVE_BLAST);

                            events.ScheduleEvent(EVENT_CORROSIVE_BLAST, urand(33000, 37000)); // 35 seconds in logs.
                            break;
                        }

                        case EVENT_SWELLING_CORRUPTION:
                        {
                            DoCast(me, SPELL_SWELLING_CORRUPTION_A);
                            events.ScheduleEvent(EVENT_SWELLING_CORRUPTION, 75000); // 75 seconds in logs.
                            break;
                        }

                        // Phase 2 - Split.

                        case EVENT_SPLIT:
                        {
                            Talk(ANN_SPLIT);
                            DoCast(me, SPELL_SPLIT, true);
                            events.ScheduleEvent(EVENT_SUMMON_PUDDLES, 650);
                            events.ScheduleEvent(EVENT_SPLIT_WAVE, 3000);
                            break;
                        }
                        case EVENT_SUMMON_PUDDLES:
                            SummonSplitPuddles();
                            break;
                        case EVENT_SPLIT_WAVE:
                            if (phase == PHASE_IMMERSEUS_SPLIT)
                            {
                                DoCast(me, SPELL_SWIRL_SPRAY, true);
                                events.ScheduleEvent(EVENT_SPLIT_WAVE, 8000);
                            }
                            break;
                        case EVENT_REFORM:
                            Talk(ANN_REFORM);
                            DoCast(me, SPELL_REFORM, true);
                            break;

                        default: break;
                    }
                }

                if (phase == PHASE_IMMERSEUS_NORMAL)
                    DoMeleeAttackIfReady();
            }
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new boss_immerseusAI(creature);
        }
};

// Sha Bolt 71544
struct npc_sha_splash_bolt_immerseus : public ScriptedAI
{
    npc_sha_splash_bolt_immerseus(Creature* creature) : ScriptedAI(creature) { }

    bool movingToCenter = false;

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        Reset();
        DoCast(me, SPELL_SHA_SPLASH, true);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_SHA_SPLASH_MOVE_CENTER || movingToCenter)
            return;

        TempSummon* pool = me->ToTempSummon();
        if (!pool)
            return;

        Movement::MoveSplineInit init(me);
        init.MoveTo(ImmerseusCenterPos.GetPositionX(), ImmerseusCenterPos.GetPositionY(), ImmerseusCenterPos.GetPositionZ(), false);
        init.SetVelocity(ShaSplashMoveSpeed);
        int32 const travelTime = init.Launch();
        if (travelTime <= 0)
        {
            me->DespawnOrUnsummon();
            return;
        }

        // Arrival replaces the normal timed despawn once the pool starts moving.
        pool->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
        movingToCenter = true;

        if (Aura* splash = me->GetAura(SPELL_SHA_SPLASH))
        {
            if (splash->GetDuration() >= 0 && splash->GetDuration() < travelTime)
            {
                splash->SetMaxDuration(std::max(splash->GetMaxDuration(), travelTime));
                splash->SetDuration(travelTime);
            }
        }

        if (AreaTrigger* splashTrigger = me->GetAreaTrigger(SPELL_SHA_SPLASH))
            if (splashTrigger->GetDuration() >= 0 && splashTrigger->GetDuration() < travelTime)
                splashTrigger->SetDuration(travelTime);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (movingToCenter && !me->IsSplineEnabled())
            me->DespawnOrUnsummon();
    }
};

// Swirl 71548
struct npc_swirl_immerseus : public ScriptedAI
{
    npc_swirl_immerseus(Creature* creature) : ScriptedAI(creature) { }

    TaskScheduler scheduler;
    float x, y;

    void Reset() override
    {
        scheduler.CancelAll();
        me->RemoveAurasDueToSpell(SPELL_SWIRL_SPRAY_AT);
        x = me->GetPositionX(); y = me->GetPositionY();
    }

    void DoAction(int32 actionId) override
    {
        switch (actionId)
        {
            case ACTION_START_INTRO:
                scheduler.CancelAll();
                DoCast(me, SPELL_SWIRL_SPRAY_AT, true);
                if (Aura* wave = me->GetAura(SPELL_SWIRL_SPRAY_AT))
                {
                    wave->SetMaxDuration(SwirlWaveDurationMs);
                    wave->SetDuration(SwirlWaveDurationMs);
                }
            
                scheduler
                    .Schedule(Milliseconds(100), [this](TaskContext context)
                {
                    me->GetMotionMaster()->MovePoint(0, x + frand(-5.0f, 5.0f), y + frand(-10.0f, 10.0f), me->GetPositionZ());
                    context.Repeat(Milliseconds(me->GetSplineDuration()));
                });
                break;
            case ACTION_RESET_SWIRLS:
                me->GetMotionMaster()->Clear();
                Reset();
                me->GetMotionMaster()->MoveTargetedHome();
                break;
        }
    }

    void UpdateAI(uint32 diff) override 
    {
        scheduler.Update(diff);
    }
};

// Swirl Target 71550
struct npc_swirl_target_immerseus : public ScriptedAI
{
    npc_swirl_target_immerseus(Creature* creature) : ScriptedAI(creature) { }

    TaskScheduler scheduler;

    void Reset() override
    {
        scheduler.CancelAll();
        me->SetReactState(REACT_PASSIVE);
        me->SetSpeed(MOVE_RUN, 2.5f);
        me->SetSpeed(MOVE_WALK, 2.5f);
    }

    void IsSummonedBy(Unit* summoner) override
    {
        ObjectGuid const summonerGuid = summoner->GetGUID();
        scheduler.Schedule(SwirlRotationDelay, [this, summonerGuid](TaskContext)
        {
            Unit const* immerseus = ObjectAccessor::GetUnit(*me, summonerGuid);
            if (!immerseus || !immerseus->IsAlive())
                return;

            bool const clockwise = IsHeroic() || urand(0, 1);
            float const radius = me->GetExactDist2d(&ImmerseusCenterPos);
            float const initialAngle = immerseus->GetAngle(me);

            Movement::MoveSplineInit init(me);
            for (uint8 i = 1; i < 41; ++i)
            {
                float const step = float(i * M_PI / 20.0);
                float const angle = Position::NormalizeOrientation(initialAngle + (clockwise ? -step : step));
                float const x = ImmerseusCenterPos.GetPositionX() + radius * std::cos(angle);
                float const y = ImmerseusCenterPos.GetPositionY() + radius * std::sin(angle);
                init.Path().push_back(G3D::Vector3(x, y, me->GetPositionZ()));
            }

            init.SetCyclic();
            init.Launch();
        });
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }
};

// Sha Puddle 71603
struct npc_sha_puddle_immerseus : public ScriptedAI
{
    npc_sha_puddle_immerseus(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_DISABLE_MOVE);
        me->SetReactState(REACT_AGGRESSIVE);
        DoCast(me, SPELL_SHA_SLIME, true);
        me->SetInCombatWithZone();
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

    void JustDied(Unit* /*killer*/) override
    {
        // Split puddles count towards the original add-kill achievement.
        if (Creature* immerseus = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IMMERSEUS) : ObjectGuid::Empty))
            immerseus->AI()->SetData(TYPE_NO_MORE_TEARS, 1);

        DoCast(me, SPELL_SHA_RESIDUE, true);
        me->DespawnOrUnsummon(200);
    }
};

// Contaminated Puddle 71604
struct npc_contaminated_puddle_immerseus : public ScriptedAI
{
    npc_contaminated_puddle_immerseus(Creature* creature) : ScriptedAI(creature) 
    {
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_INCREASE_HEALTH, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
    }

    TaskScheduler scheduler;
    ObjectGuid summonerGUID;
    bool reachedBoss;
    bool hasCleared;

    void IsSummonedBy(Unit* summoner) override
    {
        reachedBoss = false;
        hasCleared  = false;
        me->SetInCombatWithZone();
        me->SetHealth(me->CountPctFromMaxHealth(1));
        DoCast(me, SPELL_CONGEALING_AURA, true);
        me->SetReactState(REACT_PASSIVE);

        summonerGUID = summoner->GetGUID();

        scheduler
            .Schedule(Seconds(2), [this](TaskContext context)
        {
            if (Creature* Immerseus = ObjectAccessor::GetCreature(*me, summonerGUID))
            {
                me->GetMotionMaster()->MoveFollow(Immerseus, 2.0f, me->GetAngle(Immerseus));

                if (me->GetExactDist2d(Immerseus) <= 20.0f && !reachedBoss)
                {
                    reachedBoss = true;
                    me->GetMotionMaster()->MovementExpired();
                    me->DespawnOrUnsummon(0.2 * IN_MILLISECONDS);

                    Immerseus->CastSpell(Immerseus, me->HasAura(SPELL_PURIFIED) ? SPELL_ERRUPTING_WATER : SPELL_ERRUPTING_SHA, true);

                    return;
                }

                context.Repeat(Seconds(1));
            }
        });
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }
};

// Tears of the Vale 73638
struct npc_tears_of_the_vale : public ScriptedAI
{
    npc_tears_of_the_vale(Creature* creature) : ScriptedAI(creature) { }

    TaskScheduler scheduler;

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        if (Creature* immerseus = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IMMERSEUS) : ObjectGuid::Empty))
            immerseus->AI()->JustSummoned(me);

        scheduler
            .Schedule(Seconds(3), Seconds(8), [this](TaskContext context)
        {
            DoCast(me, SPELL_CRY_CRY_CRY);
            context.Repeat(Seconds(8), Seconds(14));
        });
    }

    void JustDied(Unit* killer) override
    {
        if (Creature* immerseus = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IMMERSEUS) : ObjectGuid::Empty))
            immerseus->AI()->SetData(TYPE_NO_MORE_TEARS, 1);
    }

    void UpdateAI(uint32 diff) override 
    {
        scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }
};

// Sha Bolt 143290
class spell_immerseus_sha_bolt : public SpellScript
{
    PrepareSpellScript(spell_immerseus_sha_bolt);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, GetSpellInfo()->Effects[EFFECT_0].BasePoints, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_sha_bolt::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Swirl Spray 143415
class spell_swirl_spray : public SpellScript
{
    PrepareSpellScript(spell_swirl_spray);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* target = GetHitCreature())
            target->AI()->DoAction(ACTION_START_INTRO);
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([=](WorldObject* target) { return target->GetEntry() != NPC_SWIRL; });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_swirl_spray::HandleDummy, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_swirl_spray::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// Swirl Areatrigger 143410
class spell_immersius_swirl_at_aura : public AuraScript
{
    PrepareAuraScript(spell_immersius_swirl_at_aura);

    void HandleOnRemove(AuraEffect const* /*aureff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* owner = GetOwner()->ToCreature())
            owner->AI()->DoAction(ACTION_RESET_SWIRLS);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_immersius_swirl_at_aura::HandleOnRemove, EFFECT_0, SPELL_AURA_AREA_TIRGGER, AURA_EFFECT_HANDLE_REAL);
    }
};

// Split 143020
class spell_immerseus_split : public SpellScript
{
    PrepareSpellScript(spell_immerseus_split);

    void PreventStun()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (!caster || !target)
            return;

        // No need to stun the boss.
        PreventHitDefaultEffect(EFFECT_0);
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (!caster || !target)
            return;

        if (!caster->ToCreature())
            return;

        if (caster->ToCreature()->GetEntry() != NPC_IMMERSEUS)
            return;

        caster->SendClearTarget(); // couldn`t call UNIT_FLAG_NOT_SELECTABLE cuz it`ll break DBM

        // Handle Submerging.
        caster->CastSpell(caster, SPELL_SUBMERGE, false);
    }

    void Register() override
    {
        BeforeHit += SpellHitFn(spell_immerseus_split::PreventStun);
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_split::HandleScript, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Reform 143469
class spell_immerseus_reform : public SpellScript
{
    PrepareSpellScript(spell_immerseus_reform);

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (caster && caster->GetEntry() == NPC_IMMERSEUS)
            CAST_AI(boss_immerseus::boss_immerseusAI, caster->AI())->Reform();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_reform::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Congealing 143538
class spell_immerseus_congealing : public AuraScript
{
    PrepareAuraScript(spell_immerseus_congealing);

    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();

        if (!caster || !target)
            return;

        // Calculate correct stacks count (+1 for every 10% health healed).
        uint8 stackCount = floor(caster->GetHealthPct() / 10);

        // Should not add anything if stacks should be 0. 
        if (stackCount < 1)
            return;

        // Add the aura and set the stack count.
        if (stackCount >= 1 && !caster->GetAura(SPELL_CONGEALING))
        {
            if (Aura* congealing = caster->AddAura(SPELL_CONGEALING, caster))
                congealing->SetStackAmount(stackCount);
        }
        else
        {
            if (Aura* congealing = caster->GetAura(SPELL_CONGEALING))
                congealing->SetStackAmount(stackCount);
        }

        // Handle Purified aura addition and cast the buffs.
        if (stackCount == 10 && caster->HealthAbovePct(99) && !caster->HasAura(SPELL_PURIFIED))
        {
            caster->CastSpell(caster, SPELL_PURIFIED, true);

            caster->CastSpell(caster, SPELL_PURIFIED_RESIDUE, true);
            caster->RemoveAurasDueToSpell(GetSpellInfo()->Id);
            caster->RemoveAurasDueToSpell(SPELL_CONGEALING);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_immerseus_congealing::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// Swirl 143309
class spell_immerseus_swirl_aura : public AuraScript
{
    PrepareAuraScript(spell_immerseus_swirl_aura);

    void OnUpdate(uint32 diff)
    {
        if (GetCaster() && GetCaster()->GetTarget())
            if (Unit* owner = ObjectAccessor::GetUnit(*GetCaster(), GetCaster()->GetTarget()))
                GetCaster()->UpdateOrientation(GetCaster()->GetAngle(owner)); // Handle update server-side orientation
    }

    void Register() override
    {
        OnAuraUpdate += AuraUpdateFn(spell_immerseus_swirl_aura::OnUpdate);
    }
};

// Split Sha Missle 143453, 143454
class spell_immerseus_split_sha_missle_eff : public SpellScript
{
    PrepareSpellScript(spell_immerseus_split_sha_missle_eff);

    void HandleEffectHitTarget(SpellEffIndex eff_idx)
    {
        if (GetCaster() && GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetBossState(DATA_IMMERSEUS) != IN_PROGRESS)
            PreventHitEffect(eff_idx);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_immerseus_split_sha_missle_eff::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

// Sha Splash Eff 143297
class spell_immerseus_sha_splash_eff : public AuraScript
{
    PrepareAuraScript(spell_immerseus_sha_splash_eff);

    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        if (GetCaster())
            RefreshDuration();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_immerseus_sha_splash_eff::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// Swelling Corruption Announce 143578
class spell_immerseus_swelling_corruption_ann : public SpellScript
{
    PrepareSpellScript(spell_immerseus_swelling_corruption_ann);

    void HandleEffectHitTarget(SpellEffIndex eff_idx)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_SWELLING_CORRUPTION, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_immerseus_swelling_corruption_ann::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Swelling Corruption 143574
class spell_immersius_swelling_corruption : public AuraScript
{
    PrepareAuraScript(spell_immersius_swelling_corruption);

    void HandleOnApply(AuraEffect const* /*aureff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* owner = GetOwner()->ToCreature())
        {
            //uint8 stacks = owner->GetPower(POWER_ENERGY) % 2 == 0 ? owner->GetPower(POWER_ENERGY) / 2 : (owner->GetPower(POWER_ENERGY) - 1) / 2;
            uint8 stacks = 10;
            SetStackAmount(stacks);
        }
    }

    void HandleOnProc(ProcEventInfo& eventInfo)
    {
        if (Unit* owner = GetOwner()->ToUnit())
        {
            if (Unit* target = eventInfo.GetActor())
            {
                owner->CastSpell(target, SPELL_SHA_CORRUPTION_DMG, true);
                owner->CastSpell(owner, SPELL_SHA_CORRUPTION_SUMM, true);

                // remove stack per hit
                if (GetStackAmount() > 1)
                    SetStackAmount(GetStackAmount() - 1);
                else
                    owner->RemoveAurasDueToSpell(GetSpellInfo()->Id);
            }
        }
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.TriggeredBySpell()->m_targets.GetUnitTarget() == eventInfo.GetActionTarget();
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_immersius_swelling_corruption::HandleOnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnProc += AuraProcFn(spell_immersius_swelling_corruption::HandleOnProc);
        DoCheckProc += AuraCheckProcFn(spell_immersius_swelling_corruption::CheckProc);
    }
};

// Swelling Corruption Summ 143581
class spell_immerseus_swelling_corruption_summ : public SpellScript
{
    PrepareSpellScript(spell_immerseus_swelling_corruption_summ);

    void HandleEffectHitTarget(SpellEffIndex eff_idx)
    {
        if (GetCaster() && GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetBossState(DATA_IMMERSEUS) != IN_PROGRESS)
            PreventHitEffect(eff_idx);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_immerseus_swelling_corruption_summ::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

// Sha Pool Puddles Ping 143461
class spell_immerseus_sha_pool_puddles_ping : public SpellScript
{
    PrepareSpellScript(spell_immerseus_sha_pool_puddles_ping);

    std::list<uint64> affectedPuddles;

    bool Load() override
    {
        affectedPuddles.clear();
        return true;
    }

    void HandleEffectHitTarget(SpellEffIndex eff_idx)
    {
        if (Unit* caster = GetCaster())
        {
            if (Creature* target = GetHitCreature())
            {
                affectedPuddles.push_back(target->GetGUID());
                caster->SetObjectScale(caster->GetObjectScale() + 0.12f);
            }
        }
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([=](WorldObject* target) { return target->GetEntry() != NPC_SHA_PUDDLE && target->GetEntry() != NPC_CONTAMINATED_PUDDLE; });
        targets.remove_if([=](WorldObject* target) { return target && target->ToCreature() && std::find(affectedPuddles.begin(), affectedPuddles.end(), target->ToCreature()->GetGUID()) != affectedPuddles.end(); });

        // Range Sort
        targets.remove_if([=](WorldObject* target) { return target && target->ToUnit() && GetCaster() && GetCaster()->GetExactDist2d(target->ToUnit()) > (GetCaster()->GetObjectScale() * 16.0f) / 2.0f; });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_sha_pool_puddles_ping::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_immerseus_sha_pool_puddles_ping::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// Sha Pool 143462
class spell_immerseus_sha_pool : public AuraScript
{
    PrepareAuraScript(spell_immerseus_sha_pool);

    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* owner = GetOwner()->ToUnit())
            owner->SetObjectScale(owner->GetObjectScale() + 0.12f);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_immerseus_sha_pool::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// Sha Pool Players Ping 143460
class spell_immerseus_sha_pool_players_ping : public SpellScript
{
    PrepareSpellScript(spell_immerseus_sha_pool_players_ping);

    void HandleEffectHitTarget(SpellEffIndex eff_idx)
    {
        if (Unit* caster = GetCaster())
            if (Unit* target = GetHitUnit())
                caster->SetObjectScale(1.0f); // set to default
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Range Sort
        targets.remove_if([=](WorldObject* target) { return target && target->ToPlayer() && GetCaster() && GetCaster()->GetExactDist2d(target->ToPlayer()) > (GetCaster()->GetObjectScale() * 31.0f) / 2.0f; });

        if (targets.size() > 1)
            Trinity::Containers::RandomResizeList(targets, 1);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_sha_pool_players_ping::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_immerseus_sha_pool_players_ping::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Sha Pool Players Ping 143460
class spell_immerseus_sha_pool_players_ping_aura : public AuraScript
{
    PrepareAuraScript(spell_immerseus_sha_pool_players_ping_aura);

    void CalculateTick(AuraEffect const*, int32& damage)
    {
        if (Unit* owner = GetOwner()->ToUnit())
        {
            if (GetStackAmount() < 2)
                return;

            int32 calculatedAmount = 15000 * std::pow(6, GetStackAmount() - 1);
            damage = calculatedAmount;
        }
    }

    void HandleEffectCalcAmount(AuraEffect const* /*aurEff*/, float& amount, bool& canBeRecalculated)
    {
        if (Unit* owner = GetOwner()->ToUnit())
        {
            if (GetStackAmount() < 2)
                return;

            uint32 calculatedAmount = 15000 * std::pow(6, GetStackAmount() - 1);
            amount = calculatedAmount;
        }

        canBeRecalculated = true;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_immerseus_sha_pool_players_ping_aura::HandleEffectCalcAmount, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        DoEffectCalcTickAmount += AuraEffectCalcTickAmountFn(spell_immerseus_sha_pool_players_ping_aura::CalculateTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// Seeping Sha Eff 143286
class spell_immerseus_seeping_sha_eff : public SpellScript
{
    PrepareSpellScript(spell_immerseus_seeping_sha_eff);

    void HandleEffectHitTarget(SpellEffIndex eff_idx)
    {
        Creature* caster = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (caster && caster->GetEntry() == NPC_IMMERSEUS)
            if (CAST_AI(boss_immerseus::boss_immerseusAI, caster->AI())->phase == PHASE_IMMERSEUS_SPLIT)
                PreventHitEffect(eff_idx);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_seeping_sha_eff::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_seeping_sha_eff::HandleEffectHitTarget, EFFECT_1, SPELL_EFFECT_KNOCK_BACK);
    }
};

// Split 143020
class spell_immersius_split_aura : public AuraScript
{
    PrepareAuraScript(spell_immersius_split_aura);

    void HandleOnApply(AuraEffect const* /*aureff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetOwner() && GetOwner()->GetEntry() != NPC_IMMERSEUS)
            SetDuration(3 * MINUTE * IN_MILLISECONDS);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_immersius_split_aura::HandleOnApply, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// Sha Corruption Eff 143579
class spell_immerseus_sha_corruption_eff : public AuraScript
{
    PrepareAuraScript(spell_immerseus_sha_corruption_eff);

    void HandleEffectCalcAmount(AuraEffect const* /*aurEff*/, float& amount, bool& /*canBeRecalculated*/)
    {
        uint8 const stacks = GetStackAmount();
        // AuraEffect applies stacks after the per-stack amount is calculated.
        if (stacks > ShaCorruptionDamageStackCap)
            amount *= float(ShaCorruptionDamageStackCap) / stacks;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_immerseus_sha_corruption_eff::HandleEffectCalcAmount, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 1017. Summoned by 143298 - Sha Splash
class sat_sha_splash : public IAreaTriggerAura
{
    bool CheckTriggering(WorldObject* triggering) override
    {
        return triggering && triggering->ToPlayer() && triggering->ToPlayer()->IsAlive();
    }

    void OnInit() override
    {
        GetAreaTrigger()->AttachToTarget();
    }

    void OnTriggeringApply(WorldObject* triggering) override
    {
        if (Unit* source = GetCaster())
            if (Player* player = triggering->ToPlayer())
                source->AddAura(SPELL_SHA_SPLASH_EFF, player);
    }

    void OnTriggeringRemove(WorldObject* triggering) override
    {
        if (Player* player = triggering->ToPlayer())
            player->RemoveAurasDueToSpell(SPELL_SHA_SPLASH_EFF, GetAreaTrigger()->GetCasterGUID());
    }
};

// 1024. Summoned by 143410 - Swirl
class sat_immersius_swirl : public IAreaTriggerAura
{
    bool CheckTriggering(WorldObject* triggering) override
    {
        return triggering && triggering->ToPlayer() && triggering->ToPlayer()->IsAlive();
    }

    void OnInit() override
    {
        GetAreaTrigger()->AttachToTarget();
    }

    void OnTriggeringApply(WorldObject* triggering) override
    {
        if (Unit* source = GetCaster())
            if (Player* player = triggering->ToPlayer())
                source->CastSpell(player, SPELL_SWIRL_SPRAY_EFF, true);
    }

    void OnTriggeringRemove(WorldObject* triggering) override
    {
        if (Player* player = triggering->ToPlayer())
            player->RemoveAurasDueToSpell(SPELL_SWIRL_SPRAY_EFF, GetAreaTrigger()->GetCasterGUID());
    }
};

// 1016. Summoned by 143281 - Seeping Sha
class sat_immersius_seeping_sha : public IAreaTriggerAura
{
    bool CheckTriggering(WorldObject* triggering) override
    {
        return triggering && triggering->ToPlayer() && triggering->ToPlayer()->IsAlive();
    }

    void OnTriggeringApply(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            if (Unit* caster = GetCaster())
                caster->CastSpell(itr, SPELL_SEEPING_SHA_EFF, true);
    }

    void OnTriggeringRemove(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            itr->RemoveAurasDueToSpell(SPELL_SEEPING_SHA_EFF);
    }
};

// 1018. Swirl visual. The boss checks hits against the moving beam.
class sat_immersius_main_swirl : public IAreaTrigger
{
};

void AddSC_immerseus()
{
    new boss_immerseus();
    new creature_script<npc_sha_splash_bolt_immerseus>("npc_sha_splash_bolt_immerseus");
    new creature_script<npc_swirl_immerseus>("npc_swirl_immerseus");
    new creature_script<npc_swirl_target_immerseus>("npc_swirl_target_immerseus");
    new creature_script<npc_sha_puddle_immerseus>("npc_sha_puddle_immerseus");
    new creature_script<npc_contaminated_puddle_immerseus>("npc_contaminated_puddle_immerseus");
    new creature_script<npc_tears_of_the_vale>("npc_tears_of_the_vale");

    new spell_script<spell_immerseus_sha_bolt>("spell_immerseus_sha_bolt");
    new spell_script<spell_swirl_spray>("spell_swirl_spray");
    new aura_script<spell_immersius_swirl_at_aura>("spell_immersius_swirl_at_aura");
    new spell_script<spell_immerseus_split>("spell_immerseus_split");
    new spell_script<spell_immerseus_reform>("spell_immerseus_reform");
    new aura_script<spell_immerseus_congealing>("spell_immerseus_congealing");
    new aura_script<spell_immerseus_swirl_aura>("spell_immerseus_swirl_aura");
    new spell_script<spell_immerseus_split_sha_missle_eff>("spell_immerseus_split_sha_missle_eff");
    new aura_script<spell_immerseus_sha_splash_eff>("spell_immerseus_sha_splash_eff");
    new spell_script<spell_immerseus_swelling_corruption_ann>("spell_immerseus_swelling_corruption_ann");
    new aura_script<spell_immersius_swelling_corruption>("spell_immersius_swelling_corruption");
    new spell_script<spell_immerseus_swelling_corruption_summ>("spell_immerseus_swelling_corruption_summ");
    new spell_script<spell_immerseus_sha_pool_puddles_ping>("spell_immerseus_sha_pool_puddles_ping");
    new aura_script<spell_immerseus_sha_pool>("spell_immerseus_sha_pool");
    new spell_script<spell_immerseus_sha_pool_players_ping>("spell_immerseus_sha_pool_players_ping");
    new aura_script<spell_immerseus_sha_pool_players_ping_aura>("spell_immerseus_sha_pool_players_ping_aura");
    new spell_script<spell_immerseus_seeping_sha_eff>("spell_immerseus_seeping_sha_eff");
    new aura_script<spell_immersius_split_aura>("spell_immersius_split_aura");
    new aura_script<spell_immerseus_sha_corruption_eff>("spell_immerseus_sha_corruption_eff");
    new atrigger_script<sat_sha_splash>("sat_sha_splash");
    new atrigger_script<sat_immersius_swirl>("sat_immersius_swirl");
    new atrigger_script<sat_immersius_seeping_sha>("sat_immersius_seeping_sha");
    new atrigger_script<sat_immersius_main_swirl>("sat_immersius_main_swirl");
}
