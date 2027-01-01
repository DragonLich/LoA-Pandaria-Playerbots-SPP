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

#include "DBCStores.h"
#include "GridObject.h"
#include "Log.h"
#include "MapReference.h"
#include "MovementTypedefs.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "siege_of_orgrimmar.h"
#include "Vehicle.h"
#include "WorldSession.h"

#include <array>
#include <optional>
#include <set>

enum Spells
{
    /*Main Phase*/
    SPELL_SCATTER_LASER_SELECTOR     = 144458,
    SPELL_SCATTER_LASER_EFF          = 144459,
    SPELL_LASER_STRIKE               = 144456,
    SPELL_SCATTER_LASER_PRECAST      = 144460,
    SPELL_MORTAR_BLAST_EFF           = 144316,
    SPELL_MORTAR_BLAST               = 146027,
    SPELL_MORTAR_BLAST_SELECTOR      = 144315,
    SPELL_MORTAR_BLAST_PRECAST       = 145407,
    SPELL_FLAME_VENTS                = 144464,
    SPELL_IGNITE_ARMOR               = 144467,
    SPELL_CRAWLER_MINE_SELECTOR      = 144673,
    SPELL_CRAWLER_MINE_SUMM          = 144705,
    SPELL_DETONATION_SEQ             = 144718,
    SPELL_CRAWLER_MINE_BLAST         = 144766,
    SPELL_GROUND_POUND               = 144776,
    SPELL_ENGULFED_EXPLOSION         = 144791,
    SPELL_BORER_DRILL                = 144209,
    SPELL_BORER_DRILL_EFF            = 144218,
    SPELL_BORER_DRILL_AT             = 144220,
    SPELL_BORER_DRILL_MAIN_AT        = 144221, // areatrigger that triggering 144220 AT
    SPELL_BORER_DRILL_UNK            = 144296,
    SPELL_BORER_DRILL_ANN            = 144296,
                                     
    /*Siege Phase*/
    SPELL_DEMOLISHER_CANNONS_EFF     = 144154,
    SPELL_DEMOLISHER_CANNONS         = 144153,
    SPELL_DEMOLISHER_CANNON_SELECTOR = 144198,
    SPELL_DEMOLISHER_CANNON_PROC     = 144199,
    SPELL_SIESMIC_ACTIVITY           = 144483,
    SPELL_SIESMIC_ACTIVITY_EFF       = 144484,
    SPELL_SHOCK_PULSE                = 144485,
    SPELL_EXPLOSIVE_TAR_EFF          = 144498,
    SPELL_EXPLOSIVE_TAR_PROC         = 144492,
    SPELL_EXPLOSIVE_TAR_MISSLE       = 144496,
    SPELL_EXPLOSIVE_TAR_SUMM         = 144497,
    SPELL_EXPLOSIVE_TAR_AT           = 144525,
    SPELL_EXPLOSIVE_TAR_VISUAL       = 146191,
    SPELL_TAR_EXPLOSION              = 144919,
    SPELL_SIEGE_CUTTER_LASER_EFF     = 144918,
    SPELL_SIEGE_CUTTER_LASER_FIXATE  = 146325,
    SPELL_SIEGE_CUTTER_LASER_AT      = 144576,
    SPELL_SIEGE_CUTTER_LASER         = 144573,
    SPELL_SIEGE_CUTTER_LASER_PRECAST = 145190,
                                     
    // Misc                          
    SPELL_MELEE                      = 149356,
    SPELL_BERSERK                    = 26662,
    SPELL_ZERO_POWER                 = 72242,
    SPELL_FREEZE_ANIM                = 16245, // for sawblade at encounter done
    SPELL_SUPERHEATED_CRAWLER_MINE   = 146342,

    // Heroic
    SPELL_RICOCHET_EFF               = 144327,
    SPELL_RICOCHET_AT                = 144375,
    SPELL_RICOCHET_APPEAR_AT         = 144356,
    SPELL_RICOCHET_TRANSFORM         = 149501, // seems like this don`t need... it scale us
    SPELL_RICOCHET_REMOVE            = 149502,
    SPELL_MORTAR_BARRAGE             = 144555,
    SPELL_MORTAR_BARRAGE_PERIODIC    = 144554,
    SPELL_MORTAR_BARRAGE_MISSLE      = 144553,
    SPELL_MORTAR_BARRAGE_EFF         = 144556,
};

enum Events
{
    EVENT_SCATTER_LASTER = 1,
    EVENT_MORTAR_STRIKE,
    EVENT_FLAME_VENTS,
    EVENT_CRAWLER_MINE,
    EVENT_BOREL_DRILL,
    EVENT_BERSERK,
    EVENT_GAIN_POWER,
    EVENT_DISCHARGE_POWER,
    EVENT_SIEGE_MODE,
    EVENT_SHOCK_PULSE,
    EVENT_EXPLOSION_TAR,
    EVENT_CUTTER_LASER,
    EVENT_DEMOLISHER_CANNONS,
    EVENT_CUTTER_LASER_INIT,
    EVENT_ASSSAULT_MODE,
    EVENT_LAUNCH_SAWBLADE,
    EVENT_MORTAR_BARRAGE,
};

enum Yells
{
    TALK_SIEGE_MODE_ANN,
    TALK_ASSAULT_MODE_ANN,
};

std::map<uint32, uint32> invSiegeWeaponsType =
{
    { NPC_IJ_TOP_CANNON, 0 },
    { NPC_IJ_SAWBLADE,   1 },
    { NPC_IJ_CANNON_2,   2 },
    { NPC_IJ_CANNON_1,   3 },
    { NPC_IJ_TAIL_GUN,   4 },
};

namespace
{
    constexpr uint32 VolatileMineEntry = 900714;
    constexpr uint32 CarryingMineSpell = 200715;
    constexpr uint32 VolatileMineDisplay = 65131;
    constexpr uint32 HiddenMineDisplay = 11686;
    constexpr float GroundMineScale = 1.0f / 3.0f;
    constexpr float GroundMineRadius = 1.0f;
    constexpr uint32 FrontalMarkerEntry = 900715;
    constexpr uint32 FrontalPanelDisplay = 65140;
    constexpr uint32 LineMarkerEntry = 900716;
    constexpr uint32 LineMarkerDisplay = 65146;
    constexpr uint32 TrackingWaveDisplay = 65147;
    constexpr uint32 SiegeMineGroundVisualKit = 45108;
    constexpr uint32 MortarGroundVisualKit = 45113;
    constexpr uint32 DropMineSpell = 200714;
    constexpr uint32 PickUpMineSpell = 200716;
    constexpr uint16 MineActionBar = 6000;
    constexpr uint16 PickUpMineActionBar = 6001;
    constexpr float MinePickupRange = 4.0f;
    constexpr uint32 MineActionRefreshTime = 150;
    constexpr auto MineActionCooldown = Seconds(1);
    constexpr uint32 TrackingRocketVisualSpell = 147030;
    constexpr uint32 TrackingRocketDamageSpell = 147031;
    constexpr uint32 LineDamage = 150000;
    constexpr uint32 MineDamage = 10000000;
    constexpr uint32 MortarDamage = 210000;
    constexpr uint32 FrontDamage = 240000;
    constexpr uint32 SiegeMineDamage = 130000;
    constexpr float ArenaRadius = 85.0f;
    constexpr float ArenaFloorRadius = ArenaRadius - 2.0f;
    constexpr float MortarRadius = 10.0f;
    constexpr float MortarDamageRadius = MortarRadius - 1.0f;
    constexpr float SiegeMineVisualRadius = 5.0f;
    constexpr float SiegeMineRadius = 4.5f;
    constexpr float LineHalfWidth = 2.5f;
    constexpr float LineSegmentLength = 8.0f;
    constexpr float HiddenLinePanelScale = 0.001f;
    constexpr uint32 LineSegmentsPerRay = 3;
    constexpr float LineRange = LineSegmentLength * LineSegmentsPerRay;
    constexpr float WaveHalfLength = 2.0f;
    constexpr float WaveDistancePerUpdate = 2.0f;
    constexpr float ShockPulseHorizontalSpeed = 34.0f;
    constexpr float ShockPulseVerticalSpeed = 8.0f;
    constexpr float MineClearance = 2.0f;
    constexpr float FrontalRange = 24.0f;
    constexpr float HalfPi = 1.57079633f;
    constexpr std::array<float, 3> TrackingAngles = {0.0f, 4.0f * HalfPi / 3.0f, 8.0f * HalfPi / 3.0f};
    constexpr float FrontalHalfAngle = HalfPi / 3.0f;
    constexpr float FrontalSlope = 0.57735027f; // tan(FrontalHalfAngle)
    constexpr uint32 AssaultTime = 82000;
    constexpr uint32 SiegeTime = 40000;
    constexpr uint32 LineWarningTime = 4000;
    constexpr uint32 RocketFlightTime = 750;
    constexpr uint32 LineFollowInterval = 50;
    constexpr float LineUpdateDistance = 0.10f;
    constexpr uint32 WaveUpdateInterval = 50;
    constexpr uint32 LineMarkerLifetime = LineWarningTime + 1500;
    constexpr uint32 LineChaseTime = LineWarningTime + 2500;
    constexpr uint32 FrontalWarningTime = 3400;
    constexpr uint32 MortarFlightTime = 4400;
    constexpr uint32 MortarStaggerTime = 220;
    constexpr uint32 MortarShotsPerVolley = 12;
    constexpr uint32 OverlapMortarMissileCount = 3;
    constexpr uint32 SiegeMineWarningTime = 4200;
    constexpr uint32 AssaultTasks = 1;
    constexpr uint32 SiegeTasks = 2;

    enum JuggernautEvents
    {
        EVENT_IGNITION_FRONT = 1,
        EVENT_IGNITION_MORTAR,
        EVENT_VOLATILE_MINE,
        EVENT_TRACKING_SALVO,
        EVENT_TRACKING_MORTAR_OVERLAP,
        EVENT_START_SIEGE,
        EVENT_SIEGE_SHOCK,
        EVENT_SIEGE_CHASE,
        EVENT_SIEGE_MINES,
        EVENT_END_SIEGE,
    };

    bool InBlast(Position const& position, Position const& center, float radius)
    {
        return position.GetExactDist2d(&center) <= radius &&
            std::abs(position.GetPositionZ() - center.GetPositionZ()) <= 4.0f;
    }

    float DistanceToMineRoute(Position const& position, Position const& park, Position const& escape)
    {
        float const dx = escape.GetPositionX() - park.GetPositionX();
        float const dy = escape.GetPositionY() - park.GetPositionY();
        float const x = position.GetPositionX() - park.GetPositionX();
        float const y = position.GetPositionY() - park.GetPositionY();
        float const lengthSquared = dx * dx + dy * dy;
        if (lengthSquared == 0.0f)
            return std::hypot(x, y);

        float const along = std::clamp((x * dx + y * dy) / lengthSquared, 0.0f, 1.0f);
        return std::hypot(x - along * dx, y - along * dy);
    }

    bool InFrontal(Position const& origin, float angle, Position const& position, float padding = 0.0f)
    {
        float const dx = position.GetPositionX() - origin.GetPositionX();
        float const dy = position.GetPositionY() - origin.GetPositionY();
        float const forward = dx * std::cos(angle) + dy * std::sin(angle);
        float const sideways = dy * std::cos(angle) - dx * std::sin(angle);
        return std::abs(position.GetPositionZ() - origin.GetPositionZ()) <= 5.0f &&
            forward >= -padding && std::hypot(dx, dy) <= FrontalRange + padding &&
            std::abs(sideways) <= std::max(0.0f, forward) * FrontalSlope + padding;
    }

    bool InTrackingLine(Position const& origin, float angle, Position const& position, float length, float padding = 0.0f)
    {
        float const dx = position.GetPositionX() - origin.GetPositionX();
        float const dy = position.GetPositionY() - origin.GetPositionY();
        float const forward = dx * std::cos(angle) + dy * std::sin(angle);
        float const sideways = dy * std::cos(angle) - dx * std::sin(angle);
        return forward >= -padding && forward <= length + padding &&
            std::abs(sideways) <= LineHalfWidth + padding &&
            std::abs(position.GetPositionZ() - origin.GetPositionZ()) <= 6.0f;
    }

    Position Offset(Position position, float angle, float distance)
    {
        position.Relocate(position.GetPositionX() + std::cos(angle) * distance,
            position.GetPositionY() + std::sin(angle) * distance, position.GetPositionZ(), angle);
        return position;
    }
}

class boss_iron_juggernaut : public CreatureScript
{
public:
    boss_iron_juggernaut() : CreatureScript("boss_iron_juggernaut") { }

    struct boss_iron_juggernautAI : public BossAI
    {
        boss_iron_juggernautAI(Creature* creature) : BossAI(creature, DATA_IRON_JUGGERNAUT)
        {
            me->setActive(true);
            DoCast(me, SPELL_MELEE);
        }

