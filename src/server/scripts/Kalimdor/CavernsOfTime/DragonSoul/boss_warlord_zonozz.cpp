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

#include "ScriptPCH.h"
#include "CreatureTextMgr.h"
#include "Containers.h"
#include "MoveSplineInit.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "dragon_soul.h"
#include <algorithm>
#include <cmath>

enum ScriptedTexts
{
    SAY_AGGRO       = 0,
    SAY_DEATH       = 1,
    SAY_INTRO       = 2,
    SAY_KILL        = 3,
    SAY_SHADOWS     = 4,
    SAY_BLOOD       = 5,
    SAY_VOID        = 6,
    SAY_AGGRO_1     = 7,
    SAY_DEATH_1     = 8,
    SAY_INTRO_1     = 9,
    SAY_KILL_1      = 10,
    SAY_SHADOWS_1   = 11,
    SAY_BLOOD_1     = 12,
    SAY_VOID_1      = 13,
};

enum Spells
{
    SPELL_BERSERK                           = 26662,
    SPELL_FOCUSED_ANGER                     = 104543,
    SPELL_PSYCHIC_DRAIN                     = 104323,
    SPELL_PSYCHIC_DRAIN_DMG                 = 104322,
    SPELL_DISRUPTING_SHADOWS                = 103434,
    SPELL_DISRUPTING_SHADOWS_DMG            = 103948, // on dispel
    SPELL_VOID_OF_THE_UNMAKING_1            = 103521, // on void
    SPELL_VOID_OF_THE_UNMAKING_VISUAL       = 109187, // visual
    SPELL_VOID_OF_THE_UNMAKING_SUMMON_1     = 103571,
    SPELL_VOID_OF_THE_UNMAKING_SUMMON_2     = 110780, // ?
    SPELL_VOID_OF_THE_UNMAKING_PREVENT      = 103627,
    SPELL_VOID_OF_THE_UNMAKING_DUMMY_1      = 103946, // boss casts beam on void
    SPELL_VOID_DIFFUSION_DMG                = 103527,
    SPELL_VOID_DIFFUSION_BUFF               = 106836,
    SPELL_VOID_DIFFUSION_DEBUFF             = 104031, // debuf on boss
    SPELL_BLACK_BLOOD_ERUPTION              = 108799,
    SPELL_BLACK_BLOOD_ERUPTION_DMG          = 108794,
    SPELL_TANTRUM                           = 103953,
    SPELL_DARKNESS                          = 109413,
    SPELL_EYE_OF_GORATH                     = 109190,
    SPELL_CLAW_OF_GORATH                    = 109191,
    SPELL_FLAIL_OF_GORATH                   = 109193,

    SPELL_ZONOZZ_WHISPER_AGGRO              = 109874,
    SPELL_ZONOZZ_WHISPER_INTRO              = 109875,
    SPELL_ZONOZZ_WHISPER_DEATH              = 109876,
    SPELL_ZONOZZ_WHISPER_KILL               = 109877,
    SPELL_ZONOZZ_WHISPER_BLOOD              = 109878,
    SPELL_ZONOZZ_WHISPER_SHADOWS            = 109879,
    SPELL_ZONOZZ_WHISPER_VOID               = 109880,

    SPELL_BLOOD_OF_GORATH_DUMMY             = 103932,
    SPELL_BLACK_BLOOD_OF_GORATH             = 104377, // by tentacles
    SPELL_BLACK_BLOOD_OF_GORATH_SELF        = 104378, // by boss

    SPELL_SLUDGE_SPEW                       = 110297,
    SPELL_WILD_FLAIL                        = 109199,

    SPELL_OOZE_SPIT                         = 109396,

    SPELL_SHADOW_GAZE                       = 104347,
    SPELL_SOLO_FRONTAL_MARKER              = 83127,  // Shockwave Stalker Visual
    SPELL_SOLO_FRONTAL_DAMAGE              = 38205,  // Shadow Blast
    SPELL_SOLO_FRONTAL_VISUAL              = 78954,  // Cosmetic - Twilight Breath
    SPELL_SOLO_WIPE_VISUAL                 = 118437, // Cosmetic - Shadow Nova
    SPELL_SOLO_RITUAL_CHANNEL              = 170000, // Ritual of the Unmaking
    SPELL_SOLO_RITUAL_VULNERABILITY        = 170001, // Shattered by the Void
};

enum Adds
{
    NPC_VOID_OF_THE_UNMAKING_1  = 55334,
    NPC_VOID_OF_THE_UNMAKING_2  = 58473, // ? second summon spell
    NPC_CLAW_OF_GORATH          = 55418,
    NPC_EYE_OF_GORATH           = 55416,
    NPC_FLAIL_OF_GORATH         = 55417,
};

enum Events
{
    EVENT_BERSERK               = 1,
    EVENT_FOCUSED_ANGER         = 2,
    EVENT_PSYCHIC_DRAIN         = 3,
    EVENT_DISRUPTING_SHADOWS    = 4,
    EVENT_VOID_OF_THE_UNMAKING  = 5,
    EVENT_CHECK_DISTANCE        = 6,
    EVENT_CONTINUE              = 7,
    EVENT_UPDATE_AURA           = 8,
    EVENT_TANTRUM_1             = 9,
    EVENT_TANTRUM_2             = 10,
    EVENT_TANTRUM_3             = 11,
    EVENT_END_TANTRUM_1         = 12,
    EVENT_END_TANTRUM_2         = 13,
    EVENT_SLUDGE_SPEW           = 14,
    EVENT_WILD_FLAIL            = 15,
    EVENT_OOZE_SPIT             = 16,
    EVENT_SHADOW_GAZE           = 17,
    EVENT_SOLO_MOVE_TO_CENTER   = 18,
    EVENT_SOLO_CHECK_MOVEMENT   = 19,
    EVENT_SOLO_WIPE             = 20,
    EVENT_SOLO_SPAWN_ORB        = 21,
    EVENT_SOLO_END_STUN         = 22,
    EVENT_SOLO_WIPE_IMPACT      = 23,
    EVENT_SOLO_FRONTAL          = 24,
    EVENT_SOLO_FRONTAL_IMPACT   = 25,
    EVENT_SOLO_FRONTAL_RECOVER  = 26,
};

enum MiscData
{
    POINT_VOID          = 1,
    DATA_ACHIEVE        = 2,
    DATA_PHASE_COUNT    = 3,
    DATA_VOID           = 4,
    DATA_SOLO_ZONOZZ    = 5,
    DATA_SOLO_VOID_MISSED = 6,
    DATA_SOLO_VOID_CAUGHT = 7,
    POINT_SOLO_CENTER   = 8,
};

