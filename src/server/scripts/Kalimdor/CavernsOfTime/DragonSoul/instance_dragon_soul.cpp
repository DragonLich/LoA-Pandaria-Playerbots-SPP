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

#include "ScriptPCH.h"
#include "dragon_soul.h"
#include "DBCStores.h"
#include "Group.h"
#include "LFGMgr.h"
#include "LFGQueue.h"
#include "ObjectMgr.h"
#include <array>
#include <set>

#define MAX_ENCOUNTER 8

namespace
{
    enum WyrmrestOpening
    {
        NPC_LORD_AFRASASTRASZ      = 55476,
        NPC_IMAGE_OF_TYRYGOSA      = 57684,
        NPC_ANCIENT_WATER_LORD     = 57160,
        NPC_EARTHEN_DESTROYER      = 57158,
        NPC_EARTHEN_SOLDIER        = 57159,
        NPC_TWILIGHT_SIEGE_CAPTAIN = 57280,
        NPC_TWILIGHT_SIEGE_BREAKER = 57233,
        NPC_TWILIGHT_SIEGE_BREAKER_2 = 57259,
        NPC_WYRMREST_DEFENDER      = 57334,
        NPC_WYRMREST_DEFENDER_2    = 57348,
        NPC_WYRMREST_DEFENDER_DRAGONBLIGHT = 27629,

        EVENT_POSITION_COMMANDER   = 1,
        EVENT_SHOW_TYRYGOSA        = 2,
        EVENT_TYRYGOSA_WARNING     = 3,
        EVENT_COMMANDER_ADVANCE    = 4,
        EVENT_COMMANDER_VICTORY    = 5,
        EVENT_COMMANDER_READY      = 6,
        EVENT_CLEAR_OPENING_TRASH  = 7,
        GROUP_OPENING_DIALOGUE     = 1,

        SAY_MORCHOK_THREAT         = 70,
        SAY_COMMANDER_ATTACK       = 70,
        SAY_COMMANDER_ADVANCE      = 71,
        SAY_COMMANDER_VICTORY      = 72,
        SAY_TYRYGOSA_BREACH        = 70,
        SAY_TYRYGOSA_WARNING       = 71,
        TEXT_COMMANDER_BRIEFING     = 56581,
    };

    constexpr std::array<uint32, 2> WyrmrestDefenderEntries = { NPC_WYRMREST_DEFENDER, NPC_WYRMREST_DEFENDER_2 };
    constexpr uint8 SoloUltraxionDrakes = 4;
    constexpr uint32 SoloUltraxionDrakeInterval = 6000;

    uint32 GetSoloKillAchievement(uint32 encounter)
    {
        switch (encounter)
        {
            case DATA_ZONOZZ:  return 6128; // Ping Pong Champion
            case DATA_HAGARA:  return 6175; // Holding Hands
            case DATA_MADNESS: return 6180; // Chromatic Champion
            default:           return 0;
        }
    }

    bool IsWyrmrestOpeningTrash(uint32 entry)
    {
        switch (entry)
        {
            case NPC_ANCIENT_WATER_LORD:
            case NPC_EARTHEN_DESTROYER:
            case NPC_EARTHEN_SOLDIER:
            case NPC_TWILIGHT_SIEGE_CAPTAIN:
            case NPC_TWILIGHT_SIEGE_BREAKER:
            case NPC_TWILIGHT_SIEGE_BREAKER_2:
                return true;
            default:
                return false;
        }
    }
}

const uint32 twilightAssaultStalkerDbGuidsH[7][8] =
{
    { 344491, 344492, 344493, 344490, 344494, 0                 },
    { 344532, 344533, 344534, 344531, 344535, 0                 },
    { 344537, 344538, 344539, 344536, 344540, 0                 },
    { 344529, 344468, 344526, 344527, 344524, 344528, 344530, 0 },
    { 344423, 344419, 344420, 344421, 344418, 344422, 344424, 0 },
    { 344547, 344542, 344543, 344544, 344541, 344545, 344546, 0 },
    { 344501, 344496, 344497, 344498, 344495, 344499, 344500, 0 },
};

const uint32 twilightAssaultStalkerDbGuidsV[5][10] =
{
    { 344473, 344472, 344471, 344467, 344525, 344470, 344469, 344466, 344474, 0},
    { 344482, 344481, 344480, 344476, 344477, 344479, 344478, 344475, 344483, 0},
    { 344433, 344432, 344431, 344427, 344428, 344430, 344429, 344426, 344434, 0},
    { 344464, 344463, 344462, 344458, 344459, 344461, 344460, 344457, 344465, 0},
    { 344455, 344454, 344453, 344449, 344450, 344452, 344451, 344448, 344456, 0},
};

class instance_dragon_soul : public InstanceMapScript
{
    public:
        instance_dragon_soul() : InstanceMapScript("instance_dragon_soul", 967) { }

        struct instance_dragon_soul_InstanceMapScript : public InstanceScript, public instance_dragon_soul_trash_accessor
        {
            instance_dragon_soul_InstanceMapScript(Map* map, bool lfr) : InstanceScript(map)
            {
                SetBossNumber(MAX_ENCOUNTER);

                uiMorchokGUID = ObjectGuid::Empty;
                uiKohcromGUID = ObjectGuid::Empty;
                uiYorsahjGUID = ObjectGuid::Empty;
                uiZonozzGUID = ObjectGuid::Empty;
                uiHagaraGUID = ObjectGuid::Empty;
                uiUltraxionGUID = ObjectGuid::Empty;
                uiBlackhornGUID = ObjectGuid::Empty;
                uiAllianceShipGUID = ObjectGuid::Empty;
                uiAllianceShipFirstGUID = ObjectGuid::Empty;
                uiHordeShipGUID = ObjectGuid::Empty;
                uiSwayzeGUID = ObjectGuid::Empty;
                uiReevsGUID = ObjectGuid::Empty;
                // teleports
                uiWyrmrestBaseFromSummitGUID = ObjectGuid::Empty;
                uiWyrmrestBaseFromGunshipGUID = ObjectGuid::Empty;
                uiWyrmrestBaseFromMaelstormGUID = ObjectGuid::Empty;
                uiWyrmrestSummitGUID = ObjectGuid::Empty;
                uiEyeofEternityGUID = ObjectGuid::Empty;
                uiDeckGUID = ObjectGuid::Empty;
                uiMaelstormGUID = ObjectGuid::Empty;
                uiDeathwingGUID = ObjectGuid::Empty;
                uiAlexstraszaDragonGUID = ObjectGuid::Empty;
                uiNozdormuDragonGUID = ObjectGuid::Empty;
                uiYseraDragonGUID = ObjectGuid::Empty;
                uiKalecgosDragonGUID = ObjectGuid::Empty;
                uiThrall2GUID = ObjectGuid::Empty;

                memset(uiLesserCacheofTheAspects, 0, sizeof(uiLesserCacheofTheAspects));
                memset(uiBackPlates, 0, sizeof(uiBackPlates));
                memset(uiGreaterCacheofTheAspects, 0, sizeof(uiGreaterCacheofTheAspects));
                memset(uiElementiumFragment, 0, sizeof(uiGreaterCacheofTheAspects));

                memset(twilightAssaultStalkerGuidsH, 0, sizeof(twilightAssaultStalkerGuidsH));
                memset(twilightAssaultStalkerGuidsV, 0, sizeof(twilightAssaultStalkerGuidsV));
                memset(twilightAssaultLanesUsedH, 0, sizeof(twilightAssaultLanesUsedH));
                memset(twilightAssaultLanesUsedV, 0, sizeof(twilightAssaultLanesUsedV));

                uiNethestraszGUID = ObjectGuid::Empty;
                uiOpenPortalEvent = ObjectGuid::Empty;
                bHagaraEvent = 0;
                uiThrallEvent = ObjectGuid::Empty;
                uiDragonSoulEvent = 0;
                uiUltraxionTrash = 0;
                uiDragonsCount = 0;
                uiDeathwingEvent = ObjectGuid::Empty;
                uiDelayedChestData = 0;

                isLfr = lfr;
                lfrSectionFound = false;
                isFallOfDeathwing = false;
            }