        void Reset() override
        {
            ClearEncounter();
            _Reset();
            scheduler.Schedule(Seconds(2), [this](TaskContext)
            {
                for (auto const& [entry, seat] : invSiegeWeaponsType)
                    if (Creature* weapon = me->SummonCreature(entry, *me))
                        weapon->EnterVehicle(me, seat);

                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_NON_ATTACKABLE);
            });

            me->SetAnimTier(AnimTier::Ground);
            me->SetReactState(REACT_DEFENSIVE);
            me->SetPowerType(POWER_ENERGY);
            me->SetMaxPower(POWER_ENERGY, 100);
            me->SetPower(POWER_ENERGY, 0);
            SetCombatMovement(true);
            DoCast(me, SPELL_ZERO_POWER, true);
            me->GetMap()->SetWorldState(WORLDSTATE_FIRE_IN_THE_HALL, 0);
        }

        void JustEngagedWith(Unit* /*who*/) override
        {
            if (!_JustEngagedWith())
                return;

            active = true;
            arena = me->GetHomePosition();
            me->SetReactState(REACT_AGGRESSIVE);
            me->RemoveAurasDueToSpell(SPELL_MELEE);

            if (instance)
            {
                instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
                if (Creature* voljin = ObjectAccessor::GetCreature(*me, instance->GetGuidData(NPC_VOLJIN)))
                    voljin->AI()->DoAction(ACTION_IRON_JUGGERNAUT_COMBAT_INIT);
            }

            StartAssault(true);
            mechanics.Schedule(Minutes(IsHeroic() ? 7 : 10) + Seconds(IsHeroic() ? 30 : 0), [this](TaskContext)
            {
                if (!wipeTriggered)
                    DoCast(me, SPELL_BERSERK, true);
            });
        }

        void JustSummoned(Creature* summon) override
        {
            summons.Summon(summon);
        }