namespace
{
    Position const centerPos = { -1769.329956f, -1916.869995f, -226.28f, 0.0f };
    constexpr float SoloOrbSpawnDistance = 30.0f;
    constexpr float SoloOrbContactRadius = 3.0f;
    constexpr uint32 SoloOrbWindup = 5000;
    constexpr uint32 SoloWipeVisualLeadTime = 900;
    constexpr uint32 SoloFrontalWindup = 2500;
    constexpr uint32 SoloFrontalRecovery = 1500;
    constexpr float SoloFrontalRange = 30.0f;
    constexpr float SoloFrontalArc = float(M_PI / 2.0);
    constexpr uint32 SoloFrontalMinDamage = 1000000;
    constexpr uint32 SoloFrontalEdgeMarkers = 5;
    constexpr uint32 SoloFrontalArcSegments = 6;

    // The solo percentages are stored in inactive SpellEffect.dbc slots.
    constexpr SpellEffIndex SoloOrbContactPct = EFFECT_3;
    constexpr SpellEffIndex SoloOrbExplosionPct = EFFECT_4;
    constexpr SpellEffIndex SoloShadowGazePct = EFFECT_3;
    constexpr SpellEffIndex SoloCombatDuration = EFFECT_3;

    int32 GetSoloZonozzSetting(Unit* caster, uint32 spellId, SpellEffIndex tuningIndex, int32 fallback)
    {
        if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId, caster->GetMap()->GetDifficulty()))
        {
            SpellEffectInfo const& tuning = spell->Effects[tuningIndex];
            if (!tuning.IsEffect() && tuning.BasePoints > 0)
                return tuning.BasePoints;
        }

        return fallback;
    }

    void CastSoloZonozzDamage(Unit* caster, Unit* target, uint32 spellId, SpellEffIndex tuningIndex, bool triggered)
    {
        int32 const percent = GetSoloZonozzSetting(caster, spellId, tuningIndex, 0);
        if (percent > 0)
            caster->CastCustomSpell(spellId, SPELLVALUE_BASE_POINT0,
                int32(target->CountPctFromMaxHealth(percent)), target, triggered);
        else
            caster->CastSpell(target, spellId, triggered);
    }
}

const Position tentaclePos[14] = 
{
    { -1702.57f,     -1884.71f,     -221.513f, 3.63029f  },
    { -1801.84f,     -1851.69f,     -221.436f, 5.2709f   },
    { -1792.2f,      -1988.63f,     -221.373f, 1.41372f  },
    { -1834.55f,     -1952.28f,     -221.38f,  0.628318f },
    { -1734.35f,     -1983.18f,     -221.445f, 2.14675f  },
    { -1745.46f,     -1847.31f,     -221.437f, 4.43314f  },
    { -1839.37f,     -1895.09f,     -221.381f, 5.98648f  },
    { -1696.95f,     -1941.09f,     -221.292f, 1.90241f  },

    { -1739.246826f, -1885.623047f, -226.28f,  4.44f     },
    { -1791.315552f, -1885.340820f, -226.06f,  4.94f     },
    { -1801.412476f, -1939.772217f, -226.13f,  0.84f     },
    { -1759.518921f, -1957.948853f, -226.00f,  1.67f     },

    { -1774.998413f, -1937.956299f, -226.35f,  1.30f     },
    { -1748.312256f, -1901.348877f, -226.17f,  3.87f     }
};

class boss_warlord_zonozz: public CreatureScript
{
    public:
        boss_warlord_zonozz() : CreatureScript("boss_warlord_zonozz") { }

        struct boss_warlord_zonozzAI : public BossAI
        {
            boss_warlord_zonozzAI(Creature* creature) : BossAI(creature, DATA_ZONOZZ)
            {             
                me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
                me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_CONFUSE, true);
                me->setActive(true);
                bIntro = false;
                phaseCount = 0;
            }