            void OnPlayerEnter(Player* player) override
            {
                if (!player->IsGameMaster())
                    for (ObjectGuid& soloPlayer : _soloAchievementPlayers)
                        if (soloPlayer && soloPlayer != player->GetGUID())
                            soloPlayer = ObjectGuid::Empty;

                if (UsesWyrmrestOpening())
                    _openingEvents.RescheduleEvent(EVENT_POSITION_COMMANDER, 200);

                if (!uiTeamInInstance)
                    uiTeamInInstance = player->GetTeam();
                if (isLfr && !lfrSectionFound)
                {
                    lfrSectionFound = true;
                    Group* group = player->GetGroup();
                    if (!group)
                        return;
                    if (group->isLFGGroup())
                        isFallOfDeathwing = sLFGMgr->GetDungeon(group->GetGUID()) == 417;

                    if (isFallOfDeathwing)
                    {
                        if (Creature* boss = instance->GetCreature(uiMorchokGUID))
                            boss->DespawnOrUnsummon();
                        if (Creature* boss = instance->GetCreature(uiZonozzGUID))
                            boss->DespawnOrUnsummon();
                        if (Creature* boss = instance->GetCreature(uiYorsahjGUID))
                            boss->DespawnOrUnsummon();
                        if (Creature* boss = instance->GetCreature(uiHagaraGUID))
                            boss->DespawnOrUnsummon();
                        SetBossState(DATA_MORCHOK, DONE);
                        SetBossState(DATA_ZONOZZ, DONE);
                        SetBossState(DATA_YORSAHJ, DONE);
                        SetBossState(DATA_HAGARA, DONE);
                        uiOpenPortalEvent = ObjectGuid(uint64(DONE));
                    }
                }
                if (GetBossState(DATA_MADNESS) == DONE && player->GetAreaId() == 5893)
                    player->AddAura(SPELL_CALM_MAELSTROM_SKYBOX, player);
            }

            void OnMovieEnded(Player* player) override
            {
                if (!player->isDead() && !player->HasAura(SPELL_PARACHUTE) && (GetBossState(DATA_SPINE) == IN_PROGRESS || GetBossState(DATA_SPINE) == DONE) && (GetBossState(DATA_MADNESS) != DONE))
                    player->CastSpell(player, SPELL_PARACHUTE, true);
            }