        void EnterEvadeMode(EvadeReason why = EVADE_REASON_OTHER) override
        {
            ClearEncounter();
            BossAI::EnterEvadeMode(why);
            if (instance)
            {
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                instance->SetBossState(DATA_IRON_JUGGERNAUT, FAIL);
                instance->DoRemoveBloodLustDebuffSpellOnPlayers();
            }

            summons.DespawnAll();
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED | UNIT_FLAG_NON_ATTACKABLE);
            _DespawnAtEvade();
            me->GetMap()->CreatureRelocation(me, ironJugernaunRelocate.GetPositionX(), ironJugernaunRelocate.GetPositionY(),
                ironJugernaunRelocate.GetPositionZ(), ironJugernaunRelocate.GetOrientation());
        }

        void JustDied(Unit* /*killer*/) override
        {
            ClearEncounter();
            _JustDied();

            if (instance)
            {
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                if (Creature* voljin = ObjectAccessor::GetCreature(*me, instance->GetGuidData(NPC_VOLJIN)))
                    voljin->AI()->DoAction(ACTION_IRON_JUGGERNAUT_DEFEAT);
                instance->SetData(DATA_IRON_JUGGERNAUT_PAST_EVENT, DONE);
            }
        }

        bool PickUpMine(Creature& mine, Player& player)
        {
            if (!CanPickUpMine(mine, player))
                return false;

            if (!IsMineActionConfigured(MineActionBar, DropMineSpell))
            {
                player.GetSession()->SendNotification("Drop Mine is unavailable. Check the server spell DBC files.");
                return false;
            }

            pendingMinePickup.Clear();
            ClearMinePickupActions();
            carrier = player.GetGUID();
            previousActionBar = player.GetUInt16Value(PLAYER_FIELD_BYTES2, 1);
            player.AddTemporarySpell(DropMineSpell);
            player.SetUInt16Value(PLAYER_FIELD_BYTES2, 1, MineActionBar);
            player.AddCustomCooldown(DropMineSpell, MineActionCooldown);
            if (sSpellMgr->GetSpellInfo(PickUpMineSpell))
                player.AddCustomCooldown(PickUpMineSpell, MineActionCooldown);
            player.AddAura(CarryingMineSpell, &player);
            mine.RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            mine.SetDisplayId(HiddenMineDisplay);
            player.GetSession()->SendNotification("Volatile Mine picked up. Use the Drop Mine extra action button to set it down.");
            return true;
        }

        bool CanPickUpMineWithAction(Player const& player) const
        {
            if (pendingMinePickup || player.GetUInt16Value(PLAYER_FIELD_BYTES2, 1) != PickUpMineActionBar ||
                pickupActionPlayers.find(player.GetGUID()) == pickupActionPlayers.end() || player.HasSpellCooldown(PickUpMineSpell))
                return false;

            Creature const* mine = ObjectAccessor::GetCreature(*me, groundMine);
            return mine && CanPickUpMine(*mine, player);
        }

        void QueueMinePickup(Player const& player)
        {
            if (CanPickUpMineWithAction(player))
                pendingMinePickup = player.GetGUID();
        }

        bool IsMineCarrier(Player const& player) const
        {
            return active && carrier == player.GetGUID();
        }

        bool CanDropMine(Player const& player) const
        {
            return IsMineCarrier(player) && !mineDetonationPending && !pendingMineDrop && !player.HasSpellCooldown(DropMineSpell);
        }

        void DamageDealt(Unit* victim, uint32& damage, DamageEffectType damageType) override
        {
            if (!damage || damageType == DIRECT_DAMAGE)
                return;

            if (Player* player = victim->ToPlayer())
                QueueMineDetonation(*player);
        }

        void QueueMineDetonation(Player const& player)
        {
            if (!IsMineCarrier(player) || mineDetonationPending || pendingMineDrop || wipeTriggered || player.GetCommandStatus(CHEAT_GOD))
                return;

            Position floor = player.GetPosition();
            if (FindFloor(floor))
                minePosition = floor;

            // This hook runs inside damage processing. Wipe once the hit has resolved.
            mineDetonationPending = true;
        }

        void QueueMineDrop(Player const& player)
        {
            if (CanDropMine(player))
                pendingMineDrop = player.GetPosition();
        }

        void HandleMineLogout(Player const& player)
        {
            if (pendingMinePickup == player.GetGUID())
                pendingMinePickup.Clear();
            ClearMinePickupAction(player.GetGUID());
            if (IsMineCarrier(player) && !mineDetonationPending)
                DropMineAt(pendingMineDrop.value_or(player.GetPosition()));
        }

        void UpdateAI(uint32 diff) override
        {
            scheduler.Update(diff);
            if (!active)
                return;

            if (pendingMineDrop)
                DropMineAt(*pendingMineDrop);

            if (pendingMinePickup)
            {
                ObjectGuid const guid = pendingMinePickup;
                pendingMinePickup.Clear();
                if (Player* player = ObjectAccessor::GetPlayer(*me, guid); player && CanPickUpMineWithAction(*player))
                    if (Creature* mine = ObjectAccessor::GetCreature(*me, groundMine))
                        PickUpMine(*mine, *player);
            }

            if (mineDetonationPending)
                DetonateMine();

            if (!UpdateVictim() || !TargetPlayer())
            {
                if (emptyTime < 3000)
                    emptyTime += std::min(diff, 3000u);
                if (emptyTime >= 3000)
                    EnterEvadeMode();
                return;
            }

            emptyTime = 0;
            UpdateMine();
            if (diff >= mineActionTimer)
            {
                mineActionTimer = MineActionRefreshTime;
                UpdateMinePickupActions();
            }
            else
                mineActionTimer -= diff;
            mechanics.Update(diff);
            if (mineDetonationPending)
                DetonateMine();

            if (mineSpawnFailed)
            {
                Announce("Volatile Mine could not spawn. Check the Iron Juggernaut world SQL.");
                EnterEvadeMode();
                return;
            }
            if (!active || wipeTriggered)
                return;

            UpdateTrackingFollow(diff);
            phaseElapsed += std::min(diff, 120000u);
            uint32 const progress = std::min(100u, phaseElapsed * 100u / (siege ? SiegeTime : AssaultTime));
            me->SetPower(POWER_ENERGY, siege ? 100 - progress : progress);
            events.Update(diff);
            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_IGNITION_FRONT:
                        if (Player* target = TargetPlayer())
                            WarnFrontal(me->GetPosition(), me->GetAngle(target), FrontalWarningTime, true);
                        break;
                    case EVENT_IGNITION_MORTAR:
                        if (Player* target = TargetPlayer())
                            MortarVolley(*target, nullptr, nullptr, MortarFlightTime);
                        break;
                    case EVENT_VOLATILE_MINE:
                        if (Player* target = TargetPlayer())
                        {
                            minePosition = target->GetFirstCollisionPosition(3.0f, HalfPi);
                            if (!FindFloor(minePosition))
                                minePosition = target->GetPosition();
                            mineSpawned = true;
                            SpawnMine();
                            if (!mineSpawnFailed)
                                Announce("Volatile Mine armed. Pick it up and keep it out of incoming fire.");
                        }
                        break;
                    case EVENT_TRACKING_SALVO:
                        StartTrackingSalvo(false);
                        break;
                    case EVENT_TRACKING_MORTAR_OVERLAP:
                        StartTrackingSalvo(true);
                        break;
                    case EVENT_START_SIEGE:
                        StartSiege();
                        break;
                    case EVENT_SIEGE_SHOCK:
                        ShockPulse();
                        events.ScheduleEvent(EVENT_SIEGE_CHASE, 1850);
                        break;
                    case EVENT_SIEGE_CHASE:
                        if (Player* target = TargetPlayer())
                            StartCutterLaser(*target);
                        break;
                    case EVENT_SIEGE_MINES:
                        if (Player* target = TargetPlayer())
                            SiegeMines(*target);
                        break;
                    case EVENT_END_SIEGE:
                        StartAssault(false);
                        break;
                }
            }

            if (!siege)
                DoMeleeAttackIfReady();
        }

    private:
        struct TrackingPanel
        {
            ObjectGuid guid;
            Position center;
        };

        struct TrackingRay
        {
            std::array<TrackingPanel, LineSegmentsPerRay> panels;
            std::size_t activePanels = 0;
            ObjectGuid wave;
        };

        TaskScheduler mechanics;
        Position arena;
        Position minePosition;
        Position trackingOrigin;
        std::array<TrackingRay, TrackingAngles.size()> trackingRays;
        std::vector<ObjectGuid> trackingVictims;
        std::optional<Position> pendingMineDrop;
        ObjectGuid pendingMinePickup;
        ObjectGuid trackingTarget;
        std::set<ObjectGuid> pickupActionPlayers;
        ObjectGuid groundMine;
        ObjectGuid carrier;
        uint32 phaseElapsed = 0;
        uint32 emptyTime = 0;
        uint32 assaultWarnings = 0;
        uint32 assaultCount = 0;
        uint32 mineActionTimer = 0;
        uint32 lineFollowTimer = 0;
        uint16 previousActionBar = 0;
        bool active = false;
        bool siege = false;
        bool mineSpawned = false;
        bool mineWasDropped = false;
        bool mineSpawnFailed = false;
        bool mineDetonationPending = false;
        bool frontalModelWarningSent = false;
        bool lineModelWarningSent = false;
        bool wipeTriggered = false;

        bool IsParticipant(Player const& player) const
        {
            return player.IsAlive() && !player.IsGameMaster() && me->InSamePhase(&player) &&
                player.GetExactDist2d(&arena) <= ArenaRadius &&
                std::abs(player.GetPositionZ() - arena.GetPositionZ()) <= 12.0f;
        }

        std::vector<Player*> Participants() const
        {
            std::vector<Player*> players;
            for (auto const& reference : me->GetMap()->GetPlayers())
                if (Player* player = reference.GetSource())
                    if (IsParticipant(*player))
                        players.push_back(player);
            return players;
        }

        Player* TargetPlayer() const
        {
            if (Unit* victim = me->GetVictim())
                if (Player* player = victim->GetCharmerOrOwnerPlayerOrPlayerItself())
                    if (IsParticipant(*player))
                        return player;

            for (auto const& reference : me->GetMap()->GetPlayers())
                if (Player* player = reference.GetSource())
                    if (IsParticipant(*player))
                        return player;

            return nullptr;
        }

        void Announce(char const* message) const
        {
            for (Player* player : Participants())
                player->GetSession()->SendNotification("%s", message);
        }

        bool FindFloor(Position& position) const
        {
            if (position.GetExactDist2d(&arena) > ArenaFloorRadius)
                return false;

            float const x = position.GetPositionX();
            float const y = position.GetPositionY();
            float const z = me->GetMap()->GetHeight(me->GetPhaseMask(), x, y, position.GetPositionZ() + 2.0f, true, 10.0f);
            if (z <= INVALID_HEIGHT || std::abs(z - position.GetPositionZ()) > 4.0f ||
                std::abs(z - arena.GetPositionZ()) > 8.0f)
                return false;

            position.Relocate(x, y, z, position.GetOrientation());
            return true;
        }

        void ClearEncounter()
        {
            active = false;
            siege = false;
            mineSpawned = false;
            mineWasDropped = false;
            mineSpawnFailed = false;
            mineDetonationPending = false;
            frontalModelWarningSent = false;
            lineModelWarningSent = false;
            wipeTriggered = false;
            emptyTime = 0;
            assaultWarnings = 0;
            assaultCount = 0;
            mineActionTimer = 0;
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
            mechanics.CancelAll();
            events.Reset();
            ClearTrackingRays();
            ClearMine();
            if (instance)
            {
                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SIEGE_CUTTER_LASER_EFF);
                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SIEGE_CUTTER_LASER_FIXATE);
            }
        }

        void ClearCarrier()
        {
            pendingMineDrop.reset();
            ObjectGuid const lastCarrier = carrier;
            carrier.Clear();
            if (lastCarrier)
                if (Player* player = ObjectAccessor::FindPlayer(lastCarrier))
                {
                    if (player->GetUInt16Value(PLAYER_FIELD_BYTES2, 1) == MineActionBar)
                        player->SetUInt16Value(PLAYER_FIELD_BYTES2, 1, previousActionBar);
                    player->RemoveTemporarySpell(DropMineSpell);
                    player->RemoveAurasDueToSpell(CarryingMineSpell);
                }
            previousActionBar = 0;
        }

        bool IsMineActionConfigured(uint16 actionBar, uint32 spell) const
        {
            OverrideSpellDataEntry const* entry = sOverrideSpellDataStore.LookupEntry(actionBar);
            return entry && entry->spellId[0] == spell && sSpellMgr->GetSpellInfo(spell);
        }

        bool CanPickUpMine(Creature const& mine, Player const& player) const
        {
            return active && !wipeTriggered && !mineDetonationPending && !carrier && mine.GetGUID() == groundMine &&
                !mine.IsDestroyedObject() && IsParticipant(player) && player.IsWithinDistInMap(&mine, MinePickupRange) &&
                player.IsWithinLOSInMap(&mine);
        }

        void ClearMinePickupAction(ObjectGuid guid)
        {
            if (!pickupActionPlayers.erase(guid))
                return;

            if (Player* player = ObjectAccessor::FindPlayer(guid))
            {
                if (player->GetUInt16Value(PLAYER_FIELD_BYTES2, 1) == PickUpMineActionBar)
                    player->SetUInt16Value(PLAYER_FIELD_BYTES2, 1, 0);
                player->RemoveTemporarySpell(PickUpMineSpell);
            }
        }

        void ClearMinePickupActions()
        {
            while (!pickupActionPlayers.empty())
                ClearMinePickupAction(*pickupActionPlayers.begin());
        }

        void UpdateMinePickupActions()
        {
            Creature const* mine = carrier ? nullptr : ObjectAccessor::GetCreature(*me, groundMine);
            if (!mine || !IsMineActionConfigured(PickUpMineActionBar, PickUpMineSpell))
            {
                ClearMinePickupActions();
                return;
            }

            for (auto it = pickupActionPlayers.begin(); it != pickupActionPlayers.end();)
            {
                ObjectGuid const guid = *it++;
                Player const* player = ObjectAccessor::GetPlayer(*me, guid);
                if (!player || player->GetUInt16Value(PLAYER_FIELD_BYTES2, 1) != PickUpMineActionBar || !CanPickUpMine(*mine, *player))
                    ClearMinePickupAction(guid);
            }

            for (auto const& reference : me->GetMap()->GetPlayers())
            {
                Player* player = reference.GetSource();
                if (!player || player->GetUInt16Value(PLAYER_FIELD_BYTES2, 1) || !CanPickUpMine(*mine, *player))
                    continue;

                pickupActionPlayers.insert(player->GetGUID());
                player->AddTemporarySpell(PickUpMineSpell);
                player->SetUInt16Value(PLAYER_FIELD_BYTES2, 1, PickUpMineActionBar);
            }
        }

        void ShowGroundMine(Creature& mine)
        {
            mine.SetDisplayId(VolatileMineDisplay);
            float const baseScale = mine.GetCreatureTemplate()->scale;
            mine.SetObjectScale(mineWasDropped ? baseScale * GroundMineScale : baseScale);
            mine.SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        }

        void DropMineAt(Position floor)
        {
            if (FindFloor(floor))
                minePosition = floor;

            mineWasDropped = true;
            mineActionTimer = MineActionRefreshTime;
            ClearCarrier();
            if (Creature* mine = ObjectAccessor::GetCreature(*me, groundMine); mine && !mine->IsDestroyedObject())
            {
                mine->NearTeleportTo(minePosition.GetPositionX(), minePosition.GetPositionY(), minePosition.GetPositionZ(),
                    minePosition.GetOrientation());
                ShowGroundMine(*mine);
            }
            else
                SpawnMine();
        }

        void ClearMine()
        {
            pendingMinePickup.Clear();
            ClearMinePickupActions();
            ClearCarrier();
            ObjectGuid const lastGroundMine = groundMine;
            groundMine.Clear();
            if (Creature* mine = ObjectAccessor::GetCreature(*me, lastGroundMine))
                mine->DespawnOrUnsummon();
        }

        void SpawnMine()
        {
            Creature* mine = me->SummonCreature(VolatileMineEntry, minePosition, TEMPSUMMON_MANUAL_DESPAWN);
            if (!mine || mine->GetScriptName() != "npc_juggernaut_volatile_mine")
            {
                if (mine)
                    mine->DespawnOrUnsummon();
                mineSpawnFailed = true;
                return;
            }

            groundMine = mine->GetGUID();
            mine->SetReactState(REACT_PASSIVE);
            mine->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED | UNIT_FLAG_DISABLE_MOVE);
            ShowGroundMine(*mine);
        }

        void UpdateMine()
        {
            if (!mineSpawned || mineSpawnFailed || wipeTriggered)
                return;

            if (carrier)
            {
                Player* player = ObjectAccessor::GetPlayer(*me, carrier);
                if (player && IsParticipant(*player))
                {
                    Position floor = player->GetPosition();
                    if (FindFloor(floor))
                        minePosition = floor;
                    return;
                }

                DropMineAt(minePosition);
            }
            else if (!ObjectAccessor::GetCreature(*me, groundMine))
                SpawnMine();
        }

        void DetonateMine()
        {
            if (!active || !mineSpawned || wipeTriggered)
                return;

            TC_LOG_INFO("server", "[Iron Juggernaut] Volatile Mine: detonating (%s).", carrier ? "carried" : "on the ground");
            mineDetonationPending = false;
            wipeTriggered = true;
            Announce("The volatile mine detonates!");
            ClearTrackingRays();
            ClearMine();
            SpellInfo const* spell = sSpellMgr->GetSpellInfo(SPELL_CRAWLER_MINE_BLAST, me->GetMap()->GetDifficulty());
            for (auto const& reference : me->GetMap()->GetPlayers())
            {
                Player* player = reference.GetSource();
                if (!player || !player->IsAlive() || player->IsGameMaster())
                    continue;

                me->DealDamage(player, MineDamage, nullptr, NODAMAGE, SPELL_SCHOOL_MASK_NORMAL, spell, true);
                if (player->IsAlive())
                    me->Kill(player, true, spell);
            }
            TC_LOG_INFO("server", "[Iron Juggernaut] Volatile Mine: detonation resolved.");
        }

        void SetStationary(bool stationary)
        {
            if (siege && !stationary)
                return;

            SetCombatMovement(!stationary);
            if (stationary)
            {
                me->GetMotionMaster()->Remove(CHASE_MOTION_TYPE, MOTION_SLOT_ACTIVE);
                me->StopMoving();
                me->GetMotionMaster()->MoveIdle();
            }
            else if (Unit* victim = me->GetVictim())
                me->GetMotionMaster()->MoveChase(victim);
        }

        void StartAssault(bool opener)
        {
            mechanics.CancelGroup(SiegeTasks);
            ClearTrackingRays();
            summons.DespawnEntry(NPC_CUTTER_LASER);
            events.Reset();
            phaseElapsed = 0;
            ++assaultCount;
            siege = false;
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
            me->SetPower(POWER_ENERGY, 0);
            me->SetAnimTier(AnimTier::Ground);
            SetStationary(false);
            if (!opener)
                Talk(TALK_ASSAULT_MODE_ANN);

            if (opener)
            {
                events.ScheduleEvent(EVENT_VOLATILE_MINE, 20000);
                events.ScheduleEvent(EVENT_IGNITION_MORTAR, 22000);
                events.ScheduleEvent(EVENT_IGNITION_FRONT, 31000);
                events.ScheduleEvent(EVENT_TRACKING_SALVO, 38000);
                events.ScheduleEvent(EVENT_IGNITION_MORTAR, 47000);
                events.ScheduleEvent(EVENT_TRACKING_SALVO, 55000);
                events.ScheduleEvent(EVENT_IGNITION_FRONT, 65000);
                events.ScheduleEvent(EVENT_TRACKING_MORTAR_OVERLAP, 70000);
            }
            else
            {
                events.ScheduleEvent(EVENT_IGNITION_MORTAR, 4000);
                events.ScheduleEvent(EVENT_IGNITION_FRONT, 12000);
                events.ScheduleEvent(EVENT_TRACKING_SALVO, 19000);
                events.ScheduleEvent(EVENT_IGNITION_MORTAR, 31000);
                events.ScheduleEvent(EVENT_TRACKING_SALVO, 39000);
                events.ScheduleEvent(assaultCount == 2 ? EVENT_TRACKING_MORTAR_OVERLAP : EVENT_TRACKING_SALVO, 50000);
                events.ScheduleEvent(EVENT_IGNITION_FRONT, 62000);
                events.ScheduleEvent(EVENT_TRACKING_SALVO, 70000);
            }
            events.ScheduleEvent(EVENT_START_SIEGE, AssaultTime);
        }

        void StartSiege()
        {
            mechanics.CancelGroup(AssaultTasks);
            ClearTrackingRays();
            assaultWarnings = 0;
            events.Reset();
            phaseElapsed = 0;
            siege = true;
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
            me->SetPower(POWER_ENERGY, 100);
            me->SetAnimTier(AnimTier::Fly);
            SetStationary(true);
            Talk(TALK_SIEGE_MODE_ANN);
            events.ScheduleEvent(EVENT_SIEGE_SHOCK, 2700);
            events.ScheduleEvent(EVENT_SIEGE_MINES, 6900);
            events.ScheduleEvent(EVENT_TRACKING_SALVO, 16500);
            events.ScheduleEvent(EVENT_SIEGE_SHOCK, 26000);
            events.ScheduleEvent(EVENT_SIEGE_MINES, 30000);
            events.ScheduleEvent(EVENT_END_SIEGE, SiegeTime);
        }

        void PlayVisual(uint32 spellId, Position const& destination, Unit* source = nullptr, float speed = 1.0f) const
        {
            if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId, me->GetMap()->GetDifficulty()))
                if (spell->SpellVisual[0])
                    (source ? source : me)->SendPlaySpellVisual(spell->SpellVisual[0], destination.GetPositionX(),
                        destination.GetPositionY(), destination.GetPositionZ(), speed);
        }

        void Hurt(Player& player, uint32 spellId, uint32 damage)
        {
            if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId, me->GetMap()->GetDifficulty()))
                if (!player.IsImmunedToDamage(spell))
                    me->SpellNonMeleeDamageLog(&player, spellId, damage);
        }

        bool HasFrontalModels() const
        {
            CreatureTemplate const* marker = sObjectMgr->GetCreatureTemplate(FrontalMarkerEntry);
            CreatureModel const* model = marker ? marker->GetFirstValidModel() : nullptr;
            if (!model || model->CreatureDisplayID != FrontalPanelDisplay)
                return false;

            for (uint32 display = FrontalPanelDisplay; display < FrontalPanelDisplay + 6; ++display)
                if (!sObjectMgr->GetCreatureModelInfo(display))
                    return false;
            return true;
        }

        void DrawFrontalSector(Position const& origin, float angle, uint32 duration)
        {
            constexpr uint32 bands = 3;
            constexpr float bandDepth = FrontalRange / bands;

            for (uint32 half = 0; half < 2; ++half)
            {
                float const panelHeading = angle + (half == 0 ? -0.5f : 0.5f) * FrontalHalfAngle;
                for (uint32 band = 0; band < bands; ++band)
                {
                    Position panel = Offset(origin, panelHeading, (band + 0.5f) * bandDepth);
                    if (!FindFloor(panel))
                        continue;
                    if (Creature* marker = me->SummonCreature(FrontalMarkerEntry, panel, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(duration)))
                    {
                        marker->SetReactState(REACT_PASSIVE);
                        marker->SetIsCombatDisallowed(true);
                        marker->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_PACIFIED);
                        marker->SetDisplayId(FrontalPanelDisplay + half * bands + band);
                    }
                }
            }
        }

        void WarnFrontal(Position const& origin, float angle, uint32 delay, bool standalone = false)
        {
            if (!HasFrontalModels())
            {
                if (!frontalModelWarningSent)
                {
                    frontalModelWarningSent = true;
                    Announce("Flame Vents disabled: install the frontal model SQL and restart worldserver.");
                }
                return;
            }

            ++assaultWarnings;
            if (standalone)
                SetStationary(true);
            me->TextEmote("Flame Vents: dodge the frontal.", nullptr, true);
            me->SetFacingTo(angle);
            DrawFrontalSector(origin, angle, delay + 100);

            mechanics.Schedule(Milliseconds(delay), AssaultTasks, [this, origin, angle, standalone](TaskContext)
            {
                --assaultWarnings;
                if (wipeTriggered)
                    return;
                me->SetFacingTo(angle);
                if (mineSpawned && !carrier && InFrontal(origin, angle, minePosition, GroundMineRadius))
                    return DetonateMine();

                for (Player* player : Participants())
                {
                    if (InFrontal(origin, angle, *player))
                        Hurt(*player, SPELL_FLAME_VENTS, FrontDamage);
                    if (wipeTriggered)
                        break;
                }
                if (standalone && !wipeTriggered)
                    SetStationary(false);
            });
        }

        void WarnBlast(Position const& center, uint32 delay, bool siegeMine, bool showMissile = true)
        {
            float const radius = siegeMine ? SiegeMineRadius : MortarDamageRadius;
            uint32 const group = siegeMine ? SiegeTasks : AssaultTasks;
            if (Creature* marker = me->SummonTrigger(center.GetPositionX(), center.GetPositionY(),
                center.GetPositionZ(), 0.0f, delay + 300))
            {
                if (siegeMine)
                    marker->SetObjectScale(radius / SiegeMineVisualRadius);

                mechanics.Schedule(Milliseconds(100), group, [this, guid = marker->GetGUID(), delay, siegeMine](TaskContext)
                {
                    if (!wipeTriggered)
                        if (Creature* ground = ObjectAccessor::GetCreature(*me, guid))
                            ground->SendPlaySpellVisualKit(siegeMine ? SiegeMineGroundVisualKit : MortarGroundVisualKit, delay, 0);
                });
            }

            if (siegeMine)
            {
                if (Creature* mine = me->SummonCreature(VolatileMineEntry, center, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(delay + 200)))
                {
                    mine->SetReactState(REACT_PASSIVE);
                    mine->SetObjectScale(0.65f);
                    mine->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_DISABLE_MOVE);
                }
            }
            else
            {
                ++assaultWarnings;
                if (showMissile)
                {
                    Unit* cannon = me->GetVehicleKit() ? me->GetVehicleKit()->GetPassenger(0) : nullptr;
                    Unit* source = cannon ? cannon : me;
                    float const speed = std::max(1.0f, source->GetExactDist(&center) * 1000.0f / delay);
                    PlayVisual(SPELL_MORTAR_BARRAGE_MISSLE, center, source, speed);
                }
            }

            mechanics.Schedule(Milliseconds(delay), group,
                [this, center, radius, siegeMine](TaskContext)
            {
                if (!siegeMine)
                    --assaultWarnings;
                if (wipeTriggered)
                    return;
                uint32 const spell = siegeMine ? SPELL_CRAWLER_MINE_BLAST : SPELL_MORTAR_BLAST_EFF;
                if (siegeMine)
                    PlayVisual(spell, center);

                if (!siegeMine && mineSpawned && !carrier && InBlast(minePosition, center, MortarRadius))
                    return DetonateMine();

                for (Player* player : Participants())
                {
                    if (InBlast(*player, center, radius))
                        Hurt(*player, spell, siegeMine ? SiegeMineDamage : MortarDamage);
                    if (wipeTriggered)
                        break;
                }
            });
        }

        void MortarVolley(Player const& target, Position const* park, Position const* escape, uint32 delay)
        {
            bool const overlap = park && escape;
            Position const targetPosition = target.GetPosition();
            std::vector<Position> shots;
            shots.reserve(MortarShotsPerVolley);
            auto addShot = [&](Position position)
            {
                if (!FindFloor(position) || (overlap &&
                    DistanceToMineRoute(position, *park, *escape) <= MortarRadius + MineClearance))
                    return false;
                for (Position const& shot : shots)
                    if (position.GetExactDist2d(&shot) < MortarRadius * 2.0f)
                        return false;
                shots.push_back(position);
                return true;
            };

            addShot(targetPosition);
            for (uint32 attempt = 0; attempt < 16 && shots.empty(); ++attempt)
                addShot(Offset(targetPosition, frand(0.0f, 4.0f * HalfPi), frand(4.0f, 9.0f)));

            auto addRandomShot = [&](Position const& center, float minDistance, float maxDistance)
            {
                for (uint32 attempt = 0; attempt < 24; ++attempt)
                {
                    float const distance = std::sqrt(frand(minDistance * minDistance, maxDistance * maxDistance));
                    if (addShot(Offset(center, frand(0.0f, 4.0f * HalfPi), distance)))
                        return true;
                }
                return false;
            };

            // Put a second circle near the player before spreading the rest across the arena.
            if (!shots.empty())
                addRandomShot(targetPosition, MortarRadius * 2.0f, MortarRadius * 2.8f);

            float const ringStart = ArenaFloorRadius * 0.60f;
            for (uint32 shot = 2; shot < MortarShotsPerVolley; shot += 2)
            {
                addRandomShot(arena, ringStart, ArenaFloorRadius);
                addRandomShot(arena, 0.0f, ringStart);
            }
            while (shots.size() < MortarShotsPerVolley)
            {
                if (!addRandomShot(arena, 0.0f, ArenaFloorRadius))
                    break;
            }

            // Every shot still displays its ground warning and lands on the original schedule.
            for (std::size_t i = 0; i < shots.size(); ++i)
                WarnBlast(shots[i], delay + uint32(i) * MortarStaggerTime, false, !overlap || i < OverlapMortarMissileCount);
        }

        std::optional<std::pair<Position, Position>> FindMineRoute(Player& target, Position const& origin)
        {
            Position const start = target.GetPosition();
            float const heading = origin.GetAngle(&start);
            for (float distance : {13.0f, 9.0f})
            {
                for (float turn : {HalfPi, -HalfPi, 0.65f, -0.65f, 2.4f, -2.4f, 0.0f, 2.0f * HalfPi})
                {
                    Position park = target.GetFirstCollisionPosition(distance, heading + turn - target.GetOrientation());
                    if (park.GetExactDist2d(&start) >= distance - 1.0f && FindFloor(park))
                        if (auto route = FindMineExit(target, park))
                            return route;
                }
            }

            // In a corner, reserve the target's current position and omit the mortar aimed there.
            Position park = start;
            if (FindFloor(park))
                return FindMineExit(target, park);
            return std::nullopt;
        }

        std::optional<std::pair<Position, Position>> FindMineExit(Player const& target, Position const& park)
        {
            // Walking along a ray heading puts the dropped mine behind the player, between the other two rays.
            constexpr float escapeDistance = 6.0f;
            for (float heading : TrackingAngles)
            {
                Position escape = Offset(park, heading, escapeDistance);
                Position middle = Offset(park, heading, escapeDistance * 0.5f);
                if (!FindFloor(escape) || !FindFloor(middle))
                    continue;
                if (std::any_of(TrackingAngles.begin(), TrackingAngles.end(), [&escape, &park](float angle)
                    { return InTrackingLine(escape, angle, park, LineRange, MineClearance); }))
                    continue;
                if (me->GetMap()->isInLineOfSight(park.GetPositionX(), park.GetPositionY(), park.GetPositionZ() + 1.0f,
                    escape.GetPositionX(), escape.GetPositionY(), escape.GetPositionZ() + 1.0f,
                    target.GetPhaseMask(), VMAP::ModelIgnoreFlags::Nothing))
                    return std::make_pair(park, escape);
            }
            return std::nullopt;
        }

        void ClearTrackingMarker(ObjectGuid guid)
        {
            if (Creature* marker = ObjectAccessor::GetCreature(*me, guid))
                marker->DespawnOrUnsummon();
        }

        void ClearTrackingRays()
        {
            trackingTarget.Clear();
            for (TrackingRay& ray : trackingRays)
            {
                for (TrackingPanel const& panel : ray.panels)
                    ClearTrackingMarker(panel.guid);
                ClearTrackingMarker(ray.wave);
                ray = {};
            }
            trackingVictims.clear();
        }

        bool HasTrackingRays() const
        {
            return std::any_of(trackingRays.begin(), trackingRays.end(), [](TrackingRay const& ray) { return ray.activePanels != 0; });
        }

        Creature* PlaceTrackingMarker(ObjectGuid guid, Position const& center, uint32 display)
        {
            if (Creature* marker = ObjectAccessor::GetCreature(*me, guid); marker && !marker->IsDestroyedObject())
            {
                if (marker->GetPosition().GetExactDist(center) >= 0.01f)
                    marker->NearTeleportTo(center.GetPositionX(), center.GetPositionY(), center.GetPositionZ(), center.GetOrientation());
                return marker;
            }

            Creature* marker = me->SummonCreature(LineMarkerEntry, center, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(LineMarkerLifetime));
            if (!marker)
                return nullptr;

            marker->SetReactState(REACT_PASSIVE);
            marker->SetIsCombatDisallowed(true);
            marker->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_PACIFIED);
            if (marker->GetDisplayId() != display)
                marker->SetDisplayId(display);
            return marker;
        }

        void UpdateTrackingFollow(uint32 diff)
        {
            if (!trackingTarget)
                return;

            if (diff < lineFollowTimer)
            {
                lineFollowTimer -= diff;
                return;
            }

            // Sample once per AI tick, even if the map update was delayed.
            lineFollowTimer = LineFollowInterval;
            if (Player* marked = ObjectAccessor::GetPlayer(*me, trackingTarget); marked && IsParticipant(*marked))
                DrawTrackingRays(*marked, false);
            else
                trackingTarget.Clear();
        }

        void DrawTrackingRays(Player const& target, bool exact)
        {
            Position origin = target.GetPosition();
            if (!exact && HasTrackingRays() && trackingOrigin.GetExactDist2d(&origin) < LineUpdateDistance)
                return;

            trackingOrigin = origin;

            for (std::size_t index = 0; index < trackingRays.size(); ++index)
            {
                TrackingRay& ray = trackingRays[index];
                std::size_t used = 0;
                while (used < ray.panels.size())
                {
                    Position center = Offset(trackingOrigin, TrackingAngles[index], LineSegmentLength * (used + 0.5f));
                    if (!FindFloor(center))
                        break;

                    TrackingPanel& panel = ray.panels[used];
                    Creature* marker = PlaceTrackingMarker(panel.guid, center, LineMarkerDisplay);
                    if (!marker)
                        break;

                    if (used >= ray.activePanels && panel.guid == marker->GetGUID())
                        marker->SetObjectScale(marker->GetCreatureTemplate()->scale);

                    panel = {marker->GetGUID(), center};
                    ++used;
                }

                // Keep clipped panels loaded so crossing the edge does not destroy and recreate them.
                for (std::size_t hidden = used; hidden < ray.activePanels; ++hidden)
                    if (Creature* marker = ObjectAccessor::GetCreature(*me, ray.panels[hidden].guid))
                        marker->SetObjectScale(HiddenLinePanelScale);
                ray.activePanels = used;
            }
        }

        bool IsInTrackingWave(Position const& position, float from, float to, float padding = 0.0f) const
        {
            for (std::size_t index = 0; index < trackingRays.size(); ++index)
            {
                float const angle = TrackingAngles[index];
                float const forward = (position.GetPositionX() - trackingOrigin.GetPositionX()) * std::cos(angle) +
                    (position.GetPositionY() - trackingOrigin.GetPositionY()) * std::sin(angle);
                if (forward < from - padding || forward > to + padding)
                    continue;

                TrackingRay const& ray = trackingRays[index];
                for (std::size_t panelIndex = 0; panelIndex < ray.activePanels; ++panelIndex)
                {
                    TrackingPanel const& panel = ray.panels[panelIndex];
                    if (Creature const* marker = ObjectAccessor::GetCreature(*me, panel.guid); marker && !marker->IsDestroyedObject())
                    {
                        Position const start = Offset(panel.center, angle, -0.5f * LineSegmentLength);
                        if (InTrackingLine(start, angle, position, LineSegmentLength, padding))
                            return true;
                    }
                }
            }
            return false;
        }

        void StartTrackingSalvo(bool overlap)
        {
            uint32 const phaseDuration = siege ? SiegeTime : AssaultTime;
            if (assaultWarnings || HasTrackingRays() || phaseElapsed + LineChaseTime >= phaseDuration)
                return;

            CreatureTemplate const* marker = sObjectMgr->GetCreatureTemplate(LineMarkerEntry);
            CreatureModel const* model = marker ? marker->GetFirstValidModel() : nullptr;
            if (!model || model->CreatureDisplayID != LineMarkerDisplay || !sObjectMgr->GetCreatureModelInfo(LineMarkerDisplay) ||
                !sCreatureDisplayInfoStore.LookupEntry(LineMarkerDisplay) || !sObjectMgr->GetCreatureModelInfo(TrackingWaveDisplay) ||
                !sCreatureDisplayInfoStore.LookupEntry(TrackingWaveDisplay))
            {
                if (!lineModelWarningSent)
                {
                    lineModelWarningSent = true;
                    Announce("Tracking Rocket disabled: install the line and wave model DBCs and world SQL.");
                    TC_LOG_ERROR("server", "[Iron Juggernaut] Tracking Rocket: missing marker displays %u or %u.", LineMarkerDisplay, TrackingWaveDisplay);
                }
                return;
            }

            Player* target = ObjectAccessor::GetPlayer(*me, carrier);
            if (!target || !IsParticipant(*target))
                target = TargetPlayer();
            if (!target)
                return;

            DrawTrackingRays(*target, true);
            if (!HasTrackingRays())
                return;

            if (!siege)
                SetStationary(true);

            target->GetSession()->SendNotification("Tracking Rocket in %u sec! Drop the mine in a clear spot and keep it between the three lines.",
                LineWarningTime / IN_MILLISECONDS);
            if (overlap)
            {
                if (auto route = FindMineRoute(*target, me->GetPosition()))
                {
                    auto const& [park, escape] = *route;
                    TC_LOG_INFO("server", "[Iron Juggernaut] Tracking Rocket overlap: warnings at %u ms in assault.", phaseElapsed);
                    MortarVolley(*target, &park, &escape, LineWarningTime - MortarStaggerTime);
                }
                else
                    overlap = false;
            }

            uint32 const group = siege ? SiegeTasks : AssaultTasks;
            ObjectGuid const guid = target->GetGUID();
            trackingTarget = guid;
            lineFollowTimer = LineFollowInterval;

            mechanics.Schedule(Milliseconds(LineWarningTime - RocketFlightTime), group, [this, guid, overlap](TaskContext)
            {
                if (wipeTriggered)
                    return;

                if (Player* marked = ObjectAccessor::GetPlayer(*me, guid))
                    if (IsParticipant(*marked))
                        LaunchTrackingRocket(*marked, overlap);
            });

            mechanics.Schedule(Milliseconds(LineWarningTime), group, [this, guid, group, overlap](TaskContext)
            {
                trackingTarget.Clear();
                if (wipeTriggered)
                    return;

                if (Player* marked = ObjectAccessor::GetPlayer(*me, guid))
                    if (IsParticipant(*marked))
                    {
                        if (overlap)
                            TC_LOG_INFO("server", "[Iron Juggernaut] Tracking Rocket overlap: impact at %u ms in assault.", phaseElapsed);
                        ResolveTrackingRocket(*marked, group);
                    }
            });

            constexpr uint32 waveTravelTime = uint32(LineRange / WaveDistancePerUpdate) * WaveUpdateInterval;
            mechanics.Schedule(Milliseconds(LineWarningTime + waveTravelTime + 100), group, [this](TaskContext)
            {
                ClearTrackingRays();
            });

            if (!siege)
            {
                mechanics.Schedule(Milliseconds(LineChaseTime), group, [this](TaskContext)
                {
                    if (!wipeTriggered && !mineDetonationPending)
                        SetStationary(false);
                });
            }
        }

        void LaunchTrackingRocket(Player const& target, bool overlap)
        {
            SpellInfo const* rocket = sSpellMgr->GetSpellInfo(TrackingRocketVisualSpell, me->GetMap()->GetDifficulty());
            if (!rocket || !rocket->SpellVisual[0])
                return;

            Unit* cannon = !overlap && me->GetVehicleKit() ? me->GetVehicleKit()->GetPassenger(0) : nullptr;
            Unit* source = cannon ? cannon : me;
            float const speed = std::max(1.0f, source->GetExactDist(&target) * 1000.0f / RocketFlightTime);
            source->SendPlaySpellVisual(rocket->SpellVisual[0], target.GetGUID(), speed);
            if (overlap)
                TC_LOG_INFO("server", "[Iron Juggernaut] Tracking Rocket overlap: missile visual sent at %u ms in assault.", phaseElapsed);
        }

        void HitWithTrackingSalvo(Player& player)
        {
            SpellInfo const* spell = sSpellMgr->GetSpellInfo(TrackingRocketDamageSpell);
            if (!spell)
            {
                TC_LOG_ERROR("server", "[Iron Juggernaut] Tracking Rocket: missing damage spell %u.", TrackingRocketDamageSpell);
                return;
            }

            if (me->IsWithinCombatRange(&player, me->GetSpellMaxRangeForTarget(&player, spell)))
                me->CastCustomSpell(TrackingRocketDamageSpell, SPELLVALUE_BASE_POINT0, LineDamage, &player, true);
            else
                Hurt(player, TrackingRocketDamageSpell, LineDamage);
        }

        void DrawTrackingWaves(float to)
        {
            for (std::size_t index = 0; index < trackingRays.size(); ++index)
            {
                TrackingRay& ray = trackingRays[index];
                float const rayLength = ray.activePanels * LineSegmentLength;
                if (rayLength == 0.0f || to > rayLength)
                {
                    ClearTrackingMarker(ray.wave);
                    ray.wave.Clear();
                    continue;
                }

                float const distance = std::clamp(to - WaveHalfLength, 0.0f, rayLength - WaveHalfLength);
                Position center = Offset(trackingOrigin, TrackingAngles[index], distance);
                if (FindFloor(center))
                {
                    Creature* marker = PlaceTrackingMarker(ray.wave, center, TrackingWaveDisplay);
                    ray.wave = marker ? marker->GetGUID() : ObjectGuid::Empty;
                }
            }
        }

        void HitWithTrackingWaves(float from, float to)
        {
            if (mineSpawned && !carrier && IsInTrackingWave(minePosition, from, to, GroundMineRadius))
            {
                TC_LOG_INFO("server", "[Iron Juggernaut] Tracking Rocket: a wave hit the mine on the ground.");
                mineDetonationPending = true;
                return;
            }

            for (Player* player : Participants())
            {
                ObjectGuid const guid = player->GetGUID();
                if (std::find(trackingVictims.begin(), trackingVictims.end(), guid) != trackingVictims.end() ||
                    !IsInTrackingWave(*player, from, to))
                    continue;

                trackingVictims.push_back(guid);
                HitWithTrackingSalvo(*player);
                if (wipeTriggered || mineDetonationPending)
                    break;
            }
        }

        void ResolveTrackingRocket(Player& marked, uint32 group)
        {
            DrawTrackingRays(marked, true);
            trackingVictims.push_back(marked.GetGUID());
            HitWithTrackingSalvo(marked);
            if (mineDetonationPending || wipeTriggered || !HasTrackingRays())
                return;

            DrawTrackingWaves(0.0f);
            HitWithTrackingWaves(0.0f, 0.0f);
            mechanics.Schedule(Milliseconds(WaveUpdateInterval), group, [this](TaskContext context)
            {
                if (wipeTriggered || mineDetonationPending)
                    return;

                float const from = context.GetRepeatCounter() * WaveDistancePerUpdate;
                float const to = std::min(LineRange, from + WaveDistancePerUpdate);
                // Update the wave visuals every other step. Damage still checks each swept segment.
                if (context.GetRepeatCounter() % 2 == 1)
                    DrawTrackingWaves(to);
                HitWithTrackingWaves(from, to);
                if (to < LineRange && !mineDetonationPending && !wipeTriggered)
                    context.Repeat(Milliseconds(WaveUpdateInterval));
            });
        }

        void ShockPulse()
        {
            Announce("Shock Pulse: the cutter laser follows the knockback.");
            PlayVisual(SPELL_SHOCK_PULSE, *me);
            float const flightTime = 2.0f * ShockPulseVerticalSpeed / float(Movement::gravity);
            for (Player* player : Participants())
            {
                Position const start = player->GetPosition();
                float sinHeading, cosHeading;
                start.GetSinCos(me->GetPositionX(), me->GetPositionY(), sinHeading, cosHeading);

                // Shorten the push near the arena boundary so players can land inside it.
                float const x = start.GetPositionX() - arena.GetPositionX();
                float const y = start.GetPositionY() - arena.GetPositionY();
                float const along = x * cosHeading + y * sinHeading;
                float const discriminant = along * along + ArenaFloorRadius * ArenaFloorRadius - (x * x + y * y);
                float const maxDistance = std::max(0.0f, std::sqrt(std::max(0.0f, discriminant)) - along);
                float const speed = std::min(ShockPulseHorizontalSpeed, maxDistance / flightTime);
                player->KnockbackFrom(me->GetPositionX(), me->GetPositionY(), speed, ShockPulseVerticalSpeed);
            }
        }

        void StartCutterLaser(Player& target)
        {
            Position position = target.GetFirstCollisionPosition(10.0f, target.GetAngle(me) - target.GetOrientation());
            if (!FindFloor(position))
                position = me->GetPosition();

            Creature* laser = target.SummonCreature(NPC_CUTTER_LASER, position, TEMPSUMMON_TIMED_DESPAWN, Seconds(10));
            if (!laser)
                return;

            Unit* tail = me->GetVehicleKit() ? me->GetVehicleKit()->GetPassenger(4) : nullptr;
            (tail ? tail : laser)->CastSpell(laser, SPELL_SIEGE_CUTTER_LASER_AT, true);
            target.GetSession()->SendNotification("Cutter Laser: keep moving.");
        }

        void SiegeMines(Player const& target)
        {
            Position center = target.GetPosition();
            if (FindFloor(center))
                WarnBlast(center, SiegeMineWarningTime, true);

            for (float distance : {8.0f, 14.0f})
            {
                Position location = Offset(target, frand(0.0f, 4.0f * HalfPi), distance);
                if (FindFloor(location))
                    WarnBlast(location, SiegeMineWarningTime + 350, true);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new boss_iron_juggernautAI(creature);
    }
};