            void Reset() override
            {
                ClearSoloPhase();
                _Reset();

                me->SetReactState(REACT_AGGRESSIVE);

                me->GetMap()->SetWorldState(WORLDSTATE_PING_PONG_CHAMPION, 0);
                phaseCount = 0;
                _soloEncounter = false;

                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLACK_BLOOD_OF_GORATH);
            }

            void MoveInLineOfSight(Unit* who) override
            {
                if (bIntro)
                    return;

                if (who->GetTypeId() != TYPEID_PLAYER)
                    return;

                if (!me->IsWithinDistInMap(who, 100.0f, false))
                    return;

                Talk(SAY_INTRO);
                DoCastAOE(SPELL_ZONOZZ_WHISPER_INTRO, true);
                bIntro = true;
            }

            void JustEngagedWith(Unit* /*who*/) override
            {
                if (instance->GetBossState(DATA_MORCHOK) != DONE)
                {
                    EnterEvadeMode();
                    instance->DoNearTeleportPlayers(portalsPos[0]);
                    return;
                }

                me->GetMap()->SetWorldState(WORLDSTATE_PING_PONG_CHAMPION, 0);
                phaseCount = 0;

                me->SetReactState(REACT_AGGRESSIVE);

                Talk(SAY_AGGRO);
                DoCastAOE(SPELL_ZONOZZ_WHISPER_AGGRO, true);

                Difficulty const difficulty = GetDifficulty();
                _soloEncounter = (difficulty == RAID_DIFFICULTY_10MAN_NORMAL || difficulty == RAID_DIFFICULTY_10MAN_HEROIC) &&
                    me->GetMap()->GetPlayersCountExceptGMs() <= 1;

                if (IsSoloHeroic())
                    StartSoloCombat();
                else
                    events.ScheduleEvent(EVENT_CHECK_DISTANCE, 5000);

                if (!_soloEncounter)
                {
                    events.ScheduleEvent(EVENT_BERSERK, 6 * MINUTE * IN_MILLISECONDS);
                    events.ScheduleEvent(EVENT_FOCUSED_ANGER, 10500);
                    events.ScheduleEvent(EVENT_VOID_OF_THE_UNMAKING, 5500);
                    events.ScheduleEvent(EVENT_PSYCHIC_DRAIN, 13000);
                    events.ScheduleEvent(EVENT_DISRUPTING_SHADOWS, urand(25000, 30000));
                }

                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLACK_BLOOD_OF_GORATH);

                instance->SetBossState(DATA_ZONOZZ, IN_PROGRESS);

                if (_soloEncounter)
                    return;

                std::list<Creature*> trashmobs;
                GetCreatureListWithEntryInGrid(trashmobs, me, NPC_EYE_OF_GORATH_TRASH, 150);
                GetCreatureListWithEntryInGrid(trashmobs, me, NPC_FLAIL_OF_GORATH_TRASH, 150);
                GetCreatureListWithEntryInGrid(trashmobs, me, NPC_CLAW_OF_GORATH_TRASH, 150);
                for (std::list<Creature*>::const_iterator itr = trashmobs.begin(); itr != trashmobs.end(); ++itr)
                    if (Creature* trash = *itr)
                        if (trash->IsAlive())
                            trash->SetInCombatWithZone();
            }

            void JustDied(Unit* /*killer*/) override
            {
                ClearSoloPhase();
                _JustDied();

                Talk(SAY_DEATH);
                DoCastAOE(SPELL_ZONOZZ_WHISPER_DEATH, true);

                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLACK_BLOOD_OF_GORATH);
            }

            void JustSummoned(Creature* summon) override
            {
                if (summon->GetEntry() == WORLD_TRIGGER && _soloPhase == SoloPhase::AimingFrontal)
                {
                    // Track the marker for cleanup without pulling it into the fight.
                    summons.Summon(summon);
                    summon->SetReactState(REACT_PASSIVE);
                    summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                    summon->SetDisplayId(CreatureModel::DefaultInvisibleModel.CreatureDisplayID);
                    summon->AddAura(SPELL_SOLO_FRONTAL_MARKER, summon);
                    return;
                }

                BossAI::JustSummoned(summon);

                switch (summon->GetEntry())
                {
                    case NPC_VOID_OF_THE_UNMAKING_1:
                        if (!_soloEncounter)
                        {
                            summon->SetOrientation(me->GetOrientation());
                            DoCast(summon, SPELL_VOID_OF_THE_UNMAKING_DUMMY_1);
                        }
                        break;
                    case NPC_EYE_OF_GORATH:
                        if (_soloEncounter)
                            break;
                        if (!IsHeroic())
                            summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                        // no break
                    case NPC_CLAW_OF_GORATH:
                    case NPC_FLAIL_OF_GORATH:
                        if (IsHeroic())
                            DoCastAOE(SPELL_BLACK_BLOOD_OF_GORATH, true);
                        break;
                    default:
                        break;                            
                }
            }

            void SummonedCreatureDies(Creature* summon, Unit* killer) override
            {
                BossAI::SummonedCreatureDies(summon, killer);

                if (_soloPhase == SoloPhase::Channeling && summon->GetGUID() == _soloEyeGuid)
                {
                    StartSoloStun();
                    return;
                }

                switch (summon->GetEntry())
                {
                    case NPC_VOID_OF_THE_UNMAKING_1:
                    case NPC_EYE_OF_GORATH:
                    case NPC_CLAW_OF_GORATH:
                    case NPC_FLAIL_OF_GORATH:
                        instance->DoRemoveAuraFromStackOnPlayers(SPELL_BLACK_BLOOD_OF_GORATH);
                        break;
                    default:
                        break;                            
                }
            }

            void SummonedCreatureDespawn(Creature* summon) override
            {
                BossAI::SummonedCreatureDespawn(summon);
                if (_soloPhase == SoloPhase::Channeling && summon->GetGUID() == _soloEyeGuid)
                {
                    _soloEyeGuid = ObjectGuid::Empty;
                    events.RescheduleEvent(EVENT_SOLO_SPAWN_ORB, 3000);
                }
            }

            void SetData(uint32 type, uint32 data) override
            {
                if (type == DATA_SOLO_VOID_MISSED || type == DATA_SOLO_VOID_CAUGHT)
                {
                    if (_soloPhase == SoloPhase::Channeling && !_soloEyeGuid)
                    {
                        if (type == DATA_SOLO_VOID_CAUGHT)
                        {
                            if (Creature* eye = me->SummonCreature(NPC_EYE_OF_GORATH, tentaclePos[12],
                                TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3000ms))
                            {
                                _soloEyeGuid = eye->GetGUID();
                                events.CancelEvent(EVENT_SOLO_SPAWN_ORB);
                                DoZoneInCombat(eye, 150.0f);
                                me->TextEmote("Destroy the Eye of Go'rath to stop the ritual!", nullptr, true);
                                return;
                            }
                        }
                        events.RescheduleEvent(EVENT_SOLO_SPAWN_ORB, 3000);
                    }
                    return;
                }

                if (type == DATA_ACHIEVE)
                    me->GetMap()->SetWorldState(WORLDSTATE_PING_PONG_CHAMPION, 1);
                else if (type == DATA_VOID)
                {   
                    me->CastCustomSpell(SPELL_VOID_DIFFUSION_DEBUFF, SPELLVALUE_AURA_STACK, data, me, true);
                    me->RemoveAura(SPELL_FOCUSED_ANGER);
                    events.CancelEvent(EVENT_DISRUPTING_SHADOWS);
                    events.CancelEvent(EVENT_PSYCHIC_DRAIN);
                    events.CancelEvent(EVENT_FOCUSED_ANGER);
                    events.CancelEvent(EVENT_VOID_OF_THE_UNMAKING);
                    events.ScheduleEvent(EVENT_TANTRUM_1, 1500);
                    phaseCount++;
                }
            }

            uint32 GetData(uint32 type) const override
            {
                if (type == DATA_PHASE_COUNT)
                    return phaseCount;
                if (type == DATA_SOLO_ZONOZZ)
                    return _soloEncounter;

                return 0;
            }

            void KilledUnit(Unit* victim) override
            {
                if (victim && victim->GetTypeId() == TYPEID_PLAYER)
                {
                    Talk(SAY_KILL);
                    DoCastAOE(SPELL_ZONOZZ_WHISPER_KILL, true);
                }
            }

            void MovementInform(uint32 type, uint32 pointId) override
            {
                if (type == POINT_MOTION_TYPE && pointId == POINT_SOLO_CENTER && _soloPhase == SoloPhase::Moving)
                    StartSoloChannel();
            }

            void DamageTaken(Unit* /*attacker*/, uint32& damage) override
            {
                if (_soloPhase == SoloPhase::Channeling || _soloPhase == SoloPhase::Detonating)
                    damage = 0;
            }

            void EnterEvadeMode(EvadeReason why = EVADE_REASON_OTHER) override
            {
                ClearSoloPhase();
                BossAI::EnterEvadeMode(why);
            }

            void UpdateAI(uint32 diff) override
            {
                if (IsSoloHeroic())
                {
                    UpdateSoloHeroic(diff);
                    return;
                }

                if (!UpdateVictim())
                    return;

                if (me->GetDistance(me->GetHomePosition()) > 150.0f)
                {
                    EnterEvadeMode();
                    return;
                }

                events.Update(diff);

                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                if (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_CHECK_DISTANCE:
                            if (me->GetDistance(me->GetHomePosition()) > 150.0f)
                            {
                                events.Reset();
                                EnterEvadeMode();
                                return;
                            }
                            events.ScheduleEvent(EVENT_CHECK_DISTANCE, 5000);
                            break;
                        case EVENT_BERSERK:
                            DoCast(me, SPELL_BERSERK);
                            break;
                        case EVENT_FOCUSED_ANGER:
                            DoCast(me, SPELL_FOCUSED_ANGER);
                            events.ScheduleEvent(EVENT_FOCUSED_ANGER, 6500);
                            break;
                        case EVENT_PSYCHIC_DRAIN:
                            DoCastVictim(SPELL_PSYCHIC_DRAIN);
                            events.ScheduleEvent(EVENT_PSYCHIC_DRAIN, urand(20000, 25000));
                            break;
                        case EVENT_DISRUPTING_SHADOWS:
                            Talk(SAY_SHADOWS);
                            me->CastCustomSpell(SPELL_DISRUPTING_SHADOWS, SPELLVALUE_MAX_TARGETS, RAID_MODE(3, 8, 3, 8), me);
                            events.ScheduleEvent(EVENT_DISRUPTING_SHADOWS, urand(25000, 30000));
                            break;
                        case EVENT_VOID_OF_THE_UNMAKING:
                            summons.DespawnEntry(NPC_VOID_OF_THE_UNMAKING_1);
                            Talk(SAY_VOID);
                            DoCast(me, SPELL_VOID_OF_THE_UNMAKING_SUMMON_1);
                            events.ScheduleEvent(EVENT_VOID_OF_THE_UNMAKING, 90300);
                            break;
                        case EVENT_TANTRUM_1:
                            me->SetReactState(REACT_PASSIVE);
                            me->AttackStop();
                            me->NearTeleportTo(centerPos.GetPositionX(), centerPos.GetPositionY(), centerPos.GetPositionZ(), centerPos.GetOrientation());
                            events.ScheduleEvent(EVENT_TANTRUM_2, 3000);
                            break;
                        case EVENT_TANTRUM_2:
                            Talk(SAY_BLOOD);
                            DoCast(me, SPELL_DARKNESS, true);
                            if (!IsHeroic())
                                DoCast(me, SPELL_BLACK_BLOOD_OF_GORATH_SELF, true);
                            DoCast(me, SPELL_TANTRUM);
                            switch (GetDifficulty())
                            {
                                case RAID_DIFFICULTY_10MAN_NORMAL:
                                    SpawnRandomTentacles(4, 0, 0);
                                    break;                                    
                                case RAID_DIFFICULTY_25MAN_NORMAL:
                                    SpawnRandomTentacles(8, 0, 0);
                                    break;
                                case RAID_DIFFICULTY_10MAN_HEROIC:
                                    SpawnRandomTentacles(4, 2, 1);
                                    break;
                                case RAID_DIFFICULTY_25MAN_HEROIC:
                                    SpawnRandomTentacles(8, 4, 2);
                                    break;
                                default:
                                    break;
                            }
                            events.ScheduleEvent(EVENT_END_TANTRUM_1, 11000);
                            events.ScheduleEvent(EVENT_END_TANTRUM_2, 30000);
                            break;
                        case EVENT_END_TANTRUM_1:
                            me->SetReactState(REACT_AGGRESSIVE);
                            AttackStart(me->GetVictim());
                            break;
                        case EVENT_END_TANTRUM_2:
                            if (!IsHeroic())
                                summons.DespawnEntry(NPC_EYE_OF_GORATH);
                            me->RemoveAura(SPELL_VOID_OF_THE_UNMAKING_PREVENT);
                            events.ScheduleEvent(EVENT_VOID_OF_THE_UNMAKING, urand(13000, 14000));
                            events.ScheduleEvent(EVENT_FOCUSED_ANGER, 6000);
                            events.ScheduleEvent(EVENT_DISRUPTING_SHADOWS, 6000);
                            events.ScheduleEvent(EVENT_PSYCHIC_DRAIN, 21000);
                            break;
                        default:
                            break;
                    }
                }

                DoMeleeAttackIfReady();
            }

        private:
            enum class SoloPhase { Combat, AimingFrontal, RecoveringFrontal, Moving, Channeling, Stunned, Detonating };

            bool bIntro;
            uint32 phaseCount;
            bool _soloEncounter = false;
            SoloPhase _soloPhase = SoloPhase::Combat;
            ObjectGuid _soloEyeGuid;
            Position _soloFrontalOrigin;

            bool IsSoloHeroic() const
            {
                return _soloEncounter && IsHeroic();
            }

            void StartSoloCombat()
            {
                _soloPhase = SoloPhase::Combat;
                me->SetReactState(REACT_AGGRESSIVE);
                events.ScheduleEvent(EVENT_SOLO_MOVE_TO_CENTER,
                    GetSoloZonozzSetting(me, SPELL_TANTRUM, SoloCombatDuration, 60000));
                events.ScheduleEvent(EVENT_FOCUSED_ANGER, 10500);
                events.ScheduleEvent(EVENT_SOLO_FRONTAL, 12000);
            }

            void MoveToSoloCenter()
            {
                ClearSoloFrontal();
                _soloPhase = SoloPhase::Moving;
                events.CancelEvent(EVENT_FOCUSED_ANGER);
                me->SetReactState(REACT_PASSIVE);
                me->AttackStop();
                me->SetWalk(false);
                me->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
                if (me->GetExactDist2d(&centerPos) <= 1.0f)
                    StartSoloChannel();
                else
                {
                    me->GetMotionMaster()->MovePoint(POINT_SOLO_CENTER, centerPos, false);
                    events.ScheduleEvent(EVENT_SOLO_CHECK_MOVEMENT, 12000);
                }
            }

            void StartSoloFrontal()
            {
                // Leave enough time to finish the breath before moving to the ritual.
                if (events.GetNextEventTime(EVENT_SOLO_MOVE_TO_CENTER) <= events.GetTimer() + SoloFrontalWindup + SoloFrontalRecovery)
                    return;

                Unit* victim = me->GetVictim();
                if (!victim)
                {
                    events.ScheduleEvent(EVENT_SOLO_FRONTAL, 1000);
                    return;
                }

                _soloPhase = SoloPhase::AimingFrontal;
                me->SetReactState(REACT_PASSIVE);
                me->AttackStop();
                me->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
                me->StopMoving();
                _soloFrontalOrigin = me->GetPosition();
                _soloFrontalOrigin.SetOrientation(_soloFrontalOrigin.GetAngle(victim));
                me->SetFacingTo(_soloFrontalOrigin.GetOrientation());
                me->AddUnitState(UNIT_STATE_CANNOT_TURN);
                ShowSoloFrontalMarkers();
                me->TextEmote("Shadow Blast! Get behind Zon'ozz!", nullptr, true);
                events.ScheduleEvent(EVENT_SOLO_FRONTAL_IMPACT, SoloFrontalWindup);
            }

            void ShowSoloFrontalMarkers()
            {
                for (uint32 step = 1; step <= SoloFrontalEdgeMarkers; ++step)
                {
                    float const distance = SoloFrontalRange * float(step) / SoloFrontalEdgeMarkers;
                    PlaceSoloFrontalMarker(distance, -SoloFrontalArc / 2.0f);
                    PlaceSoloFrontalMarker(distance, SoloFrontalArc / 2.0f);
                }

                // The two outer corners are already marked by the straight edges.
                for (uint32 step = 1; step < SoloFrontalArcSegments; ++step)
                    PlaceSoloFrontalMarker(SoloFrontalRange, SoloFrontalArc * (float(step) / SoloFrontalArcSegments - 0.5f));
            }

            void PlaceSoloFrontalMarker(float distance, float offset)
            {
                float const angle = _soloFrontalOrigin.GetOrientation() + offset;
                float const x = _soloFrontalOrigin.GetPositionX() + distance * std::cos(angle);
                float const y = _soloFrontalOrigin.GetPositionY() + distance * std::sin(angle);
                float z = _soloFrontalOrigin.GetPositionZ();
                me->UpdateGroundPositionZ(x, y, z);
                if (me->IsWithinLOS(x, y, z + 1.0f))
                    me->SummonCreature(WORLD_TRIGGER, Position{x, y, z, angle}, TEMPSUMMON_TIMED_DESPAWN,
                        Milliseconds(SoloFrontalWindup + 500));
            }

            void FinishSoloFrontal()
            {
                summons.DespawnEntry(WORLD_TRIGGER);
                _soloPhase = SoloPhase::RecoveringFrontal;
                DoCast(me, SPELL_SOLO_FRONTAL_VISUAL, true);
                if (SpellInfo const* strike = sSpellMgr->GetSpellInfo(SPELL_SOLO_FRONTAL_DAMAGE, GetDifficulty()))
                {
                    for (auto const& reference : me->GetMap()->GetPlayers())
                    {
                        Player* player = reference.GetSource();
                        if (!player || !player->IsAlive() || player->IsGameMaster() ||
                            _soloFrontalOrigin.GetExactDist2d(player) > SoloFrontalRange ||
                            !_soloFrontalOrigin.HasInArc(SoloFrontalArc, player) || !me->IsWithinLOSInMap(player))
                            continue;

                        if (player->IsImmunedToDamage(strike))
                        {
                            me->SendSpellMiss(player, strike->Id, SPELL_MISS_IMMUNE);
                            continue;
                        }

                        SpellNonMeleeDamage hit(me, player, strike->Id, strike->GetSchoolMask());
                        hit.damage = std::max(SoloFrontalMinDamage, player->GetMaxHealth());
                        hit.HitInfo = SPELL_HIT_TYPE_UNK1 | SPELL_HIT_TYPE_UNK3 | SPELL_HIT_TYPE_UNK6;
                        me->SendSpellNonMeleeDamageLog(&hit);
                        me->DealSpellDamage(&hit, true);
                    }
                }

                events.ScheduleEvent(EVENT_SOLO_FRONTAL_RECOVER, SoloFrontalRecovery);
                events.ScheduleEvent(EVENT_SOLO_FRONTAL, urand(15500, 19500));
            }

            void RecoverFromSoloFrontal()
            {
                me->ClearUnitState(UNIT_STATE_CANNOT_TURN);
                _soloPhase = SoloPhase::Combat;
                me->SetReactState(REACT_AGGRESSIVE);
                if (Unit* victim = me->SelectVictim())
                    AttackStart(victim);
            }

            void ClearSoloFrontal()
            {
                events.CancelEvent(EVENT_SOLO_FRONTAL);
                events.CancelEvent(EVENT_SOLO_FRONTAL_IMPACT);
                events.CancelEvent(EVENT_SOLO_FRONTAL_RECOVER);
                if (_soloPhase == SoloPhase::AimingFrontal)
                    summons.DespawnEntry(WORLD_TRIGGER);
                if (_soloPhase == SoloPhase::AimingFrontal || _soloPhase == SoloPhase::RecoveringFrontal)
                    me->ClearUnitState(UNIT_STATE_CANNOT_TURN);
            }

            void StartSoloChannel()
            {
                _soloPhase = SoloPhase::Channeling;
                events.CancelEvent(EVENT_SOLO_CHECK_MOVEMENT);
                me->StopMoving();
                SpellInfo const* ritual = sSpellMgr->GetSpellInfo(SPELL_SOLO_RITUAL_CHANNEL, GetDifficulty());
                int32 const duration = ritual ? ritual->GetDuration() : 0;
                events.ScheduleEvent(EVENT_SOLO_WIPE, duration > 0 ? uint32(duration) : 60000);
                if (ritual && ritual->IsChanneled())
                    DoCast(me, SPELL_SOLO_RITUAL_CHANNEL);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                me->TextEmote("Intercept the Void and destroy the Eye to stop the ritual!", nullptr, true);
                SpawnSoloOrb();
            }

            void SpawnSoloOrb()
            {
                if (_soloPhase != SoloPhase::Channeling || _soloEyeGuid)
                    return;

                for (auto const& reference : me->GetMap()->GetPlayers())
                {
                    Player* player = reference.GetSource();
                    if (!player || !player->IsAlive() || player->IsGameMaster())
                        continue;

                    float const heading = me->GetAngle(player) + (urand(0, 1) ? float(M_PI / 2) : -float(M_PI / 2));
                    Position position = me->GetNearPosition(SoloOrbSpawnDistance, heading - me->GetOrientation());
                    position.SetOrientation(heading);
                    if (!me->SummonCreature(NPC_VOID_OF_THE_UNMAKING_1, position))
                        events.RescheduleEvent(EVENT_SOLO_SPAWN_ORB, 3000);
                    return;
                }
            }

            void StartSoloStun()
            {
                ClearSoloPhase();
                _soloPhase = SoloPhase::Stunned;
                events.CancelEvent(EVENT_SOLO_SPAWN_ORB);
                summons.DespawnEntry(NPC_VOID_OF_THE_UNMAKING_1);
                me->RemoveAurasDueToSpell(SPELL_FOCUSED_ANGER);
                me->SetControlled(true, UNIT_STATE_STUNNED);
                Aura const* vulnerability = me->AddAura(SPELL_SOLO_RITUAL_VULNERABILITY, me);
                int32 const duration = vulnerability ? vulnerability->GetDuration() : 0;
                events.ScheduleEvent(EVENT_SOLO_END_STUN, duration > 0 ? uint32(duration) : 30000);
            }

            void ClearSoloPhase()
            {
                ClearSoloFrontal();
                if (_soloPhase == SoloPhase::Channeling || _soloPhase == SoloPhase::Detonating)
                {
                    events.CancelEvent(EVENT_SOLO_WIPE);
                    events.CancelEvent(EVENT_SOLO_WIPE_IMPACT);
                    StopSoloChannel();
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                }
                else if (_soloPhase == SoloPhase::Stunned)
                {
                    events.CancelEvent(EVENT_SOLO_END_STUN);
                    me->RemoveAurasDueToSpell(SPELL_SOLO_RITUAL_VULNERABILITY);
                    me->SetControlled(false, UNIT_STATE_STUNNED);
                }

                _soloPhase = SoloPhase::Combat;
                _soloEyeGuid = ObjectGuid::Empty;
            }

            void StopSoloChannel()
            {
                me->InterruptNonMeleeSpells(false, SPELL_SOLO_RITUAL_CHANNEL);
                me->RemoveAurasDueToSpell(SPELL_SOLO_RITUAL_CHANNEL);
            }

            void StartSoloDetonation()
            {
                _soloPhase = SoloPhase::Detonating;
                StopSoloChannel();
                events.CancelEvent(EVENT_SOLO_SPAWN_ORB);
                summons.DespawnEntry(NPC_VOID_OF_THE_UNMAKING_1);
                summons.DespawnEntry(NPC_EYE_OF_GORATH);
                DoCast(me, SPELL_SOLO_WIPE_VISUAL, true);
                events.ScheduleEvent(EVENT_SOLO_WIPE_IMPACT, SoloWipeVisualLeadTime);
            }

            void UpdateSoloHeroic(uint32 diff)
            {
                if (_soloPhase != SoloPhase::Detonating &&
                    (instance->IsWipe() || !me->IsInCombat() || me->GetDistance(me->GetHomePosition()) > 150.0f))
                {
                    EnterEvadeMode();
                    return;
                }

                if (_soloPhase == SoloPhase::Combat && !UpdateVictim())
                    return;

                events.Update(diff);
                while (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_FOCUSED_ANGER:
                            DoCast(me, SPELL_FOCUSED_ANGER, true);
                            events.ScheduleEvent(EVENT_FOCUSED_ANGER, 6500);
                            break;
                        case EVENT_SOLO_MOVE_TO_CENTER:
                        case EVENT_SOLO_CHECK_MOVEMENT:
                            MoveToSoloCenter();
                            break;
                        case EVENT_SOLO_SPAWN_ORB:
                            SpawnSoloOrb();
                            break;
                        case EVENT_SOLO_WIPE:
                            StartSoloDetonation();
                            break;
                        case EVENT_SOLO_WIPE_IMPACT:
                            for (auto const& reference : me->GetMap()->GetPlayers())
                                if (Player* player = reference.GetSource(); player && player->IsAlive() && !player->IsGameMaster())
                                    me->Kill(player, false);
                            EnterEvadeMode();
                            return;
                        case EVENT_SOLO_END_STUN:
                            ClearSoloPhase();
                            StartSoloCombat();
                            if (Unit* victim = me->SelectVictim())
                                AttackStart(victim);
                            break;
                        case EVENT_SOLO_FRONTAL:
                            StartSoloFrontal();
                            break;
                        case EVENT_SOLO_FRONTAL_IMPACT:
                            FinishSoloFrontal();
                            break;
                        case EVENT_SOLO_FRONTAL_RECOVER:
                            RecoverFromSoloFrontal();
                            break;
                    }
                }

                if (_soloPhase == SoloPhase::Combat)
                    DoMeleeAttackIfReady();
            }

            void SpawnRandomTentacles(uint32 max_eyes, uint32 max_flails, uint32 max_claws)
            {
                if (max_eyes > 8)
                    max_eyes = 8;
                if (max_flails > 4)
                    max_flails = 4;
                if (max_claws > 2)
                    max_claws = 2;

                for (uint8 i = 0; i < max_eyes; ++i)
                    me->SummonCreature(NPC_EYE_OF_GORATH, tentaclePos[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3000ms);
                
                for (uint8 i = 8; i < (8 + max_flails); ++i)
                    me->SummonCreature(NPC_FLAIL_OF_GORATH, tentaclePos[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3000ms);
                
                for (uint8 i = 12; i < (12 + max_claws); ++i)
                    me->SummonCreature(NPC_CLAW_OF_GORATH, tentaclePos[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3000ms);
            }
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return GetInstanceAI<boss_warlord_zonozzAI>(creature);
        }
};

class npc_warlord_zonozz_void_of_the_unmaking : public CreatureScript
{
    public:
        npc_warlord_zonozz_void_of_the_unmaking() : CreatureScript("npc_warlord_zonozz_void_of_the_unmaking") { }

        struct npc_warlord_zonozz_void_of_the_unmakingAI : public ScriptedAI
        {
            npc_warlord_zonozz_void_of_the_unmakingAI(Creature* creature) : ScriptedAI(creature)
            {
                //me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                me->SetReactState(REACT_PASSIVE);
                me->SetCanFly(true);
                me->SetDisableGravity(true);
                bAura = false;
                bExplode = false;
                SetCombatMovement(false);
            }

            void IsSummonedBy(Unit* summoner) override
            {
                if (Creature* zonozz = summoner ? summoner->ToCreature() : nullptr)
                    _soloOrb = zonozz->AI()->GetData(DATA_SOLO_ZONOZZ) != 0;

                if (_soloOrb)
                {
                    _outboundHeading = me->GetOrientation();
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                    DoCast(me, SPELL_VOID_OF_THE_UNMAKING_VISUAL, true);
                    me->TextEmote("Intercept the Void of the Unmaking before it drifts away!", nullptr, true);
                    _orbTimer = SoloOrbWindup;
                    return;
                }

                me->CastSpell(me, 62371, true); // Handy aura for total immunity and hidden clientside
                //me->SetSpeed(MOVE_RUN, 0.428571f, true);
                //me->SetSpeed(MOVE_WALK, 0.428571f, true);
                //me->SetSpeed(MOVE_FLIGHT, 0.428571f, true);
                me->SetSpeed(MOVE_RUN, 0.6f, true);
                me->SetSpeed(MOVE_WALK, 0.6f, true);
                me->SetSpeed(MOVE_FLIGHT, 0.6f, true);
                events.ScheduleEvent(EVENT_CHECK_DISTANCE, 5000);
                events.ScheduleEvent(EVENT_CONTINUE, 5000);
            }
 
            void DamageTaken(Unit* /*attacker*/, uint32& damage) override
            {
                damage = 0;
            }

            SpellMissInfo SpellHitResult(Unit* attacker, SpellInfo const* /*spell*/, Spell const* /*spellInstance*/) override
            {
                return attacker != me && attacker->GetEntry() != NPC_ZONOZZ ? SPELL_MISS_IMMUNE : SPELL_MISS_NONE;
            }

            void UpdateAI(uint32 diff) override
            {
                if (bExplode)
                    return;

                if (_soloOrb)
                {
                    UpdateSoloOrb(diff);
                    return;
                }

                if (!UpdateVictim())
                    return;

                if (centerPos.GetExactDist2d(me->GetPositionX(), me->GetPositionY()) > 95.0f)
                {
                    bExplode = true;
                    events.Reset();
                    me->StopMoving();
                    DoCastAOE(SPELL_BLACK_BLOOD_ERUPTION);
                    me->DespawnOrUnsummon(5000);
                    return;
                }

                events.Update(diff);

                if (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_CONTINUE:
                        {
                            DoCast(me, SPELL_VOID_OF_THE_UNMAKING_VISUAL, true);
                            bAura = true;
                            _MovePosition(200.0f, me->GetOrientation());
                            //me->GetMotionMaster()->MovePoint(POINT_VOID, pos);
                            break;
                        }
                        case EVENT_CHECK_DISTANCE:
                        {
                            if (!bAura)
                            {
                                events.ScheduleEvent(EVENT_CHECK_DISTANCE, 500);
                                break;
                            }

                            if (Player* player = me->FindNearestPlayer(5.0f))
                            {
                                if (Aura const* aur = me->GetAura(SPELL_VOID_DIFFUSION_BUFF))
                                {
                                    if (aur->GetStackAmount() >= 9)
                                        if (InstanceScript* instance = me->GetInstanceScript())
                                            if (Creature* pZonozz = ObjectAccessor::GetCreature(*me, instance->GetGuidData(DATA_ZONOZZ)))
                                                pZonozz->AI()->SetData(DATA_ACHIEVE, 1);
                                }
                                
                                me->RemoveAura(SPELL_VOID_OF_THE_UNMAKING_VISUAL);
                                bAura = false;
                                DoCastAOE(SPELL_VOID_DIFFUSION_DMG);
                                me->StopMoving();
                                float ang = me->GetAngle(player->GetPositionX(), player->GetPositionY());

                                if (me->NormalizeOrientation(me->GetOrientation() - ang) < (M_PI / 4.0f))
                                    ang = me->GetOrientation();

                                _MovePosition(200.0f, ang + M_PI);
                                
                                //me->GetMotionMaster()->MovePoint(POINT_VOID, pos);
                                events.ScheduleEvent(EVENT_UPDATE_AURA, 4000);
                                events.ScheduleEvent(EVENT_CHECK_DISTANCE, 4000);
                            }
                            else if (Creature* pZonozz = me->FindNearestCreature(NPC_ZONOZZ, 5.0f))
                            {
                                uint8 stacks = 1;
                                if (Aura const* aur = me->GetAura(SPELL_VOID_DIFFUSION_BUFF))
                                    stacks = aur->GetStackAmount();

                                pZonozz->AI()->SetData(DATA_VOID, stacks);
                                events.Reset();
                                me->StopMoving();
                                me->DespawnOrUnsummon(2000);
                            }
                            else
                                events.ScheduleEvent(EVENT_CHECK_DISTANCE, 200);
                            break;
                        }
                        case EVENT_UPDATE_AURA:
                            DoCast(me, SPELL_VOID_OF_THE_UNMAKING_VISUAL, true);
                            bAura = true;
                            break;
                        default:
                            break;
                    }
                }
            }

        private:
            enum class OrbPhase { Waiting, Outbound, Detonating };

            void UpdateSoloOrb(uint32 diff)
            {
                TempSummon const* orb = me->ToTempSummon();
                Creature* zonozz = orb ? orb->GetSummonerCreatureBase() : nullptr;
                if (!zonozz || !zonozz->IsAlive() || !zonozz->IsInCombat())
                {
                    bExplode = true;
                    me->DespawnOrUnsummon();
                    return;
                }

                _orbTimer = diff >= _orbTimer ? 0 : _orbTimer - diff;
                switch (_orbPhase)
                {
                    case OrbPhase::Waiting:
                        if (!_orbTimer)
                        {
                            _MovePosition(30.0f, _outboundHeading, 4.0f);
                            _orbPhase = OrbPhase::Outbound;
                            _orbTimer = 7500;
                        }
                        break;
                    case OrbPhase::Outbound:
                        if (Player* player = me->FindNearestPlayer(SoloOrbContactRadius);
                            player && me->GetExactDist2d(player) <= SoloOrbContactRadius)
                        {
                            bExplode = true;
                            CastSoloZonozzDamage(me, player, SPELL_VOID_DIFFUSION_DMG, SoloOrbContactPct, true);
                            zonozz->AI()->SetData(DATA_SOLO_VOID_CAUGHT, 0);
                            me->DespawnOrUnsummon();
                            break;
                        }
                        if (!_orbTimer)
                            WarnOfSoloDetonation();
                        break;
                    case OrbPhase::Detonating:
                        if (!_orbTimer)
                        {
                            bExplode = true;
                            if (Player* player = me->FindNearestPlayer(10.0f))
                                CastSoloZonozzDamage(me, player, SPELL_VOID_DIFFUSION_DMG, SoloOrbExplosionPct, true);
                            zonozz->AI()->SetData(DATA_SOLO_VOID_MISSED, 0);
                            me->DespawnOrUnsummon(200);
                        }
                        break;
                }
            }

            void WarnOfSoloDetonation()
            {
                me->StopMoving();
                me->SetObjectScale(me->GetObjectScale() * 1.6f);
                me->TextEmote("The Void of the Unmaking is about to erupt!", nullptr, true);
                _orbPhase = OrbPhase::Detonating;
                _orbTimer = 2500;
            }

            EventMap events;
            bool bAura;
            bool bExplode;
            bool _soloOrb = false;
            OrbPhase _orbPhase = OrbPhase::Waiting;
            uint32 _orbTimer = 0;
            float _outboundHeading = 0.0f;

            void _MovePosition(float dist, float angle, float velocity = 0.0f)
            {
                angle = me->NormalizeOrientation(angle);

                float cur_dist = 5.0f;
                Movement::MoveSplineInit init(me);
                bool bPassed = false;

                while (!bPassed)
                {
                    float x = me->GetPositionX() + (cur_dist * std::cos(angle));
                    float y = me->GetPositionY() + (cur_dist * std::sin(angle));
                    float z = me->GetPositionZ();
                    float center_dist = centerPos.GetExactDist2d(x, y);
                    if (center_dist > 100.0f || cur_dist > dist)
                        bPassed = true;
                    else
                    {
                        G3D::Vector3 point;
                        point.x = x;
                        point.y = y;
                        if (center_dist > 40.0f)
                            z = -225.0f + ((center_dist - 40.0f) * 0.1333f);
                        else
                            z = -225.0f;

                        point.z =  z;
                        init.Path().push_back(point);
                        cur_dist += 5.0f;
                    }
                }

                if (!init.Path().empty())
                {
                    init.SetWalk(false);
                    if (velocity > 0.0f)
                        init.SetVelocity(velocity);
                    init.Launch();
                }
            }
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return GetInstanceAI<npc_warlord_zonozz_void_of_the_unmakingAI>(creature);
        }
};