            void OnCreatureCreate(Creature* creature) override
            {
                if (isLfr && !lfrSectionFound)
                {
                    Map::PlayerList const &players = instance->GetPlayers();
                    if (!players.isEmpty())
                        if (Player* player = players.begin()->GetSource())
                            OnPlayerEnter(player);
                }

                if (isLfr)
                {
                    uint32 entry = creature->GetEntry();
                    if (isFallOfDeathwing)
                    {
                        if (entry == NPC_MORCHOK || entry == NPC_ZONOZZ || entry == NPC_YORSAHJ || entry == NPC_HAGARA)
                        {
                            creature->DespawnOrUnsummon();
                            return;
                        }
                    }
                    else
                    {
                        if (entry == NPC_ULTRAXION || entry == NPC_BLACKHORN || entry == NPC_SKY_CAPTAIN_SWAYZE || entry == NPC_KAANU_REEVS)
                        {
                            creature->DespawnOrUnsummon();
                            return;
                        }
                    }
                }

                if (UsesWyrmrestOpening() && IsWyrmrestOpeningTrash(creature->GetEntry()))
                {
                    _openingTrashGuids.insert(creature->GetGUID());
                    if (GetBossState(DATA_MORCHOK) == DONE && !_openingEvents.GetNextEventTime(EVENT_CLEAR_OPENING_TRASH))
                        _openingEvents.ScheduleEvent(EVENT_CLEAR_OPENING_TRASH, 1);
                }

                switch (creature->GetEntry())
                {
                    case NPC_LORD_AFRASASTRASZ:
                        if (!UsesWyrmrestOpening())
                            break;

                        if (Creature* previous = instance->GetCreature(_commanderGuid))
                        {
                            if (creature->IsSummon() || !previous->IsSummon())
                                break;
                            previous->DespawnOrUnsummon();
                        }

                        _commanderGuid = creature->GetGUID();
                        creature->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
                        creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                        creature->SetVisible(true);
                        break;
                    case NPC_MORCHOK:
                        uiMorchokGUID = creature->GetGUID();
                        break;
                    case NPC_KOHCROM:
                        uiKohcromGUID = creature->GetGUID();
                        break;
                    case NPC_YORSAHJ:
                        uiYorsahjGUID = creature->GetGUID();
                        break;
                    case NPC_ZONOZZ:
                        uiZonozzGUID = creature->GetGUID();
                        break;
                    case NPC_HAGARA:
                        uiHagaraGUID = creature->GetGUID();
                        break;
                    case NPC_ULTRAXION:
                        uiUltraxionGUID = creature->GetGUID();
                        break;
                    case NPC_BLACKHORN:
                        uiBlackhornGUID = creature->GetGUID();
                        break;
                    case NPC_SKY_CAPTAIN_SWAYZE:
                    case NPC_KAANU_REEVS:
                    {
                        bool const isCaptain = creature->GetEntry() == NPC_SKY_CAPTAIN_SWAYZE;
                        if (creature->GetPositionZ() > 200.0f)
                        {
                            // The Ultraxion outro and Thrall's load path can both create the summit crew.
                            ObjectGuid& crewGuid = isCaptain ? uiSwayzeGUID : uiReevsGUID;
                            if (Creature* crew = instance->GetCreature(crewGuid); crew && crew != creature && crew->IsAlive())
                            {
                                creature->SetVisible(false);
                                creature->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                                creature->DespawnOrUnsummon(1);
                                return;
                            }
                            crewGuid = creature->GetGUID();
                        }
                        if (isCaptain && GetBossState(DATA_BLACKHORN) == DONE)
                            creature->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        break;
                    }
                    case NPC_TWILIGHT_ASSAULTER_1:
                    case NPC_TWILIGHT_ASSAULTER_2:
                    case NPC_TWILIGHT_ASSAULTER_3:
                    case NPC_TWILIGHT_ASSAULTER_4:
                        assaultersGUIDs.push_back(creature->GetGUID());
                        if (creature->isDead())
                            creature->Respawn();
                        break;
                    case NPC_DEATHWING_EVENT:
                        // A late grid load must not replace the actor already on stage.
                        if (Creature* actor = instance->GetCreature(uiDeathwingEvent); !actor || !actor->IsVisible())
                            uiDeathwingEvent = creature->GetGUID();
                        break;
                    case NPC_THRALL_1:
                        uiThrallEvent = creature->GetGUID();
                        creature->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        if (GetBossState(DATA_ULTRAXION) == DONE)
                        {
                            creature->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                            creature->SummonCreature(NPC_SKY_CAPTAIN_SWAYZE, customPos[1], TEMPSUMMON_MANUAL_DESPAWN, 0ms);
                            creature->SummonCreature(NPC_KAANU_REEVS, customPos[2], TEMPSUMMON_MANUAL_DESPAWN, 0ms);
                        }
                        else if (GetBossState(DATA_HAGARA) == DONE &&
                            (uiUltraxionTrash == NOT_STARTED || uiUltraxionTrash == FAIL))
                            creature->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        break;
                    case NPC_TWILIGHT_ASSAULTER_STALKER:
                    {
                        for (uint8 row = 0; row < 7; ++row)
                        {
                            for (uint8 col = 0; col < 8; ++col)
                            {
                                if (!twilightAssaultStalkerDbGuidsH[row][col])
                                    break;
                                if (twilightAssaultStalkerDbGuidsH[row][col] == creature->GetDBTableGUIDLow())
                                {
                                    twilightAssaultStalkerGuidsH[row][col] = creature->GetGUID();
                                    return;
                                }
                            }
                        }
                        for (uint8 col = 0; col < 5; ++col)
                        {
                            for (uint8 row = 0; row < 10; ++row)
                            {
                                if (!twilightAssaultStalkerDbGuidsV[col][row])
                                    break;
                                if (twilightAssaultStalkerDbGuidsV[col][row] == creature->GetDBTableGUIDLow())
                                {
                                    twilightAssaultStalkerGuidsV[col][row] = creature->GetGUID();
                                    return;
                                }
                            }
                        }
                        TC_LOG_ERROR("scripts", "instance_dragon_soul: NPC_TWILIGHT_ASSAULTER_STALKER of unknown DB GUID was spawned: %u", creature->GetDBTableGUIDLow());
                        break;
                    }
                    case NPC_EIENDORMI:
                    case NPC_VALEERA:
                        dragonstaxiGUIDs.push_back(creature->GetGUID());
                        creature->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_SPELLCLICK);
                        if (GetBossState(DATA_MORCHOK) == DONE)
                            creature->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_SPELLCLICK);
                        break;
                    case NPC_NETHESTRASZ:
                        uiNethestraszGUID = creature->GetGUID();
                        creature->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_SPELLCLICK);
                        if ((GetBossState(DATA_YORSAHJ) == DONE) && (GetBossState(DATA_ZONOZZ) == DONE))
                            creature->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_SPELLCLICK);
                        break;
                    case NPC_THRALL_2:
                        uiThrall2GUID = creature->GetGUID();
                        break;
                    // teleports hardcoding
                    case NPC_TRAVEL_TO_WYRMREST_BASE:
                        if (creature->GetPositionZ() < 50)
                        {
                            uiWyrmrestBaseFromMaelstormGUID = creature->GetGUID();
                            maelstormteleGUIDs.push_back(creature->GetGUID());
                            SetPortalState(creature, GetBossState(DATA_SPINE) == DONE);
                        }
                        else if (creature->GetPositionZ() < 100)
                        {
                            startportalsGUIDs.push_back(creature->GetGUID());
                            SetPortalState(creature, GetBossState(DATA_MORCHOK) == DONE);
                        }
                        else if (creature->GetPositionZ() < 200)
                        {
                            uiWyrmrestBaseFromGunshipGUID = creature->GetGUID();
                            SetPortalState(creature, GetBossState(DATA_ULTRAXION) == DONE);
                        }
                        else
                        {
                            uiWyrmrestBaseFromSummitGUID = creature->GetGUID();
                            SetPortalState(creature, (GetBossState(DATA_YORSAHJ) == DONE && GetBossState(DATA_ZONOZZ) == DONE));
                        }
                        teleportGUIDs.push_back(creature->GetGUID());
                        break;
                    case NPC_DEATHWING:
                        uiDeathwingGUID = creature->GetGUID();
                        break;
                    case NPC_ALEXSTRASZA_DRAGON:
                        uiAlexstraszaDragonGUID = creature->GetGUID();
                        break;
                    case NPC_NOZDORMU_DRAGON:
                        uiNozdormuDragonGUID = creature->GetGUID();
                        break;
                    case NPC_YSERA_DRAGON:
                        uiYseraDragonGUID = creature->GetGUID();
                        break;
                    case NPC_KALECGOS_DRAGON:
                        uiKalecgosDragonGUID = creature->GetGUID();
                        break;
                    case NPC_TRAVEL_TO_WYRMREST_TEMPLE:
                        SetPortalState(creature, GetBossState(DATA_MORCHOK) == DONE);
                        startportalsGUIDs.push_back(creature->GetGUID());
                        teleportGUIDs.push_back(creature->GetGUID());
                        break;
                    case NPC_TRAVEL_TO_WYRMREST_SUMMIT:
                        uiWyrmrestSummitGUID = creature->GetGUID();
                        wyrmrestsummitGUIDs.push_back(creature->GetGUID());
                        teleportGUIDs.push_back(creature->GetGUID());
                        SetPortalState(creature, (GetBossState(DATA_YORSAHJ) == DONE && GetBossState(DATA_ZONOZZ) == DONE));
                        break;
                    case NPC_TRAVEL_TO_EYE_OF_ETERNITY:
                        uiEyeofEternityGUID = creature->GetGUID();
                        wyrmrestsummitGUIDs.push_back(creature->GetGUID());
                        teleportGUIDs.push_back(creature->GetGUID());
                        SetPortalState(creature, GetData(DATA_OPEN_PORTAL_TO_EYE) == DONE);
                        creature->SetVisible(GetData(DATA_OPEN_PORTAL_TO_EYE) == DONE);
                        break;
                    case NPC_TRAVEL_TO_DECK:
                        uiDeckGUID = creature->GetGUID();
                        maelstormteleGUIDs.push_back(creature->GetGUID());
                        teleportGUIDs.push_back(creature->GetGUID());
                        creature->SetVisible(GetBossState(DATA_SPINE) == DONE);
                        SetPortalState(creature, GetBossState(DATA_SPINE) == DONE);
                        break;
                    case NPC_TRAVEL_TO_MAELSTORM:
                        uiMaelstormGUID = creature->GetGUID();
                        maelstormteleGUIDs.push_back(creature->GetGUID());
                        teleportGUIDs.push_back(creature->GetGUID());
                        creature->SetVisible(GetBossState(DATA_SPINE) == DONE);
                        SetPortalState(creature, GetBossState(DATA_SPINE) == DONE);
                        break;
                    default:
                        break;
                }
            }

            void OnCreatureRemove(Creature* creature) override
            {
                if (IsWyrmrestOpeningTrash(creature->GetEntry()))
                    _openingTrashGuids.erase(creature->GetGUID());

                switch (creature->GetEntry())
                {
                    case NPC_LORD_AFRASASTRASZ:
                        if (_commanderGuid == creature->GetGUID())
                            _commanderGuid = ObjectGuid::Empty;
                        break;
                    case NPC_DEATHWING_EVENT:
                        if (uiDeathwingEvent == creature->GetGUID())
                            uiDeathwingEvent = ObjectGuid::Empty;
                        break;
                    case NPC_ULTRAXION:
                        uiUltraxionGUID = ObjectGuid::Empty;
                        break;
                    case NPC_BLACKHORN:
                        uiBlackhornGUID = ObjectGuid::Empty;
                        break;
                    case NPC_SKY_CAPTAIN_SWAYZE:
                    case NPC_KAANU_REEVS:
                    {
                        ObjectGuid& crewGuid = creature->GetEntry() == NPC_SKY_CAPTAIN_SWAYZE ? uiSwayzeGUID : uiReevsGUID;
                        if (crewGuid == creature->GetGUID())
                            crewGuid = ObjectGuid::Empty;
                        break;
                    }
                    case NPC_DEATHWING:
                        uiDeathwingGUID = ObjectGuid::Empty;
                        break;
                    case NPC_ALEXSTRASZA_DRAGON:
                        uiAlexstraszaDragonGUID = ObjectGuid::Empty;
                        break;
                    case NPC_NOZDORMU_DRAGON:
                        uiNozdormuDragonGUID = ObjectGuid::Empty;
                        break;
                    case NPC_YSERA_DRAGON:
                        uiYseraDragonGUID = ObjectGuid::Empty;
                        break;
                    case NPC_KALECGOS_DRAGON:
                        uiKalecgosDragonGUID = ObjectGuid::Empty;
                        break;
                }
            }

            void OnGameObjectCreate(GameObject* go) override
            {
                if (isLfr && !lfrSectionFound)
                {
                    Map::PlayerList const &players = instance->GetPlayers();
                    if (!players.isEmpty())
                        if (Player* player = players.begin()->GetSource())
                            OnPlayerEnter(player);
                }

                switch (go->GetEntry())
                {
                    case GO_LESSER_CACHE_OF_THE_ASPECTS_LFR:
                        if (!isLfr)
                        {
                            go->SetPhaseMask(256, true);
                            return;
                        }
                        uiLesserCacheofTheAspects[1] = go->GetGUID();
                        break;
                    case GO_LESSER_CACHE_OF_THE_ASPECTS_10N:
                        uiLesserCacheofTheAspects[0] = go->GetGUID();
                        break;
                    case GO_LESSER_CACHE_OF_THE_ASPECTS_25N:
                        if (isLfr)
                        {
                            go->SetPhaseMask(256, true);
                            return;
                        }
                        uiLesserCacheofTheAspects[1] = go->GetGUID();
                        break;
                    case GO_LESSER_CACHE_OF_THE_ASPECTS_10H:
                        uiLesserCacheofTheAspects[2] = go->GetGUID();
                        break;
                    case GO_LESSER_CACHE_OF_THE_ASPECTS_25H:
                        uiLesserCacheofTheAspects[3] = go->GetGUID();
                        break;
                    case GO_ALLIANCE_SHIP:
                        uiAllianceShipGUID = go->GetGUID();
                        if (GetBossState(DATA_ULTRAXION) == DONE)
                        {
                            go->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DESTROYED);
                            go->UpdateObjectVisibility();
                        }
                        break;
                    case GO_ALLIANCE_SHIP_FIRST:
                        uiAllianceShipFirstGUID = go->GetGUID();
                        if (GetBossState(DATA_ULTRAXION) == DONE)
                        {
                            go->SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DESTROYED);
                            go->UpdateObjectVisibility();
                        }
                        break;
                    case GO_HORDE_SHIP:
                        uiHordeShipGUID = go->GetGUID();
                        if (GetBossState(DATA_ULTRAXION) == DONE)
                        {
                            go->SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DESTROYED);
                            go->UpdateObjectVisibility();
                        }
                        break;
                    case GO_DEATHWING_BACK_PLATE_1:
                        uiBackPlates[0] = go->GetGUID();
                        break;
                    case GO_DEATHWING_BACK_PLATE_2:
                        uiBackPlates[1] = go->GetGUID();
                        break;
                    case GO_DEATHWING_BACK_PLATE_3:
                        uiBackPlates[2] = go->GetGUID();
                        break;
                    case GO_GREATER_CACHE_OF_THE_ASPECTS_LFR:
                        if (!isLfr)
                        {
                            go->SetPhaseMask(256, true);
                            return;
                        }
                        uiGreaterCacheofTheAspects[1] = go->GetGUID();
                        break;
                    case GO_GREATER_CACHE_OF_THE_ASPECTS_10N:
                        uiGreaterCacheofTheAspects[0] = go->GetGUID();
                        break;
                    case GO_GREATER_CACHE_OF_THE_ASPECTS_25N:
                        if (isLfr)
                        {
                            go->SetPhaseMask(256, true);
                            return;
                        }
                        uiGreaterCacheofTheAspects[1] = go->GetGUID();
                        break;
                    case GO_GREATER_CACHE_OF_THE_ASPECTS_10H:
                        uiGreaterCacheofTheAspects[2] = go->GetGUID();
                        break;
                    case GO_GREATER_CACHE_OF_THE_ASPECTS_25H:
                        uiGreaterCacheofTheAspects[3] = go->GetGUID();
                        break;
                    case GO_ELEMENTIUM_FRAGMENT_LFR:
                        if (!isLfr)
                        {
                            go->SetPhaseMask(256, true);
                            return;
                        }
                        uiElementiumFragment[1] = go->GetGUID();
                        break;
                    case GO_ELEMENTIUM_FRAGMENT_10N:
                        uiElementiumFragment[0] = go->GetGUID();
                        break;
                    case GO_ELEMENTIUM_FRAGMENT_25N:
                        if (isLfr)
                        {
                            go->SetPhaseMask(256, true);
                            return;
                        }
                        uiElementiumFragment[1] = go->GetGUID();
                        break;
                    case GO_ELEMENTIUM_FRAGMENT_10H:
                        uiElementiumFragment[2] = go->GetGUID();
                        break;
                    case GO_ELEMENTIUM_FRAGMENT_25H:
                        uiElementiumFragment[3] = go->GetGUID();
                        break;
                    default:
                        break;
                }
            }

            void OnUnitDeath(Unit* unit) override
            {
                if (UsesWyrmrestOpening() && !_openingStarted && GetBossState(DATA_MORCHOK) == NOT_STARTED)
                    if (Creature* trash = unit->ToCreature())
                        if (trash->GetLootRecipient())
                            TryStartWyrmrestOpening(trash);

                if (Player* player = unit->ToPlayer())
                {
                    if (IsEncounterInProgress() && (player->GetAreaId() == 5960 || player->GetAreaId() == 5893))
                    {
                        player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET, 94644, 0, 0, player);
                        player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET2, 94655, 0, 0, player);
                    }
                }
            }

            void Update(uint32 diff) override
            {
                _openingEvents.Update(diff);
                while (uint32 eventId = _openingEvents.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_POSITION_COMMANDER:
                            PositionWyrmrestCommander();
                            _openingEvents.RescheduleEvent(EVENT_COMMANDER_READY, 250);
                            break;
                        case EVENT_COMMANDER_READY:
                            PrepareWyrmrestCommander();
                            break;
                        case EVENT_CLEAR_OPENING_TRASH:
                            ClearWyrmrestOpeningTrash();
                            break;
                        case EVENT_SHOW_TYRYGOSA:
                        {
                            Creature* image = instance->SummonCreature(NPC_IMAGE_OF_TYRYGOSA, _openingScene);
                            if (!image)
                                break;

                            _tyrygosaGuid = image->GetGUID();
                            image->SetReactState(REACT_PASSIVE);
                            image->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                            image->AI()->Talk(SAY_TYRYGOSA_BREACH);
                            image->DespawnOrUnsummon(20000);
                            break;
                        }
                        case EVENT_TYRYGOSA_WARNING:
                            if (Creature* image = instance->GetCreature(_tyrygosaGuid))
                                image->AI()->Talk(SAY_TYRYGOSA_WARNING);
                            break;
                        case EVENT_COMMANDER_ADVANCE:
                            if (Creature* commander = instance->GetCreature(_commanderGuid))
                                commander->AI()->Talk(SAY_COMMANDER_ADVANCE);
                            break;
                        case EVENT_COMMANDER_VICTORY:
                            if (Creature* commander = instance->GetCreature(_commanderGuid))
                                commander->AI()->Talk(SAY_COMMANDER_VICTORY);
                            break;
                    }
                }
            }

            ObjectGuid GetGuidData(uint32 type) const override
            {
                switch (type)
                {
                    case DATA_MORCHOK:             return uiMorchokGUID;
                    case DATA_KOHCROM:             return uiKohcromGUID;
                    case DATA_YORSAHJ:             return uiYorsahjGUID;
                    case DATA_ZONOZZ:              return uiZonozzGUID;
                    case DATA_HAGARA:              return uiHagaraGUID;
                    case DATA_ULTRAXION:           return uiUltraxionGUID;
                    case DATA_BLACKHORN:           return uiBlackhornGUID;
                    case DATA_LESSER_CACHE_10N:    return uiLesserCacheofTheAspects[0];
                    case DATA_LESSER_CACHE_25N:    return uiLesserCacheofTheAspects[1];
                    case DATA_LESSER_CACHE_10H:    return uiLesserCacheofTheAspects[2];
                    case DATA_LESSER_CACHE_25H:    return uiLesserCacheofTheAspects[3];
                    case DATA_SWAYZE:              return uiSwayzeGUID;
                    case DATA_DEATHWING:           return uiDeathwingGUID;
                    case DATA_ALEXSTRASZA_DRAGON:  return uiAlexstraszaDragonGUID;
                    case DATA_NOZDORMU_DRAGON:     return uiNozdormuDragonGUID;
                    case DATA_YSERA_DRAGON:        return uiYseraDragonGUID;
                    case DATA_KALECGOS_DRAGON:     return uiKalecgosDragonGUID;
                    case DATA_ALLIANCE_SHIP:       return uiAllianceShipGUID;
                    case DATA_ALLIANCE_SHIP_FIRST: return uiAllianceShipFirstGUID;
                    case DATA_HORDE_SHIP:          return uiHordeShipGUID;
                    case DATA_BACK_PLATE_1:        return uiBackPlates[0];
                    case DATA_BACK_PLATE_2:        return uiBackPlates[1];
                    case DATA_BACK_PLATE_3:        return uiBackPlates[2];
                    case DATA_GREATER_CACHE_10N:   return uiGreaterCacheofTheAspects[0];
                    case DATA_GREATER_CACHE_25N:   return uiGreaterCacheofTheAspects[1];
                    case DATA_GREATER_CACHE_10H:   return uiGreaterCacheofTheAspects[2];
                    case DATA_GREATER_CACHE_25H:   return uiGreaterCacheofTheAspects[3];
                    case DATA_ELEM_FRAGMENT_10N:   return uiElementiumFragment[0];
                    case DATA_ELEM_FRAGMENT_25N:   return uiElementiumFragment[1]; 
                    case DATA_ELEM_FRAGMENT_10H:   return uiElementiumFragment[2];
                    case DATA_ELEM_FRAGMENT_25H:   return uiElementiumFragment[3];
                    case DATA_DRAGON_SOUL_EVENT:   return uiDeathwingEvent;
                    case DATA_THRALL_MADNESS:      return uiThrall2GUID;
                    default:                       return ObjectGuid::Empty;
                }
            }

            void SetData(uint32 type, uint32 data) override
            {   
                switch (type)
                {
                    case DATA_OPEN_PORTAL_TO_EYE:
                        uiOpenPortalEvent = ObjectGuid(uint64(data));
                        if (uiOpenPortalEvent == DONE)
                            if (Creature* EyeofEternityTele = instance->GetCreature(uiEyeofEternityGUID))
                            {
                                ActivatePortal(EyeofEternityTele);
                                SaveToDB();
                            }
                        break;
                    case DATA_HAGARA_EVENT:
                        bHagaraEvent = data;
                        switch (data)
                        {
                            case IN_PROGRESS:
                                if (Creature* WyrmrestSummitTele = instance->GetCreature(uiWyrmrestSummitGUID))
                                    DeactivatePortal(WyrmrestSummitTele);
                                break;
                            case FAIL:
                                UpdatePortals();
                                break;
                            case DONE:
                                UpdatePortals();
                                SaveToDB();
                                break;
                        }
                        break;
                    case DATA_DRAGON_SOUL_EVENT:
                        uiDragonSoulEvent = data;
                        if (uiDragonSoulEvent == DONE)
                            SaveToDB();
                        break;
                    case DATA_ULTRAXION_TRASH:
                        uiUltraxionTrash = data;
                        switch (data)
                        {
                        case IN_PROGRESS:
                            uiDragonsCount = 0;
                            _soloDrakesActivated = 0;
                            _soloUltraxionGauntlet = (instance->GetDifficulty() == RAID_DIFFICULTY_10MAN_NORMAL ||
                                instance->GetDifficulty() == RAID_DIFFICULTY_10MAN_HEROIC) && instance->GetPlayersCountExceptGMs() == 1;
                            for (std::vector<ObjectGuid>::const_iterator itr = assaultersGUIDs.begin(); itr != assaultersGUIDs.end(); ++itr)
                                if (Creature* assaulter = instance->GetCreature(*itr))
                                {
                                    if (_soloUltraxionGauntlet)
                                        assaulter->SetPhaseMask(256, true);
                                    else
                                    {
                                        assaulter->SetPhaseMask(1, true);
                                        assaulter->CastSpell(assaulter, SPELL_TWILIGHT_SPAWN);
                                    }
                                }
                            break;
                        case SPECIAL:
                            for (std::vector<ObjectGuid>::const_iterator itr = assaultersGUIDs.begin(); itr != assaultersGUIDs.end(); ++itr)
                                if (Creature* assaulter = instance->GetCreature(*itr); assaulter && !_soloUltraxionGauntlet)
                                    assaulter->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                            if (!teleportGUIDs.empty())
                                for (std::vector<ObjectGuid>::const_iterator itr = teleportGUIDs.begin(); itr != teleportGUIDs.end(); ++itr)
                                    if (Creature* pTeleports = instance->GetCreature((*itr)))
                                        DeactivatePortal(pTeleports);
                            break;
                        case FAIL:
                            uiDragonsCount = 0;
                            _soloDrakesActivated = 0;
                            for (std::vector<ObjectGuid>::const_iterator itr = assaultersGUIDs.begin(); itr != assaultersGUIDs.end(); ++itr)
                                if (Creature* assaulter = instance->GetCreature(*itr))
                                {
                                    assaulter->AI()->DoAction(ACTION_STOP_ASSAULT);
                                    assaulter->SetCanFly(true);
                                    assaulter->SetDisableGravity(true);
                                    assaulter->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_NOT_SELECTABLE);
                                    assaulter->GetMotionMaster()->Clear(true);
                                    assaulter->Respawn(true);
                                }
                            if (Creature* deathwing = instance->GetCreature(uiDeathwingEvent))
                                deathwing->AI()->DoAction(ACTION_DEATHWING_RESET);
                            memset(twilightAssaultLanesUsedH, 0, sizeof(twilightAssaultLanesUsedH));
                            memset(twilightAssaultLanesUsedV, 0, sizeof(twilightAssaultLanesUsedV));
                            UpdatePortals();
                            break;
                        case DONE:
                            SaveToDB();
                            UpdatePortals();
                            break;
                        }
                        break;
                    case DATA_DRAGONS_COUNT:
                        if (uiUltraxionTrash == SPECIAL && ++uiDragonsCount >= (_soloUltraxionGauntlet ? SoloUltraxionDrakes : 15))
                        {
                            if (Creature* thrall = instance->GetCreature(uiThrallEvent))
                                thrall->AI()->DoAction(ACTION_STOP_ASSAULTERS_SPAWN);
                            for (std::vector<ObjectGuid>::const_iterator itr = assaultersGUIDs.begin(); itr != assaultersGUIDs.end(); ++itr)
                                if (Creature* assaulters = instance->GetCreature(*itr))
                                {
                                    assaulters->AI()->DoAction(ACTION_STOP_ASSAULT);
                                    assaulters->SetPhaseMask(256, true);
                                    assaulters->CastSpell(assaulters, SPELL_TWILIGHT_ESCAPE);
                                }
                            SetData(DATA_ULTRAXION_TRASH, DONE);
                            if (Creature* thrall = instance->GetCreature(uiThrallEvent))
                                thrall->AI()->DoAction(ACTION_START_ULTRAXION);
                        }
                        break;
                    case DATA_NEXT_ASSAULTER:
                    {
                        if (uiUltraxionTrash != SPECIAL)
                            break;

                        if (_soloUltraxionGauntlet)
                        {
                            if (_soloDrakesActivated >= SoloUltraxionDrakes)
                                break;

                            for (ObjectGuid const& guid : assaultersGUIDs)
                            {
                                Creature* drake = instance->GetCreature(guid);
                                if (!drake || !drake->IsAlive() || drake->AI()->GetData(1))
                                    continue;

                                drake->AI()->DoAction(ACTION_START_ASSAULT);
                                if (!drake->AI()->GetData(1))
                                    continue;

                                ++_soloDrakesActivated;
                                drake->SetPhaseMask(1, true);
                                drake->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                                drake->CastSpell(drake, SPELL_TWILIGHT_SPAWN);
                                break;
                            }
                            break;
                        }

                        if (Creature* thrall = instance->GetCreature(uiThrallEvent))
                        {
                            std::list<Creature*> assaulters;
                            for (uint32 i = NPC_TWILIGHT_ASSAULTER_1; i < NPC_TWILIGHT_ASSAULTER_4 + 1; i++)
                                GetCreatureListWithEntryInGrid(assaulters, thrall, i, 300.0f);

                            assaulters.remove_if([=](Creature* target) { return target && (!target->IsAlive() || target->AI()->GetData(1)); });

                            if (assaulters.empty())
                                break;

                            if (Creature* assaulter = Trinity::Containers::SelectRandomContainerElement(assaulters))
                                assaulter->AI()->DoAction(ACTION_START_ASSAULT);
                        }
                        break;
                    }
                    case DATA_SPAWN_GREATER_CHEST:
                        if (uiDelayedChestData)
                        {
                            if (instance->GetGameObject(GetGuidData(uiDelayedChestData)))
                            {
                                DoRespawnGameObject(GetGuidData(uiDelayedChestData), DAY);
                                uiDelayedChestData = 0;
                            }
                        }
                        else if (instance->GetGameObject(GetGuidData(data)))
                        {
                            DoRespawnGameObject(GetGuidData(data), DAY);
                            uiDelayedChestData = 0;
                        }
                        else
                            uiDelayedChestData = data;
                        break;
                    default:
                        break;
                }
            }
            
            uint32 GetData(uint32 type) const override
            {
                switch (type)
                {
                    case DATA_OPEN_PORTAL_TO_EYE:
                        return uiOpenPortalEvent;
                    case DATA_HAGARA_EVENT:
                        return bHagaraEvent;
                    case DATA_DRAGON_SOUL_EVENT:
                        return uiDragonSoulEvent;
                    case DATA_ULTRAXION_TRASH:
                        return uiUltraxionTrash;
                    case DATA_NEXT_ASSAULTER:
                        return _soloUltraxionGauntlet ? SoloUltraxionDrakeInterval : 20000 - uiDragonsCount * 800;
                    case DATA_IS_LFR:
                        return IsLFR();
                    case DATA_IS_FALL_OF_DEATHWING:
                        return IsFallOfDeathwing();
                    default:
                        break;
                }

                return 0;
            }

            bool SetBossState(uint32 type, EncounterState state) override
            {
                EncounterState const previousState = GetBossState(type);
                if (!InstanceScript::SetBossState(type, state))
                    return false;

                if (uint32 achievement = GetSoloKillAchievement(type); achievement && !IsLFR())
                    UpdateSoloKillAchievement(type, previousState, state, achievement);

                if (UsesWyrmrestOpening() && type == DATA_MORCHOK && (state == IN_PROGRESS || state == DONE))
                {
                    _openingEvents.CancelEventGroup(GROUP_OPENING_DIALOGUE);
                    if (Creature* image = instance->GetCreature(_tyrygosaGuid))
                        image->DespawnOrUnsummon();

                    if (state == DONE)
                        _openingEvents.RescheduleEvent(EVENT_CLEAR_OPENING_TRASH, 1);

                    if (state == DONE && !instance->GetPlayers().isEmpty())
                    {
                        if (Creature* commander = instance->GetCreature(_commanderGuid))
                            commander->AI()->Talk(SAY_COMMANDER_ATTACK);
                        _openingEvents.RescheduleEvent(EVENT_POSITION_COMMANDER, 3000);
                        _openingEvents.RescheduleEvent(EVENT_COMMANDER_VICTORY, 4000);
                    }
                }

                if (type == DATA_MORCHOK && state == DONE)
                    if (!dragonstaxiGUIDs.empty())
                        for (std::vector<ObjectGuid>::const_iterator itr = dragonstaxiGUIDs.begin(); itr != dragonstaxiGUIDs.end(); ++itr)
                            if (Creature* dragonstaxi = instance->GetCreature((*itr)))
                                dragonstaxi->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_SPELLCLICK);

                if ((GetBossState(DATA_YORSAHJ) == DONE) && (GetBossState(DATA_ZONOZZ) == DONE))
                    if (Creature* Nethestrasz = instance->GetCreature(uiNethestraszGUID))
                        Nethestrasz->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_SPELLCLICK);

                if (type == DATA_HAGARA && state == DONE)
                    if (Creature* Thrall = instance->GetCreature(uiThrallEvent))
                        Thrall->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);

                if (type == DATA_SPINE)
                    if (!maelstormteleGUIDs.empty())
                        for (std::vector<ObjectGuid>::const_iterator itr = maelstormteleGUIDs.begin(); itr != maelstormteleGUIDs.end(); ++itr)
                            if (Creature* Teleports = instance->GetCreature((*itr)))
                                Teleports->SetVisible(state == DONE ? true : false);

                if (type == DATA_BLACKHORN && state == DONE)
                    if (Creature* Swayze = instance->GetCreature(uiSwayzeGUID))
                        Swayze->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);

                // visual state of teleporters
                if (state == IN_PROGRESS)
                {
                    if (!teleportGUIDs.empty())
                        for (std::vector<ObjectGuid>::const_iterator itr = teleportGUIDs.begin(); itr != teleportGUIDs.end(); ++itr)
                            if (Creature* Teleports = instance->GetCreature((*itr)))
                                DeactivatePortal(Teleports);
                }
                else
                    UpdatePortals();

                return true;
            }
            
            void UpdatePortals()
            {
                if (GetBossState(DATA_MORCHOK) == DONE)
                    if (!startportalsGUIDs.empty())
                        for (std::vector<ObjectGuid>::const_iterator itr = startportalsGUIDs.begin(); itr != startportalsGUIDs.end(); ++itr)
                            if (Creature* Teleports = instance->GetCreature((*itr)))
                                ActivatePortal(Teleports);
                if ((GetBossState(DATA_YORSAHJ) == DONE) && (GetBossState(DATA_ZONOZZ) == DONE))
                    if (Creature* WyrmrestBaseFromSummitTele = instance->GetCreature(uiWyrmrestBaseFromSummitGUID))
                        ActivatePortal(WyrmrestBaseFromSummitTele);
                if ((GetBossState(DATA_HAGARA) == DONE) || (GetData(DATA_OPEN_PORTAL_TO_EYE) == DONE))
                    if (!wyrmrestsummitGUIDs.empty())
                        for (std::vector<ObjectGuid>::const_iterator itr = wyrmrestsummitGUIDs.begin(); itr != wyrmrestsummitGUIDs.end(); ++itr)
                            if (Creature* Teleports = instance->GetCreature((*itr)))
                                ActivatePortal(Teleports);
                if (GetBossState(DATA_ULTRAXION) == DONE)
                    if (Creature* WyrmrestBaseFromGunship = instance->GetCreature(uiWyrmrestBaseFromGunshipGUID))
                        ActivatePortal(WyrmrestBaseFromGunship);
                if (GetBossState(DATA_SPINE) == DONE)
                    if (!maelstormteleGUIDs.empty())
                        for (std::vector<ObjectGuid>::const_iterator itr = maelstormteleGUIDs.begin(); itr != maelstormteleGUIDs.end(); ++itr)
                            if (Creature* Teleports = instance->GetCreature((*itr)))
                                ActivatePortal(Teleports);
            }

            std::string GetSaveData() override
            {
                OUT_SAVE_INST_DATA;

                std::string str_data;

                std::ostringstream saveStream;
                saveStream << "D S " << GetBossSaveData() << uiOpenPortalEvent  << " " << bHagaraEvent << " " << uiDragonSoulEvent << " " << uiUltraxionTrash << " ";

                str_data = saveStream.str();

                OUT_SAVE_INST_DATA_COMPLETE;
                return str_data;
            }

            void Load(const char* in) override
            {
                if (!in)
                {
                    OUT_LOAD_INST_DATA_FAIL;
                    return;
                }

                OUT_LOAD_INST_DATA(in);

                char dataHead1, dataHead2;

                std::istringstream loadStream(in);
                loadStream >> dataHead1 >> dataHead2;

                if (dataHead1 == 'D' && dataHead2 == 'S')
                {
                    for (uint8 i = 0; i < MAX_ENCOUNTER; ++i)
                    {
                        uint32 tmpState;
                        loadStream >> tmpState;
                        if (tmpState == IN_PROGRESS || tmpState > SPECIAL)
                            tmpState = NOT_STARTED;
                        SetBossState(i, EncounterState(tmpState));
                    }
                    
                    uint32 tmpEvent;
                    loadStream >> tmpEvent;
                    if (tmpEvent != DONE) 
                        tmpEvent = NOT_STARTED;
                    uiOpenPortalEvent = ObjectGuid(uint64(tmpEvent));

                    loadStream >> tmpEvent;
                    if (tmpEvent != DONE) 
                        tmpEvent = NOT_STARTED;
                    bHagaraEvent = tmpEvent;

                    loadStream >> tmpEvent;
                    if (tmpEvent != DONE) 
                        tmpEvent = NOT_STARTED;
                    uiDragonSoulEvent = tmpEvent;

                    loadStream >> tmpEvent;
                    if (tmpEvent != DONE) 
                        tmpEvent = NOT_STARTED;
                    uiUltraxionTrash = tmpEvent;
                } else OUT_LOAD_INST_DATA_FAIL;

                OUT_LOAD_INST_DATA_COMPLETE;
            }

            bool IsLFR() const
            {
                return isLfr;
            }
            bool IsFallOfDeathwing() const
            {
                return isLfr && isFallOfDeathwing;
            }
            
            bool CheckAchievementCriteriaMeet(uint32 criteria_id, Player const* /*source*/, Unit const* /*target*/, uint32 /*miscvalue1*/) override
            {
                switch (criteria_id)
                {
                    case CRITERIA_STATS_MORCHOK_KILLS_LFR:
                    case CRITERIA_STATS_ZONOZZ_KILLS_LFR:
                    case CRITERIA_STATS_YORSAHJ_KILLS_LFR:
                    case CRITERIA_STATS_HAGARA_KILLS_LFR:
                    case CRITERIA_STATS_ULTRAXION_KILLS_LFR:
                    case CRITERIA_STATS_WARMASTER_KILLS_LFR:
                    case CRITERIA_STATS_SPINE_KILLS_LFR:
                    case CRITERIA_STATS_DEATHWING_KILLS_LFR:
                        return IsLFR();
                    case CRITARIA_DONT_STAND_SO_CLOSE_TO_ME:
                    case CRITERIA_PING_PONG_CHAMPION:
                    case CRITERIA_TASTE_THE_RAINBOW_BY:
                    case CRITERIA_TASTE_THE_RAINBOW_RG:
                    case CRITERIA_TASTE_THE_RAINBOW_BB:
                    case CRITERIA_TASTE_THE_RAINBOW_PY:
                    case CRITERIA_HOLDING_HANDS:
                    case CRITERIA_MINUTES_TO_MIDNIGHT:
                    case CRITERIA_DECK_DEFENDER:
                    case CRITERIA_MAYBE_HELL_GET_DIZZY:
                    case CRITERIA_ALEXSTRASZA_FIRST:
                    case CRITERIA_KALECGOS_FIRST:
                    case CRITERIA_NOZDORMU_FIRST:
                    case CRITERIA_YSERA_FIRST:
                    case CRITERIA_DESTROYERS_END:
                        return !IsLFR();
                    default:
                        TC_LOG_ERROR("scripts", "Achievement system call InstanceScript::CheckAchievementCriteriaMeet but instance script for map %u not have implementation for achievement criteria %u", instance->GetId(), criteria_id);
                        break;
                }

                return false;
            }

            Creature* GetNextTwilightAssaulterStalker(Creature const* current) override
            {
                uint64 currentGuid = current->GetGUID();
                for (uint8 row = 0; row < 7; ++row)
                {
                    for (uint8 col = 0; col < 8; ++col)
                    {
                        if (!twilightAssaultStalkerGuidsH[row][col])
                            break;
                        if (twilightAssaultStalkerGuidsH[row][col] == currentGuid)
                        {
                            //ASSERT(twilightAssaultLanesUsedH[row]);
                            if (!twilightAssaultLanesUsedH[row])
                                return NULL;
                            bool inverseDirection = twilightAssaultLanesUsedH[row] == 2;
                            if (inverseDirection && col == 0)
                                return NULL;
                            ObjectGuid nextGuid = twilightAssaultStalkerGuidsH[row][inverseDirection ? col-1 : col+1];
                            return nextGuid ? instance->GetCreature(nextGuid) : NULL;
                        }
                    }
                }
                for (uint8 col = 0; col < 5; ++col)
                {
                    for (uint8 row = 0; row < 10; ++row)
                    {
                        if (!twilightAssaultStalkerGuidsV[col][row])
                            break;
                        if (twilightAssaultStalkerGuidsV[col][row] == currentGuid)
                        {
                            //ASSERT(twilightAssaultLanesUsedV[col]);
                            if (!twilightAssaultLanesUsedV[col])
                                return NULL;
                            bool inverseDirection = twilightAssaultLanesUsedV[col] == 2;
                            if (inverseDirection && row == 0)
                                return NULL;
                            ObjectGuid nextGuid = twilightAssaultStalkerGuidsV[col][inverseDirection ? row-1 : row+1];
                            return nextGuid ? instance->GetCreature(nextGuid) : NULL;
                        }
                    }
                }
                return NULL;
            }

            std::optional<Position> GetRandomTwilightAssaulterAssaultPosition(bool horizonal, bool fromEnd, uint8& lane, ObjectGuid& targetGUID) override
            {
                if (horizonal)
                {
                    // Check if all lanes are used
                    bool allUsed = true;
                    for (uint8 i = 0; i < 7; ++i)
                        if (!twilightAssaultLanesUsedH[i])
                        {
                            allUsed = false;
                            break;
                        }
                    if (allUsed)
                    {
                        lane = 0;

                        // clear it (or it`ll stuck event)
                        for (uint8 i = 0; i < 7; ++i)
                            twilightAssaultLanesUsedH[i] = 0;

                        return std::nullopt;
                    }

                    // Find random unused lane
                    uint8 row;
                    do { row = urand(0, 6); }
                    while (twilightAssaultLanesUsedH[row]);

                    lane = row;

                    uint8 col = 0;
                    if (fromEnd)
                        while (twilightAssaultStalkerGuidsH[row][col + 1]) { ++col; } // Find the last one

                    Position assaultPos;
                    if (Creature* stalker = instance->GetCreature(targetGUID = twilightAssaultStalkerGuidsH[row][col]))
                        assaultPos = stalker->GetPosition();

                    if (fromEnd)
                    {
                        assaultPos.RelocateOffset({ 0, -10, 10 });
                        assaultPos.SetOrientation(M_PI/2);
                    }
                    else
                    {
                        assaultPos.RelocateOffset({ 0, 10, 10 });
                        assaultPos.SetOrientation(M_PI*2 - M_PI/2);
                    }

                    twilightAssaultLanesUsedH[row] = fromEnd ? 2 : 1;
                    return assaultPos;
                }
                else
                {
                    // Check if all lanes are used
                    bool allUsed = true;
                    for (uint8 i = 0; i < 5; ++i)
                        if (!twilightAssaultLanesUsedV[i])
                        {
                            allUsed = false;
                            break;
                        }
                    if (allUsed)
                    {
                        lane = 0;

                        // clear it (or it`ll stuck event)
                        for (uint8 i = 0; i < 5; ++i)
                            twilightAssaultLanesUsedV[i] = 0;

                        return std::nullopt;
                    }

                    // Find random unused lane
                    uint8 col;
                    do { col = urand(0, 4); }
                    while (twilightAssaultLanesUsedV[col]);

                    lane = col;

                    uint8 row = 0;
                    if (fromEnd)
                        while (twilightAssaultStalkerGuidsV[col][row + 1]) { ++row; } // Find the last one

                    Position assaultPos;
                    if (Creature* stalker = instance->GetCreature(targetGUID = twilightAssaultStalkerGuidsV[col][row]))
                        assaultPos = stalker->GetPosition();

                    if (fromEnd)
                    {
                        assaultPos.RelocateOffset({ -10, 0, 10 });
                        assaultPos.SetOrientation(0);
                    }
                    else
                    {
                        assaultPos.RelocateOffset({ 10, 0, 10 });
                        assaultPos.SetOrientation(M_PI);
                    }

                    twilightAssaultLanesUsedV[col] = fromEnd ? 2 : 1;
                    return assaultPos;
                }
            }

            void FreeTwilightAssaulterAssaultLane(bool horizontal, uint8 lane) override
            {
                if (horizontal)
                    twilightAssaultLanesUsedH[lane] = 0;
                else
                    twilightAssaultLanesUsedV[lane] = 0;
            }

            virtual void CleanTwilightAssaulterAssaultLane(bool horizontal, uint8 lane) override
            {
                if (horizontal)
                {
                    for (uint8 col = 0; col < 8; ++col)
                    {
                        if (Creature* stalker = instance->GetCreature(twilightAssaultStalkerGuidsH[lane][col]))
                        {
                            stalker->RemoveAllAuras();
                        }
                    }
                }
            }

            void ActivatePortal(Creature* portal)
            {
                portal->RemoveAura(SPELL_TELEPORT_VISUAL_DISABLED);
                portal->CastSpell(portal, SPELL_TELEPORT_VISUAL_DISABLED, true);
                portal->CastSpell(portal, SPELL_TELEPORT_VISUAL_ACTIVE, true);
                portal->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_SPELLCLICK);
            }
            void DeactivatePortal(Creature* portal)
            {
                portal->RemoveAura(SPELL_TELEPORT_VISUAL_ACTIVE);
                portal->CastSpell(portal, SPELL_TELEPORT_VISUAL_DISABLED, true);
                portal->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_SPELLCLICK);
            }
            void SetPortalState(Creature* portal, bool active)
            {
                if (active)
                    ActivatePortal(portal);
                else
                    DeactivatePortal(portal);
            }

            private:
                std::array<ObjectGuid, MAX_ENCOUNTER> _soloAchievementPlayers{};

                void UpdateSoloKillAchievement(uint32 encounter, EncounterState previousState, EncounterState state, uint32 achievement)
                {
                    ObjectGuid& soloPlayer = _soloAchievementPlayers[encounter];
                    ObjectGuid const participant = soloPlayer;
                    soloPlayer = ObjectGuid::Empty;

                    if (state == IN_PROGRESS && instance->GetPlayersCountExceptGMs() == 1)
                    {
                        for (auto const& reference : instance->GetPlayers())
                            if (Player* player = reference.GetSource(); player && !player->IsGameMaster())
                            {
                                soloPlayer = player->GetGUID();
                                break;
                            }
                    }
                    else if (state == DONE && previousState == IN_PROGRESS && participant && instance->GetPlayersCountExceptGMs() == 1)
                    {
                        if (Player* player = instance->GetPlayer(participant); player && !player->IsGameMaster())
                            if (AchievementEntry const* entry = sAchievementStore.LookupEntry(achievement))
                                player->CompletedAchievement(entry);
                    }
                }

                bool UsesWyrmrestOpening() const
                {
                    Difficulty const mode = instance->GetDifficulty();
                    return mode == RAID_DIFFICULTY_10MAN_NORMAL || mode == RAID_DIFFICULTY_10MAN_HEROIC;
                }

                void PositionWyrmrestCommander()
                {
                    bool const siegeBroken = GetBossState(DATA_MORCHOK) == DONE;
                    Position destination = portalsPos[0];
                    std::optional<Position> entrance;
                    if (AreaTriggerStruct const* trigger = sObjectMgr->GetMapEntranceTrigger(967))
                        entrance.emplace(trigger->target_X, trigger->target_Y, trigger->target_Z, trigger->target_Orientation);

                    if (!siegeBroken)
                    {
                        if (entrance)
                            destination = *entrance;
                        else if (!instance->GetPlayers().isEmpty())
                            destination = instance->GetPlayers().begin()->GetSource()->GetPosition();
                        else
                            return;
                    }

                    instance->LoadGrid(destination.GetPositionX(), destination.GetPositionY());
                    if (!_commanderGuid)
                    {
                        Position const& other = siegeBroken && entrance ? *entrance : portalsPos[0];
                        instance->LoadGrid(other.GetPositionX(), other.GetPositionY());
                    }

                    if (Creature* commander = instance->GetCreature(_commanderGuid))
                    {
                        if (!commander->IsWithinDist2d(&destination, 30.0f))
                        {
                            commander->SetHomePosition(destination);
                            commander->NearTeleportTo(destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ(), destination.GetOrientation());
                        }
                        return;
                    }

                    if (Creature* commander = instance->SummonCreature(NPC_LORD_AFRASASTRASZ, destination))
                    {
                        commander->SetReactState(REACT_PASSIVE);
                        commander->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                    }
                }

                void TryStartWyrmrestOpening(Creature* trash)
                {
                    if (!IsWyrmrestOpeningTrash(trash->GetEntry()))
                        return;

                    _openingStarted = true;
                    _openingScene = trash->GetFirstCollisionPosition(4.0f, 0.0f);
                    if (Creature* morchok = instance->GetCreature(uiMorchokGUID))
                        morchok->AI()->Talk(SAY_MORCHOK_THREAT);

                    _openingEvents.ScheduleEvent(EVENT_SHOW_TYRYGOSA, 6500, GROUP_OPENING_DIALOGUE);
                    _openingEvents.ScheduleEvent(EVENT_TYRYGOSA_WARNING, 12500, GROUP_OPENING_DIALOGUE);
                    _openingEvents.ScheduleEvent(EVENT_COMMANDER_ADVANCE, 19500, GROUP_OPENING_DIALOGUE);
                }

                void PrepareWyrmrestCommander()
                {
                    Creature* commander = instance->GetCreature(_commanderGuid);
                    if (!commander)
                        return;

                    if (!_commanderGreeted && GetBossState(DATA_MORCHOK) == NOT_STARTED)
                    {
                        _commanderGreeted = true;
                        commander->Yell(TEXT_COMMANDER_BRIEFING);
                    }

                    for (size_t i = 0; i < WyrmrestDefenderEntries.size(); ++i)
                    {
                        float const angle = i == 0 ? float(M_PI / 2) : -float(M_PI / 2);
                        Position const position = commander->GetFirstCollisionPosition(4.0f, angle);
                        if (Creature* defender = instance->GetCreature(_defenderGuids[i]))
                        {
                            if (!defender->IsWithinDist2d(&position, 2.0f))
                            {
                                defender->SetHomePosition(position);
                                defender->NearTeleportTo(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
                            }
                            continue;
                        }

                        uint32 entry = WyrmrestDefenderEntries[i];
                        if (Creature* defender = commander->FindNearestCreature(entry, 12.0f))
                            if (!defender->IsSummon())
                                continue;

                        CreatureTemplate const* defenderTemplate = sObjectMgr->GetCreatureTemplate(entry);
                        if (!defenderTemplate || !defenderTemplate->GetFirstValidModel())
                            entry = NPC_WYRMREST_DEFENDER_DRAGONBLIGHT;

                        if (Creature* defender = instance->SummonCreature(entry, position))
                        {
                            _defenderGuids[i] = defender->GetGUID();
                            defender->SetFaction(commander->GetFaction());
                            defender->SetReactState(REACT_PASSIVE);
                            defender->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                        }
                    }
                }

                void ClearWyrmrestOpeningTrash()
                {
                    if (GetBossState(DATA_MORCHOK) != DONE)
                        return;

                    std::set<ObjectGuid> pending;
                    pending.swap(_openingTrashGuids);
                    for (ObjectGuid guid : pending)
                    {
                        Creature* trash = instance->GetCreature(guid);
                        if (!trash)
                            continue;

                        if (trash->IsAlive())
                        {
                            trash->SetLootRecipient(nullptr);
                            trash->setDeathState(JUST_DIED);
                        }

                        if (!trash->IsSummon())
                        {
                            trash->SetRespawnTime(7 * DAY);
                            trash->SaveRespawnTime();
                        }
                    }
                }

                EventMap _openingEvents;
                ObjectGuid _commanderGuid;
                ObjectGuid _tyrygosaGuid;
                std::array<ObjectGuid, WyrmrestDefenderEntries.size()> _defenderGuids{};
                std::set<ObjectGuid> _openingTrashGuids;
                Position _openingScene;
                bool _openingStarted = false;
                bool _commanderGreeted = false;

                uint32 uiTeamInInstance;

                ObjectGuid uiMorchokGUID;
                ObjectGuid uiKohcromGUID;
                ObjectGuid uiYorsahjGUID;
                ObjectGuid uiZonozzGUID;
                ObjectGuid uiHagaraGUID;
                ObjectGuid uiUltraxionGUID;
                ObjectGuid uiBlackhornGUID;
                ObjectGuid uiAllianceShipGUID;
                ObjectGuid uiAllianceShipFirstGUID;
                ObjectGuid uiHordeShipGUID;
                ObjectGuid uiSwayzeGUID;
                ObjectGuid uiReevsGUID;
                // teleports
                ObjectGuid uiWyrmrestBaseFromSummitGUID;
                ObjectGuid uiWyrmrestBaseFromGunshipGUID;
                ObjectGuid uiWyrmrestBaseFromMaelstormGUID;
                ObjectGuid uiWyrmrestSummitGUID;
                ObjectGuid uiEyeofEternityGUID;
                ObjectGuid uiDeckGUID;
                ObjectGuid uiMaelstormGUID;
                ObjectGuid uiDeathwingGUID;
                ObjectGuid uiAlexstraszaDragonGUID;
                ObjectGuid uiNozdormuDragonGUID;
                ObjectGuid uiYseraDragonGUID;
                ObjectGuid uiKalecgosDragonGUID;
                ObjectGuid uiThrall2GUID;

                ObjectGuid uiLesserCacheofTheAspects[4];
                ObjectGuid uiBackPlates[3];
                ObjectGuid uiGreaterCacheofTheAspects[4];
                ObjectGuid uiElementiumFragment[4];

                std::vector<ObjectGuid> dragonstaxiGUIDs;
                std::vector<ObjectGuid> assaultersGUIDs;
                std::vector<ObjectGuid> startportalsGUIDs;
                std::vector<ObjectGuid> wyrmrestsummitGUIDs;
                std::vector<ObjectGuid> maelstormteleGUIDs;
                std::vector<ObjectGuid> teleportGUIDs;

                ObjectGuid twilightAssaultStalkerGuidsH[7][8];
                ObjectGuid twilightAssaultStalkerGuidsV[5][10];
                uint8 twilightAssaultLanesUsedH[7];
                uint8 twilightAssaultLanesUsedV[5];

                ObjectGuid uiNethestraszGUID;
                ObjectGuid uiOpenPortalEvent;
                ObjectGuid uiDeathwingEvent;
                ObjectGuid uiThrallEvent;
                uint32 bHagaraEvent;
                uint32 uiDragonSoulEvent;
                uint32 uiUltraxionTrash;
                uint8 uiDragonsCount;
                uint8 _soloDrakesActivated = 0;
                bool _soloUltraxionGauntlet = false;
                uint32 uiDelayedChestData;
               
                bool isLfr;
                bool lfrSectionFound;
                bool isFallOfDeathwing;
        };

        InstanceScript* GetInstanceScript(InstanceMap* map) const override
        {
            return new instance_dragon_soul_InstanceMapScript(map, map->IsLFGMap());
        }
};

void AddSC_instance_dragon_soul()
{
    new instance_dragon_soul();
}