namespace
{
    boss_iron_juggernaut::boss_iron_juggernautAI* GetIronJuggernaut(WorldObject& object)
    {
        if (InstanceScript* instance = object.GetInstanceScript())
            if (Creature* boss = ObjectAccessor::GetCreature(object, instance->GetGuidData(DATA_IRON_JUGGERNAUT)))
                if (boss->IsAlive() && boss->IsAIEnabled)
                    return CAST_AI(boss_iron_juggernaut::boss_iron_juggernautAI, boss->AI());
        return nullptr;
    }
}

struct npc_juggernaut_volatile_mine : public ScriptedAI
{
    npc_juggernaut_volatile_mine(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        if (Player* player = clicker ? clicker->ToPlayer() : nullptr)
            if (auto* boss = GetIronJuggernaut(*me))
                result = boss->PickUpMine(*me, *player);
    }
};

class spell_juggernaut_drop_volatile_mine : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_drop_volatile_mine);

    SpellCastResult CheckCarrier()
    {
        if (Player* player = GetCaster()->ToPlayer(); player && player->IsAlive())
            if (auto* boss = GetIronJuggernaut(*player))
                if (boss->CanDropMine(*player))
                    return SPELL_CAST_OK;
        return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void Drop(SpellEffIndex /*effectIndex*/)
    {
        if (Player* player = GetHitPlayer())
            if (auto* boss = GetIronJuggernaut(*player))
                boss->QueueMineDrop(*player);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_juggernaut_drop_volatile_mine::CheckCarrier);
        OnEffectHitTarget += SpellEffectFn(spell_juggernaut_drop_volatile_mine::Drop, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_juggernaut_pick_up_volatile_mine : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_pick_up_volatile_mine);

    SpellCastResult CheckMine()
    {
        if (Player* player = GetCaster()->ToPlayer())
            if (auto* boss = GetIronJuggernaut(*player))
                if (boss->CanPickUpMineWithAction(*player))
                    return SPELL_CAST_OK;

        return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void PickUp(SpellEffIndex /*effectIndex*/)
    {
        if (Player* player = GetHitPlayer())
            if (auto* boss = GetIronJuggernaut(*player))
                boss->QueueMinePickup(*player);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_juggernaut_pick_up_volatile_mine::CheckMine);
        OnEffectHitTarget += SpellEffectFn(spell_juggernaut_pick_up_volatile_mine::PickUp, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class juggernaut_mine_player final : public PlayerScript
{
public:
    juggernaut_mine_player() : PlayerScript("juggernaut_mine_player") { }

    void OnLogout(Player* player) override
    {
        if (player->IsInWorld() && (player->HasSpell(DropMineSpell) || player->HasSpell(PickUpMineSpell)))
            if (auto* boss = GetIronJuggernaut(*player))
                boss->HandleMineLogout(*player);
    }
};

class juggernaut_mine_damage final : public UnitScript
{
public:
    juggernaut_mine_damage() : UnitScript("juggernaut_mine_damage") { }

    void OnDamage(Unit* attacker, Unit* victim, uint32& damage) override
    {
        // Juggernaut's AI handles its own hits, where the damage type is available.
        if (!damage || !victim || (attacker && attacker->GetEntry() == NPC_IRON_JUGGERNAUT))
            return;

        Player* player = victim->ToPlayer();
        if (!player || !player->HasSpell(DropMineSpell))
            return;

        if (auto* boss = GetIronJuggernaut(*player))
            boss->QueueMineDetonation(*player);
    }
};

// Crawler Mine 72050
struct npc_crawler_mine : public ScriptedAI
{
    npc_crawler_mine(Creature* creature) : ScriptedAI(creature) { }

    TaskScheduler scheduler;
    ObjectGuid ownerGUID;
    ObjectGuid targetGUID;
    ObjectGuid explosionGUID;
    bool hasPassenger;

    void IsSummonedBy(Unit* summoner) override
    {
        ownerGUID  = summoner->GetGUID();
        targetGUID = ObjectGuid::Empty;
        explosionGUID = ObjectGuid::Empty;
        hasPassenger = false;

        if (Creature* juggernaut = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
            juggernaut->AI()->JustSummoned(me);

        scheduler
            .Schedule(Milliseconds(1000), [this](TaskContext context)
        {
            me->SetSpeed(MOVE_RUN, 2.75f);

            if (Unit* target = ObjectAccessor::GetUnit(*me, ownerGUID))
                me->GetMotionMaster()->MovePoint(0, *target);
            else if (Creature* juggernaut = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
                if (Unit* target = juggernaut->AI()->SelectTarget(SELECT_TARGET_RANDOM, 0.0f, 200.0f, true))
                    me->GetMotionMaster()->MovePoint(0, *target);

            scheduler
                .Schedule(Milliseconds(me->GetSplineDuration()), [this](TaskContext context)
            {
                me->SetFaction(35);
                me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                DoCast(me, SPELL_CRAWLER_MINE_SUMM);
                DoCast(me, SPELL_DETONATION_SEQ, true);
                me->HandleEmoteStateCommand(EMOTE_STATE_SUBMERGED);
            });
        });
    }

    void JustSummoned(Creature* summon) override
    {
        explosionGUID = summon->GetGUID();
    }

    void DoAction(int32 actionId) override
    {
        if (actionId == ACTION_TAR_EXPLOSION && !me->HasAura(SPELL_SUPERHEATED_CRAWLER_MINE))
            DoCast(me, SPELL_SUPERHEATED_CRAWLER_MINE, true);
    }

    ObjectGuid GetGUID(int32 /*type*/) const override
    {
        return explosionGUID;
    }

    void OnSpellClick(Unit* clicker, bool& /*result*/) override
    {
        if (hasPassenger)
            return;

        hasPassenger = true;
        targetGUID = clicker->GetGUID();
        clicker->CastSpell(me, VEHICLE_SPELL_RIDE_HARDCODED, true);
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->InterruptNonMeleeSpells(false, SPELL_DETONATION_SEQ);

        scheduler
            .Schedule(Milliseconds(750), [this](TaskContext context)
        {
            if (Unit* target = ObjectAccessor::GetUnit(*me, targetGUID))
            {
                target->ExitVehicle();
                me->RemoveAurasDueToSpell(SPELL_DETONATION_SEQ);
            }
        });

        scheduler
            .Schedule(Milliseconds(1000), [this](TaskContext context)
        {
            if (Unit* target = ObjectAccessor::GetUnit(*me, targetGUID))
                target->CastSpell(target, SPELL_ENGULFED_EXPLOSION, true);

            // Achiev
            if (me->HasAura(SPELL_SUPERHEATED_CRAWLER_MINE))
            {
                if (Creature* ironJuggernaut = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
                    ironJuggernaut->AI()->SetData(TYPE_SUPERHEATED_MINE_STOMP, 1);
            }

            me->DespawnOrUnsummon(0.5 * IN_MILLISECONDS);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }
};

// Crawler Mine Clicker 72060
struct npc_juggernaut_crawler_mine_clicker : public ScriptedAI
{
    npc_juggernaut_crawler_mine_clicker(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override 
    {
        if (Creature* juggernaut = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
            juggernaut->AI()->JustSummoned(me);

        me->SetDisplayFromModel(0);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// Borer Drill 71906
struct npc_borer_drill : public ScriptedAI
{
    npc_borer_drill(Creature* creature) : ScriptedAI(creature) { }

    TaskScheduler scheduler;
    ObjectGuid ownerGUID;

    void IsSummonedBy(Unit* summoner) override
    {
        ownerGUID = summoner->GetGUID();

        if (Creature* juggernaut = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
            juggernaut->AI()->JustSummoned(me);

        me->SetSpeed(MOVE_WALK, 0.64f);
        me->SetSpeed(MOVE_RUN, 0.64f);
    }

    void Reset() override
    {
        me->SetDisplayFromModel(0);
        DoCast(me, SPELL_BORER_DRILL_MAIN_AT, true);

        scheduler
            .Schedule(Milliseconds(1000), [this](TaskContext context)
        {
            if (Unit* target = ObjectAccessor::GetUnit(*me, ownerGUID))
            {
                if (target->IsAlive())
                    me->GetMotionMaster()->MoveFollow(target, 0.0f, me->GetAngle(target));
                else if (Creature* owner = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT):ObjectGuid::Empty))
                {
                    // Select new target by owner
                    if (Unit* newTarget = owner->AI()->SelectTarget(SELECT_TARGET_RANDOM, 0, CasterSpecTargetSelector()))
                    {
                        ownerGUID = newTarget->GetGUID();
                        me->GetMotionMaster()->MoveFollow(newTarget, 0.0f, me->GetAngle(newTarget));
                    }
                    else if (Unit* newTarget = owner->AI()->SelectTarget(SELECT_TARGET_RANDOM, 0, 200.0f, true))
                    {
                        ownerGUID = newTarget->GetGUID();
                        me->GetMotionMaster()->MoveFollow(newTarget, 0.0f, me->GetAngle(newTarget));
                    }
                }
            }

            context.Repeat(Milliseconds(500));
        });
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }
};

// Explosive Tar 71950
struct npc_juggernaut_explosive_tar : public ScriptedAI
{
    npc_juggernaut_explosive_tar(Creature* creature) : ScriptedAI(creature) { }

    bool hasDestroyed;

    void Reset() override
    {
        me->SetDisplayFromModel(0);
        DoCast(me, SPELL_EXPLOSIVE_TAR_AT, true);
        DoCast(me, SPELL_EXPLOSIVE_TAR_VISUAL, true);
        hasDestroyed = false;
    }

    void DoAction(int32 actionId) override
    {
        if (actionId == ACTION_TAR_EXPLOSION && !hasDestroyed)
        {
            hasDestroyed = true;
            DoCast(me, SPELL_TAR_EXPLOSION);
            me->DespawnOrUnsummon(1 * IN_MILLISECONDS);
        }
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// Cutter Laser 72026
struct npc_juggernaut_cutter_laser : public ScriptedAI
{
    npc_juggernaut_cutter_laser(Creature* creature) : ScriptedAI(creature) { }

    EventMap events;
    uint32 laserActive;
    ObjectGuid summonerGUID;

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetDisplayFromModel(0);

        if (Creature* juggernaut = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
            juggernaut->AI()->JustSummoned(me);

        laserActive = 0;
        summonerGUID = summoner->GetGUID();
        me->PrepareChanneledCast(me->GetOrientation());

        me->SetSpeed(MOVE_WALK, 0.64f);
        me->SetSpeed(MOVE_RUN, 0.64f);

        if (Unit* owner = ObjectAccessor::GetUnit(*me, summonerGUID))
        {
            DoCast(owner, SPELL_SIEGE_CUTTER_LASER_FIXATE);
            me->ClearUnitState(UNIT_STATE_CASTING);
        }

        events.ScheduleEvent(EVENT_CUTTER_LASER_INIT, 2 * IN_MILLISECONDS);
        me->DespawnOrUnsummon(10 * IN_MILLISECONDS);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        damage = 0;
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == TYPE_CUTTER_LASER)
            return laserActive;

        return 0;
    }

    void UpdateAI(uint32 diff) override 
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId == EVENT_CUTTER_LASER_INIT)
            {
                laserActive = 1;

                if (Unit* target = ObjectAccessor::GetUnit(*me, summonerGUID))
                {
                    if (target->IsAlive())
                        me->GetMotionMaster()->MoveFollow(target, 0.0f, me->GetAngle(target));
                    else if (Creature* owner = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
                    {
                        // Select new target by owner
                        if (Unit* newTarget = owner->AI()->SelectTarget(SELECT_TARGET_RANDOM, 0, CasterSpecTargetSelector()))
                        {
                            DoCast(newTarget, SPELL_SIEGE_CUTTER_LASER_FIXATE);
                            summonerGUID = newTarget->GetGUID();
                            me->GetMotionMaster()->MoveFollow(newTarget, 0.0f, me->GetAngle(newTarget));
                        }
                        else if (Unit* newTarget = owner->AI()->SelectTarget(SELECT_TARGET_RANDOM, 0, 200.0f, true))
                        {
                            DoCast(newTarget, SPELL_SIEGE_CUTTER_LASER_FIXATE);
                            summonerGUID = newTarget->GetGUID();
                            me->GetMotionMaster()->MoveFollow(newTarget, 0.0f, me->GetAngle(newTarget));
                        }
                    }
                }

                events.ScheduleEvent(EVENT_CUTTER_LASER_INIT, 0.5 * IN_MILLISECONDS);
            }
            break;
        }
    }
};

// Sawblade 71469
struct npc_juggernaut_sawblade : public ScriptedAI
{
    npc_juggernaut_sawblade(Creature* creature) : ScriptedAI(creature) { }

    TaskScheduler scheduler;
    ObjectGuid firstTargetGUID;
    ObjectGuid secondTargetGUID;
    bool hasLaunched;

    void DoAction(int32 actionId) override
    {
        if (actionId == ACTION_START_INTRO)
        {
            firstTargetGUID = ObjectGuid::Empty;
            secondTargetGUID = ObjectGuid::Empty;
            hasLaunched = false;

            if (Creature* ironJuggernaut = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
            {
                me->ExitVehicle();

                float z = ironJuggernaut->GetPositionZ();
                me->UpdateAllowedPositionZ(me->GetPositionX(), me->GetPositionY(), z);
                me->GetMotionMaster()->MoveJump(me->GetPositionX(), me->GetPositionY(), z, 25.0f, 25.0f, EVENT_JUMP);
            }
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == TYPE_ALLOW_SAWBLADE_EFF)
            return hasLaunched ? 1 : 0;

        return 0;
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (pointId == EVENT_JUMP)
        {
            me->SetHomePosition(*me);

            scheduler
                .Schedule(Milliseconds(500), [this](TaskContext context)
            {
                hasLaunched = true;
                me->StopMoving();
                me->SetWalk(false);
                me->GetMotionMaster()->Clear();

                // so, first we should select farthest target on our path, next - any near, but too farthest - in this way we`ll get a loop model.
                // Generate path on init
                std::list<Player*> targets, newTargets;
                GetPlayerListInGrid(targets, me, 150.0f); // no selector spell for this

                if (targets.empty()) // just return to hand
                {
                    hasLaunched = false;

                    if (Creature* ironJuggernaut = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
                        ironJuggernaut->CastSpell(ironJuggernaut, SPELL_RICOCHET_REMOVE, true);

                    return;
                }

                targets.sort(Trinity::ObjectDistanceOrderPred(me, false));
                firstTargetGUID = targets.front()->GetGUID();

                if (Player* target = ObjectAccessor::GetPlayer(*me, firstTargetGUID))
                {
                    GetPlayerListInGrid(newTargets, target, 30.0f); // no selector spell for this
                    newTargets.remove_if([=](Player* target) { return target && target->GetGUID() == firstTargetGUID; }); // remove old target from selector

                    if (!newTargets.empty())
                        secondTargetGUID = newTargets.front()->GetGUID();

                    Movement::MoveSplineInit init(me);
                    init.Path().push_back(G3D::Vector3(me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY(), me->GetHomePosition().GetPositionZ()));

                    float z = target->GetPositionZ();
                    me->UpdateAllowedPositionZ(target->GetPositionX(), target->GetPositionY(), z);
                    init.Path().push_back(G3D::Vector3(target->GetPositionX(), target->GetPositionY(), z));

                    if (Player* secondTarget = ObjectAccessor::GetPlayer(*me, secondTargetGUID))
                    {
                        z = secondTarget->GetPositionZ();
                        me->UpdateAllowedPositionZ(secondTarget->GetPositionX(), secondTarget->GetPositionY(), z);
                        init.Path().push_back(G3D::Vector3(secondTarget->GetPositionX(), secondTarget->GetPositionY(), z));

                        init.Launch();

                        scheduler
                            .Schedule(Milliseconds(me->GetSplineDuration()), [this](TaskContext context)
                        {
                            me->StopMoving();
                            me->GetMotionMaster()->MoveTargetedHome();

                            scheduler
                                .Schedule(Milliseconds(me->GetSplineDuration()), [this](TaskContext context)
                            {
                                hasLaunched = false;

                                if (Creature* ironJuggernaut = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
                                    ironJuggernaut->CastSpell(ironJuggernaut, SPELL_RICOCHET_REMOVE, true);
                            });
                        });
                    }
                    else // go home if not found second target
                    {
                        init.Launch();

                        scheduler
                            .Schedule(Milliseconds(me->GetSplineDuration()), [this](TaskContext context)
                        {
                            me->StopMoving();
                            me->GetMotionMaster()->MoveTargetedHome();

                            scheduler
                                .Schedule(Milliseconds(me->GetSplineDuration()), [this](TaskContext context)
                            {
                                hasLaunched = false;

                                if (Creature* ironJuggernaut = ObjectAccessor::GetCreature(*me, me->GetInstanceScript() ? me->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
                                    ironJuggernaut->CastSpell(ironJuggernaut, SPELL_RICOCHET_REMOVE, true);
                            });
                        });
                    }
                }
            });
        }
    }

    void UpdateAI(uint32 diff) override 
    { 
        scheduler.Update(diff);
    }
};

// Scatter Laser 144460
class spell_juggernaut_scatter_laser_init : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_scatter_laser_init);

    void SelectTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([=](WorldObject* target) { return target->GetEntry() != NPC_IJ_TAIL_GUN; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_scatter_laser_init::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// Laser Strike 144456
class spell_juggernaut_laser_strike : public AuraScript
{
    PrepareAuraScript(spell_juggernaut_laser_strike);

    void OnApply(AuraEffect const*, AuraEffectHandleModes)
    {
        if (GetOwner()->ToUnit() && GetOwner()->ToUnit()->GetMap()->Is25ManRaid())
            SetDuration(1500); // 3 ticks in 25 mode

        // Calculate Ticks for Flex Difficulty
        if (GetOwner()->ToUnit() && GetOwner()->ToUnit()->GetInstanceScript() && GetOwner()->ToUnit()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate Duration
            int32 tickAmount = 500; // min 500, max 1500
            uint32 totalPlayersCount = GetOwner()->ToUnit()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 15)
                tickAmount += 500;

            if (totalPlayersCount > 20)
                tickAmount += 500;

            SetDuration(tickAmount);
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_juggernaut_laser_strike::OnApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// Scatter Laser Selector 144458
class spell_juggernaut_scatter_laser_selector : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_scatter_laser_selector);

    std::list<WorldObject*> m_targets, copyTargets;

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector()); // Try not select targets affected by scatter laser if it possible
        targets.remove_if([=](WorldObject* target) { return target && target->ToUnit() && target->ToUnit()->HasAura(SPELL_SCATTER_LASER_EFF); });

        if (targets.size() > 1)
        {
            Trinity::Containers::RandomResizeList(targets, 1);
            copyTargets = targets;
            return;
        }

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        if (targets.size() > 1)
            Trinity::Containers::RandomResizeList(targets, 1);

        copyTargets = targets;
    }

    void CopyTargets(std::list<WorldObject*>&targets)
    {
        targets = copyTargets;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_scatter_laser_selector::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_scatter_laser_selector::CopyTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Mortar Blast Selector 144315
class spell_juggernaut_mortar_blast_selector : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_mortar_blast_selector);

    std::list<WorldObject*> m_targets;

    void HandleOnEffectHit(SpellEffIndex effIdx)
    {
        if (Unit* caster = GetCaster())
            if (Unit* target = GetHitUnit())
                caster->CastSpell(target, GetSpellInfo()->Effects[EFFECT_0].BasePoints, true);
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector());
        targets.remove_if(MeeleSpecTargetSelector());

        if (targets.size() > 1)
        {
            Trinity::Containers::RandomResizeList(targets, 1);
            return;
        }

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        if (targets.size() > 1)
            Trinity::Containers::RandomResizeList(targets, 1);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_juggernaut_mortar_blast_selector::HandleOnEffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_mortar_blast_selector::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Crawler Mine Selector 144673
class spell_juggernaut_crawler_mine_selector : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_crawler_mine_selector);

    std::list<WorldObject*> m_targets;

    void HandleOnEffectHit(SpellEffIndex effIdx)
    {
        if (Unit* caster = GetCaster())
            if (Unit* target = GetHitUnit())
                target->SummonCreature(NPC_CRAWLER_MINE, *caster, TEMPSUMMON_MANUAL_DESPAWN);
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if([=](WorldObject* target) { return target && !target->ToPlayer(); });
        targets.remove_if(TankSpecTargetSelector());
        targets.remove_if(MeeleSpecTargetSelector());

        if (targets.size() > 3)
        {
            Trinity::Containers::RandomResizeList(targets, 3);
            return;
        }

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        targets.remove_if([=](WorldObject* target) { return target && !target->ToPlayer(); });

        if (targets.size() > 3)
            Trinity::Containers::RandomResizeList(targets, 3);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_juggernaut_crawler_mine_selector::HandleOnEffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_crawler_mine_selector::SelectTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// Mortar Blast Init 145407
class spell_juggernaut_mortar_blast_init : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_mortar_blast_init);

    void SelectTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([=](WorldObject* target) { return target->GetEntry() != NPC_IJ_TOP_CANNON; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_mortar_blast_init::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// Cutter Laser Init 145190
class spell_juggernaut_cutter_laser_init : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_cutter_laser_init);

    void SelectTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([=](WorldObject* target) { return target->GetEntry() != NPC_IJ_TAIL_GUN; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_cutter_laser_init::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// Borer Drill Selector 144209
class spell_juggernaut_borer_drill_selector : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_borer_drill_selector);

    std::list<WorldObject*> m_targets;

    void HandleOnEffectHit(SpellEffIndex effIdx)
    {
        if (Unit* caster = GetCaster())
            if (Unit* target = GetHitUnit())
                target->SummonCreature(NPC_BORER_DRILL, *caster, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(13 * IN_MILLISECONDS));
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if([=](WorldObject* target) { return target && !target->ToPlayer(); });
        targets.remove_if(TankSpecTargetSelector());
        targets.remove_if(MeeleSpecTargetSelector());

        uint8 targetsCount = GetCaster()->GetMap()->Is25ManRaid() ? 5 : 3;

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetsCount = 3; // min 3, max 5
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 16)
                targetsCount++;

            if (totalPlayersCount > 21)
                targetsCount++;

            if (targets.size() > targetsCount)
                Trinity::Containers::RandomResizeList(targets, targetsCount); // should be there for flex
        }

        if (targets.size() > targetsCount)
        {
            Trinity::Containers::RandomResizeList(targets, targetsCount);
            return;
        }

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        targets.remove_if([=](WorldObject* target) { return target && !target->ToPlayer(); });

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetsCount = 3; // min 3, max 5
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 16)
                targetsCount++;

            if (totalPlayersCount > 21)
                targetsCount++;

            if (targets.size() > targetsCount)
                Trinity::Containers::RandomResizeList(targets, targetsCount); // should be there for flex
        }

        if (targets.size() > targetsCount)
            Trinity::Containers::RandomResizeList(targets, targetsCount);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_juggernaut_borer_drill_selector::HandleOnEffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_borer_drill_selector::SelectTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// Demolisher Cannons Selector 144198
class spell_juggernaut_demolisher_cannons_selector : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_demolisher_cannons_selector);

    std::list<WorldObject*> m_targets;

    void HandleOnEffectHit(SpellEffIndex effIdx)
    {
        if (Unit* caster = GetCaster())
            if (Unit* target = GetHitUnit())
                caster->CastSpell(target, GetSpellInfo()->Effects[EFFECT_0].BasePoints, true);
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if(TankSpecTargetSelector());
        targets.remove_if(MeeleSpecTargetSelector());

        uint8 targetsCount = GetCaster()->GetMap()->Is25ManRaid() ? 5 : 3;

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetsCount = 3; // min 3, max 5
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 16)
                targetsCount++;

            if (totalPlayersCount > 21)
                targetsCount++;

            if (targets.size() > targetsCount)
                Trinity::Containers::RandomResizeList(targets, targetsCount); // should be there for flex
        }

        if (targets.size() > targetsCount)
        {
            Trinity::Containers::RandomResizeList(targets, targetsCount);
            return;
        }

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        if (GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetData(DATA_FLEX))
        {
            // Calculate TargetsCount
            targetsCount = 3; // min 3, max 5
            uint32 totalPlayersCount = GetCaster()->GetInstanceScript()->instance->GetPlayersCountExceptGMs();

            if (totalPlayersCount > 16)
                targetsCount++;

            if (totalPlayersCount > 21)
                targetsCount++;

            if (targets.size() > targetsCount)
                Trinity::Containers::RandomResizeList(targets, targetsCount); // should be there for flex
        }

        if (targets.size() > targetsCount)
            Trinity::Containers::RandomResizeList(targets, targetsCount);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_juggernaut_demolisher_cannons_selector::HandleOnEffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_demolisher_cannons_selector::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Explosive Tar 144492 �
class spell_juggernaut_explosive_tar : public AuraScript
{
    PrepareAuraScript(spell_juggernaut_explosive_tar);

    void OnTrigger(AuraEffect const* /*aurEff*/)
    {
        if (Unit* owner = GetOwner()->ToUnit())
        {
            float dist = 95.0f;

            if (Player* farthestTarget = GetFarthestPlayerInArea(owner, 200.0f))
            {
                dist = owner->GetExactDist2d(farthestTarget) + 5.0f;

                if (dist > 95.0f) // not more
                    dist = 95.0f;
                else if (dist < 25.0f) // not lower
                    dist = 25.0f;
            }

            for (uint8 i = 0; i < 5; i++)
            {
                GetNearTarPoint(owner, m_pos, dist);
                owner->CastSpell(m_pos.GetPositionX(), m_pos.GetPositionY(), m_pos.GetPositionZ(), SPELL_EXPLOSIVE_TAR_MISSLE, true);
            }
        }
    }

    private:
        Position m_pos;

        void GetNearTarPoint(Unit* caster, Position &pos, float distance) const
        {
            // angle to face `obj` to `this`
            float angle = frand(0.0f, 2 * M_PI);
            float new_dist = frand(12.0f, distance);

            float rand_x = caster->GetPositionX() + new_dist * std::cos(angle);
            float rand_y = caster->GetPositionY() + new_dist * std::sin(angle);
            float rand_z = caster->GetPositionZ();

            Trinity::NormalizeMapCoord(rand_x);
            Trinity::NormalizeMapCoord(rand_y);
            caster->UpdateGroundPositionZ(rand_x, rand_y, rand_z);
            pos.Relocate(rand_x, rand_y, rand_z, caster->GetOrientation());
        }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_juggernaut_explosive_tar::OnTrigger, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// Cutter Laser Script 144575
class spell_juggernaut_cutter_laser_script : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_cutter_laser_script);

    void HandleOnEffectHit(SpellEffIndex effIdx)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_SIEGE_CUTTER_LASER, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_juggernaut_cutter_laser_script::HandleOnEffectHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Cutter Laser Selector 144573
class spell_juggernaut_cutter_laser_selector : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_cutter_laser_selector);

    std::list<WorldObject*> m_targets;

    void HandleOnEffectHit(SpellEffIndex effIdx)
    {
        if (Unit* caster = GetCaster())
            if (Unit* target = GetHitUnit())
                if (Creature* beam = target->SummonCreature(NPC_CUTTER_LASER, *target, TEMPSUMMON_MANUAL_DESPAWN))
                    caster->CastSpell(beam, GetSpellInfo()->Effects[EFFECT_0].BasePoints);
    }

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        m_targets = targets;

        targets.remove_if([=](WorldObject* target) { return target && !target->ToPlayer(); });
        targets.remove_if(TankSpecTargetSelector());
        targets.remove_if(MeeleSpecTargetSelector());

        if (targets.size() > 1)
        {
            Trinity::Containers::RandomResizeList(targets, 1);
            return;
        }

        targets.clear();

        for (auto&& itr : m_targets)
            targets.push_back(itr);

        targets.remove_if([=](WorldObject* target) { return target && !target->ToPlayer(); });

        if (targets.size() > 1)
            Trinity::Containers::RandomResizeList(targets, 1);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_juggernaut_cutter_laser_selector::HandleOnEffectHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_cutter_laser_selector::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// Detonation Sequence 144718
class spell_juggernaut_detonation_sequence : public AuraScript
{
    PrepareAuraScript(spell_juggernaut_detonation_sequence);

    void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* owner = GetOwner()->ToCreature())
        {
            if (aurEff->GetBase()->GetDuration() > 0)
                return;

            if (Creature* explosionTarget = ObjectAccessor::GetCreature(*owner, owner->AI()->GetGUID()))
            {
                explosionTarget->CastSpell(explosionTarget, SPELL_CRAWLER_MINE_BLAST, true);
                explosionTarget->DespawnOrUnsummon(1 * IN_MILLISECONDS);

                owner->DespawnOrUnsummon(1 * IN_MILLISECONDS);
            }
        }
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_juggernaut_detonation_sequence::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// Explosive Tar Summon 144497
class spell_juggernaut_explosive_tar_summon : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_explosive_tar_summon);

    void HandleEffectHitTarget(SpellEffIndex eff_idx)
    {
        if (GetCaster() && GetCaster()->GetInstanceScript() && GetCaster()->GetInstanceScript()->GetBossState(DATA_IRON_JUGGERNAUT) != IN_PROGRESS)
            PreventHitEffect(eff_idx);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_juggernaut_explosive_tar_summon::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

// Ricochet Launcher 144356
class spell_juggernaut_ricochet_launch : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_ricochet_launch);

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        targets.remove_if([=](WorldObject* target) { return target->GetEntry() != NPC_IJ_SAWBLADE; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_ricochet_launch::SelectTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// Ricochet Transform 149501
class spell_juggernaut_ricochet_transform : public AuraScript
{
    PrepareAuraScript(spell_juggernaut_ricochet_transform);

    void OnApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* owner = GetOwner()->ToCreature())
        {
            owner->CastSpell(owner, SPELL_RICOCHET_AT, true);
            owner->SetObjectScale(0.5f);
            owner->AI()->DoAction(ACTION_START_INTRO);
        }
    }

    void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* owner = GetOwner()->ToCreature())
        {
            owner->SetObjectScale(1.0f);
            owner->RemoveAurasDueToSpell(SPELL_RICOCHET_AT);

            if (Creature* juggernaut = ObjectAccessor::GetCreature(*owner, owner->GetInstanceScript() ? owner->GetInstanceScript()->GetGuidData(DATA_IRON_JUGGERNAUT) : ObjectGuid::Empty))
                owner->EnterVehicle(juggernaut, 1);
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_juggernaut_ricochet_transform::OnApply, EFFECT_0, SPELL_AURA_TRANSFORM, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_juggernaut_ricochet_transform::OnRemove, EFFECT_0, SPELL_AURA_TRANSFORM, AURA_EFFECT_HANDLE_REAL);
    }
};

// Ricochet Remove 149502
class spell_juggernaut_ricochet_remove : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_ricochet_remove);

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        targets.remove_if([=](WorldObject* target) { return target->GetEntry() != NPC_IJ_SAWBLADE; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_ricochet_remove::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// Mortar Barrage Launcher 144555
class spell_juggernaut_mortar_barrage_launcher : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_mortar_barrage_launcher);

    void SelectTargets(std::list<WorldObject*>&targets)
    {
        targets.remove_if([=](WorldObject* target) { return target->GetEntry() != NPC_IJ_CANNON_1 && target->GetEntry() != NPC_IJ_CANNON_2 && target->GetEntry() != NPC_IJ_TOP_CANNON; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_mortar_barrage_launcher::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// Mortar Barrage Triggering 144554
class spell_juggernaut_mortar_barrage_triggering : public AuraScript
{
    PrepareAuraScript(spell_juggernaut_mortar_barrage_triggering);

    void OnTrigger(AuraEffect const* /*aurEff*/)
    {
        if (Unit* owner = GetOwner()->ToUnit())
        {
            float dist = 65.0f;

            if (Player* farthestTarget = GetFarthestPlayerInArea(owner, 200.0f))
            {
                dist = owner->GetExactDist2d(farthestTarget) + 5.0f;

                if (dist > 65.0f) // not more
                    dist = 65.0f;
                else if (dist < 25.0f) // not lower
                    dist = 25.0f;
            }

            GetNearTarPoint(owner, m_pos, dist);
            owner->CastSpell(m_pos.GetPositionX(), m_pos.GetPositionY(), m_pos.GetPositionZ(), SPELL_MORTAR_BARRAGE_MISSLE, true);
        }
    }

    private:
        Position m_pos;

        void GetNearTarPoint(Unit* caster, Position &pos, float distance) const
        {
            // angle to face `obj` to `this`
            float angle = frand(0.0f, 2 * M_PI);
            float new_dist = frand(12.0f, distance);

            float rand_x = caster->GetPositionX() + new_dist * std::cos(angle);
            float rand_y = caster->GetPositionY() + new_dist * std::sin(angle);
            float rand_z = caster->GetPositionZ();

            Trinity::NormalizeMapCoord(rand_x);
            Trinity::NormalizeMapCoord(rand_y);
            caster->UpdateGroundPositionZ(rand_x, rand_y, rand_z);
            pos.Relocate(rand_x, rand_y, rand_z, caster->GetOrientation());
        }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_juggernaut_mortar_barrage_triggering::OnTrigger, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// Seismic Activity Eff 144484
class spell_juggernaut_seismic_activity_eff : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_seismic_activity_eff);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([=](WorldObject* target) { return target && target->GetTypeId() != TYPEID_PLAYER; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_seismic_activity_eff::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Shock Pulse 144485
class spell_juggernaut_shock_pulse : public SpellScript
{
    PrepareSpellScript(spell_juggernaut_shock_pulse);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([=](WorldObject* target) { return target && target->GetTypeId() != TYPEID_PLAYER; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_shock_pulse::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_juggernaut_shock_pulse::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 1110. Summoned by 144221, 144220 - Borer Drill
class sat_borer_drill : public IAreaTriggerAura
{
    bool CheckTriggering(WorldObject* triggering) override
    {
        return triggering && triggering->ToPlayer() && triggering->ToPlayer()->IsAlive();
    }

    void OnTriggeringApply(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            if (!itr->HasAura(SPELL_BORER_DRILL_EFF))
                itr->CastSpell(itr, SPELL_BORER_DRILL_EFF, true);
    }

    void OnTriggeringRemove(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            itr->RemoveAurasDueToSpell(SPELL_BORER_DRILL_EFF);
    }
};

// 1083. Summoned by 144525 - Explosive Tar
class sat_explosive_tar : public IAreaTriggerAura
{
    bool CheckTriggering(WorldObject* triggering) override
    {
        return triggering && triggering->ToPlayer() && triggering->ToPlayer()->IsAlive();
    }

    void OnTriggeringApply(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            if (Unit* caster = GetCaster())
                caster->CastSpell(itr, SPELL_EXPLOSIVE_TAR_EFF, true);
    }

    void OnTriggeringRemove(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            itr->RemoveAurasDueToSpell(SPELL_EXPLOSIVE_TAR_EFF);
    }
};

// 1097. Summoned by 144576 - Cutter Laser
class sat_cutter_laser : public IAreaTriggerAura
{
    bool CheckTriggering(WorldObject* triggering) override
    {
        return triggering && (triggering->ToPlayer() && triggering->ToPlayer()->IsAlive() || triggering->ToCreature() && (triggering->ToCreature()->GetEntry() == NPC_EXPLOSIVE_TAR || triggering->ToCreature()->GetEntry() == NPC_CRAWLER_MINE))
            && GetTarget() && GetTarget()->ToCreature() && GetTarget()->ToCreature()->AI()->GetData(TYPE_CUTTER_LASER);
    }

    void OnTriggeringApply(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
        {
            if (Unit* caster = GetCaster())
                caster->CastSpell(itr, SPELL_SIEGE_CUTTER_LASER_EFF, true);
        }
        else if (Creature* itr = triggering->ToCreature())
            itr->AI()->DoAction(ACTION_TAR_EXPLOSION);
    }

    void OnTriggeringRemove(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            itr->RemoveAurasDueToSpell(SPELL_SIEGE_CUTTER_LASER_EFF);
    }
};

// 1065. Summoned by 144375 - Ricochet
class sat_ricochet : public IAreaTriggerAura
{
    void OnInit() override
    {
        GetAreaTrigger()->AttachToTarget();
    }

    bool CheckTriggering(WorldObject* triggering) override
    {
        return triggering && triggering->ToPlayer() && triggering->ToPlayer()->IsAlive() && GetCaster() && GetCaster()->ToCreature() && GetCaster()->ToCreature()->AI()->GetData(TYPE_ALLOW_SAWBLADE_EFF);
    }

    void OnTriggeringApply(WorldObject* triggering) override
    {
        if (Player* itr = triggering->ToPlayer())
            itr->CastSpell(itr, SPELL_RICOCHET_EFF, true);
    }
};

void AddSC_iron_juggernaut()
{
    new boss_iron_juggernaut();
    new juggernaut_mine_player();
    new juggernaut_mine_damage();
    new creature_script<npc_juggernaut_volatile_mine>("npc_juggernaut_volatile_mine");
    new spell_script<spell_juggernaut_drop_volatile_mine>("spell_juggernaut_drop_volatile_mine");
    new spell_script<spell_juggernaut_pick_up_volatile_mine>("spell_juggernaut_pick_up_volatile_mine");
    new creature_script<npc_crawler_mine>("npc_crawler_mine");
    new creature_script<npc_borer_drill>("npc_borer_drill");
    new creature_script<npc_juggernaut_explosive_tar>("npc_juggernaut_explosive_tar");
    new creature_script<npc_juggernaut_cutter_laser>("npc_juggernaut_cutter_laser");
    new creature_script<npc_juggernaut_crawler_mine_clicker>("npc_juggernaut_crawler_mine_clicker");
    new creature_script<npc_juggernaut_sawblade>("npc_juggernaut_sawblade");

    new spell_script<spell_juggernaut_scatter_laser_init>("spell_juggernaut_scatter_laser_init");
    new aura_script<spell_juggernaut_laser_strike>("spell_juggernaut_laser_strike");
    new spell_script<spell_juggernaut_scatter_laser_selector>("spell_juggernaut_scatter_laser_selector");
    new spell_script<spell_juggernaut_mortar_blast_selector>("spell_juggernaut_mortar_blast_selector");
    new spell_script<spell_juggernaut_crawler_mine_selector>("spell_juggernaut_crawler_mine_selector");
    new spell_script<spell_juggernaut_mortar_blast_init>("spell_juggernaut_mortar_blast_init");
    new spell_script<spell_juggernaut_cutter_laser_init>("spell_juggernaut_cutter_laser_init");
    new spell_script<spell_juggernaut_borer_drill_selector>("spell_juggernaut_borer_drill_selector");
    new spell_script<spell_juggernaut_demolisher_cannons_selector>("spell_juggernaut_demolisher_cannons_selector");
    new aura_script<spell_juggernaut_explosive_tar>("spell_juggernaut_explosive_tar");
    new spell_script<spell_juggernaut_cutter_laser_script>("spell_juggernaut_cutter_laser_script");
    new spell_script<spell_juggernaut_cutter_laser_selector>("spell_juggernaut_cutter_laser_selector");
    new aura_script<spell_juggernaut_detonation_sequence>("spell_juggernaut_detonation_sequence");
    new spell_script<spell_juggernaut_explosive_tar_summon>("spell_juggernaut_explosive_tar_summon");
    new spell_script<spell_juggernaut_ricochet_launch>("spell_juggernaut_ricochet_launch");
    new aura_script<spell_juggernaut_ricochet_transform>("spell_juggernaut_ricochet_transform");
    new spell_script<spell_juggernaut_ricochet_remove>("spell_juggernaut_ricochet_remove");
    new spell_script<spell_juggernaut_mortar_barrage_launcher>("spell_juggernaut_mortar_barrage_launcher");
    new aura_script<spell_juggernaut_mortar_barrage_triggering>("spell_juggernaut_mortar_barrage_triggering");
    new spell_script<spell_juggernaut_seismic_activity_eff>("spell_juggernaut_seismic_activity_eff");
    new spell_script<spell_juggernaut_shock_pulse>("spell_juggernaut_shock_pulse");
    new atrigger_script<sat_borer_drill>("sat_borer_drill");
    new atrigger_script<sat_explosive_tar>("sat_explosive_tar");
    new atrigger_script<sat_cutter_laser>("sat_cutter_laser");
    new atrigger_script<sat_ricochet>("sat_ricochet");
}