class npc_warlord_zonozz_tentacle : public CreatureScript
{
    public:
        npc_warlord_zonozz_tentacle() : CreatureScript("npc_warlord_zonozz_tentacle") { }

        struct npc_warlord_zonozz_tentacleAI : public ScriptedAI
        {
            npc_warlord_zonozz_tentacleAI(Creature* creature) : ScriptedAI(creature)
            {
                me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
                me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
                SetCombatMovement(false);
            }

            void Reset() override
            {
                events.Reset();
            }

            void JustEngagedWith(Unit* /*who*/) override
            {
                switch (me->GetEntry())
                {
                    case NPC_FLAIL_OF_GORATH:
                        events.ScheduleEvent(EVENT_SLUDGE_SPEW, urand(10000, 15000));
                        events.ScheduleEvent(EVENT_WILD_FLAIL, 15000);
                        break;
                    case NPC_CLAW_OF_GORATH:
                        events.ScheduleEvent(EVENT_OOZE_SPIT, 8000);
                        break;
                    case NPC_EYE_OF_GORATH:
                        events.ScheduleEvent(EVENT_SHADOW_GAZE, urand(3000, 15000));
                        break;
                    default:
                        break;
                }
            }

            void UpdateAI(uint32 diff) override
            {
                if (!UpdateVictim())
                    return;

                events.Update(diff);

                if (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_SLUDGE_SPEW:
                            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                                DoCast(target, SPELL_SLUDGE_SPEW);
                            events.ScheduleEvent(EVENT_SLUDGE_SPEW, urand(12000, 20000));
                            break;
                        case EVENT_WILD_FLAIL:
                            DoCastAOE(SPELL_WILD_FLAIL);
                            events.ScheduleEvent(EVENT_WILD_FLAIL, urand(7000, 10000));
                            break;
                        case EVENT_OOZE_SPIT:
                            if (!me->IsWithinMeleeRange(me->GetVictim()))
                                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                                    DoCast(target, SPELL_OOZE_SPIT);
                            events.ScheduleEvent(EVENT_OOZE_SPIT, 6000);
                            break;
                        case EVENT_SHADOW_GAZE:
                            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true, -int32(SPELL_SHADOW_GAZE)))
                            {
                                TempSummon const* tentacle = me->ToTempSummon();
                                Creature* zonozz = tentacle ? tentacle->GetSummonerCreatureBase() : nullptr;
                                if (zonozz && zonozz->AI()->GetData(DATA_SOLO_ZONOZZ))
                                    CastSoloZonozzDamage(me, target, SPELL_SHADOW_GAZE, SoloShadowGazePct, false);
                                else
                                    DoCast(target, SPELL_SHADOW_GAZE);
                            }
                            events.ScheduleEvent(EVENT_SHADOW_GAZE, urand(8000, 15000));
                            break;
                        default:
                            break;
                    }
                }

                if (me->GetEntry() != NPC_EYE_OF_GORATH)
                    DoMeleeAttackIfReady();
            }

        private:
            EventMap events;
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return GetInstanceAI<npc_warlord_zonozz_tentacleAI>(creature);
        }
};

class spell_warlord_zonozz_whisper : public SpellScriptLoader
{
    public:
        spell_warlord_zonozz_whisper() : SpellScriptLoader("spell_warlord_zonozz_whisper") { }

        class spell_warlord_zonozz_whisper_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_warlord_zonozz_whisper_SpellScript);

            void HandleScript(SpellEffIndex /*effIndex*/)
            {
                if (!GetCaster() || !GetHitUnit())
                    return;

                if (!GetCaster()->ToCreature() || !GetHitUnit()->ToPlayer())
                    return;

                uint32 textId = 0;

                switch (GetSpellInfo()->Id)
                {
                    case SPELL_ZONOZZ_WHISPER_AGGRO: textId = SAY_AGGRO_1;  break;
                    case SPELL_ZONOZZ_WHISPER_DEATH: textId = SAY_DEATH_1; break;
                    case SPELL_ZONOZZ_WHISPER_INTRO: textId = SAY_INTRO_1; break;
                    case SPELL_ZONOZZ_WHISPER_KILL: textId = SAY_KILL_1; break;
                    case SPELL_ZONOZZ_WHISPER_BLOOD: textId = SAY_BLOOD_1; break;
                    case SPELL_ZONOZZ_WHISPER_SHADOWS: textId = SAY_SHADOWS_1; break;
                    case SPELL_ZONOZZ_WHISPER_VOID: textId = SAY_VOID_1; break;
                    default: return;
                }

                sCreatureTextMgr->SendChat(GetCaster()->ToCreature(), textId, GetHitUnit(), CHAT_MSG_MONSTER_WHISPER, LANG_ADDON, TEXT_RANGE_AREA);
            }

            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_warlord_zonozz_whisper_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_warlord_zonozz_whisper_SpellScript();
        }
};

class spell_warlord_zonozz_disrupting_shadows : public SpellScriptLoader
{
    public:
        spell_warlord_zonozz_disrupting_shadows() : SpellScriptLoader("spell_warlord_zonozz_disrupting_shadows") { }

        class spell_warlord_zonozz_disrupting_shadows_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_warlord_zonozz_disrupting_shadows_SpellScript);

            void FilterTargets(std::list<WorldObject*>& targets)
            {
                if (!GetCaster())
                    return;

                if (targets.size() <= 1)
                    return;

                if (Creature* pZonozz = GetCaster()->ToCreature())
                    if (Unit* pTank = pZonozz->GetVictim())
                        targets.remove(pTank);

                uint32 max_targets = (GetCaster()->GetMap()->Is25ManRaid() ? 5 : 2);
                Trinity::Containers::RandomResizeList(targets, max_targets);
            }

            void Register() override
            {
                OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warlord_zonozz_disrupting_shadows_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_warlord_zonozz_disrupting_shadows_SpellScript();
        }
};

void AddSC_boss_warlord_zonozz()
{
    new boss_warlord_zonozz();
    new npc_warlord_zonozz_void_of_the_unmaking();
    new npc_warlord_zonozz_tentacle();
    new spell_warlord_zonozz_whisper();
    new spell_warlord_zonozz_disrupting_shadows();
}
