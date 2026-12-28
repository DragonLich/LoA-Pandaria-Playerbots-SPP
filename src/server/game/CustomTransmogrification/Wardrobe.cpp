#include "Wardrobe.h"

#include "CellImpl.h"
#include "Chat.h"
#include "Creature.h"
#include "CustomTransmogrification.h"
#include "DatabaseEnv.h"
#include "GridNotifiersImpl.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Timer.h"
#include "Util.h"
#include "World.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iterator>
#include <limits>
#include <map>
#include <sstream>
#include <vector>

namespace
{
    constexpr uint32 LegacyPageSize = 12;
    constexpr uint32 GalleryPageSize = 4;
    constexpr uint32 RequestInterval = 180;
    constexpr uint32 RefreshInterval = 5000;
    constexpr size_t MaxSearchBytes = 96;
    constexpr uint32 TemporaryBinding = ITEM_FLAG_REFUNDABLE | ITEM_FLAG_BOP_TRADEABLE;

    constexpr uint8 Slots[] =
    {
        EQUIPMENT_SLOT_HEAD, EQUIPMENT_SLOT_SHOULDERS, EQUIPMENT_SLOT_BACK, EQUIPMENT_SLOT_CHEST,
        EQUIPMENT_SLOT_BODY, EQUIPMENT_SLOT_TABARD, EQUIPMENT_SLOT_WRISTS, EQUIPMENT_SLOT_HANDS,
        EQUIPMENT_SLOT_WAIST, EQUIPMENT_SLOT_LEGS, EQUIPMENT_SLOT_FEET,
        EQUIPMENT_SLOT_MAINHAND, EQUIPMENT_SLOT_OFFHAND, EQUIPMENT_SLOT_RANGED
    };

    bool FitsSlot(ItemTemplate const& item, uint8 slot)
    {
        switch (item.InventoryType)
        {
            case INVTYPE_HEAD:      return slot == EQUIPMENT_SLOT_HEAD;
            case INVTYPE_SHOULDERS: return slot == EQUIPMENT_SLOT_SHOULDERS;
            case INVTYPE_CLOAK:     return slot == EQUIPMENT_SLOT_BACK;
            case INVTYPE_CHEST:
            case INVTYPE_ROBE:      return slot == EQUIPMENT_SLOT_CHEST;
            case INVTYPE_BODY:      return slot == EQUIPMENT_SLOT_BODY;
            case INVTYPE_TABARD:    return slot == EQUIPMENT_SLOT_TABARD;
            case INVTYPE_WRISTS:    return slot == EQUIPMENT_SLOT_WRISTS;
            case INVTYPE_HANDS:     return slot == EQUIPMENT_SLOT_HANDS;
            case INVTYPE_WAIST:     return slot == EQUIPMENT_SLOT_WAIST;
            case INVTYPE_LEGS:      return slot == EQUIPMENT_SLOT_LEGS;
            case INVTYPE_FEET:      return slot == EQUIPMENT_SLOT_FEET;
            case INVTYPE_WEAPON:    return slot == EQUIPMENT_SLOT_MAINHAND || slot == EQUIPMENT_SLOT_OFFHAND;
            case INVTYPE_2HWEAPON:  return slot == EQUIPMENT_SLOT_MAINHAND || slot == EQUIPMENT_SLOT_OFFHAND;
            case INVTYPE_WEAPONMAINHAND: return slot == EQUIPMENT_SLOT_MAINHAND;
            case INVTYPE_WEAPONOFFHAND:
            case INVTYPE_SHIELD:
            case INVTYPE_HOLDABLE:  return slot == EQUIPMENT_SLOT_OFFHAND;
            case INVTYPE_RANGED:
            case INVTYPE_RANGEDRIGHT:
            case INVTYPE_THROWN:    return slot == EQUIPMENT_SLOT_MAINHAND || slot == EQUIPMENT_SLOT_RANGED;
            default:                return false;
        }
    }

    bool IsCollectible(ItemTemplate const* item)
    {
        if (!item || !item->DisplayInfoID || (item->Class != ITEM_CLASS_ARMOR && item->Class != ITEM_CLASS_WEAPON))
            return false;

        if (!sTransmogrification->IsAllowed(item->ItemId))
        {
            if (sTransmogrification->IsNotAllowed(item->ItemId) || !sTransmogrification->IsAllowedQuality(item->Quality))
                return false;
            if (item->Class == ITEM_CLASS_WEAPON && item->SubClass == ITEM_SUBCLASS_WEAPON_FISHING_POLE && !sTransmogrification->AllowFishingPoles)
                return false;
        }

        return std::any_of(std::begin(Slots), std::end(Slots), [item](uint8 slot) { return FitsSlot(*item, slot); });
    }

    bool IsPermanent(Item const& item)
    {
        return item.IsSoulBound() && !item.HasFlag(ITEM_FIELD_DYNAMIC_FLAGS, TemporaryBinding);
    }

    bool CanUseAppearance(Player const& player, ItemTemplate const& source, uint8 slot)
    {
        if (player.CanUseItem(&source) != EQUIP_ERR_OK)
            return false;

        // RequiredSkill on the template does not encode the weapon or armor proficiency.
        if (uint32 proficiency = Item::GetSkill(source.ItemId))
            if (!player.HasSkill(proficiency))
                return false;

        if (source.RequiredReputationFaction && uint32(player.GetReputationRank(source.RequiredReputationFaction)) < source.RequiredReputationRank)
            return false;

        if (slot == EQUIPMENT_SLOT_OFFHAND && source.Class == ITEM_CLASS_WEAPON)
        {
            if (!player.CanDualWield())
                return false;

            if (source.InventoryType == INVTYPE_2HWEAPON && (!player.CanTitanGrip()
                || source.SubClass == ITEM_SUBCLASS_WEAPON_STAFF || source.SubClass == ITEM_SUBCLASS_WEAPON_POLEARM))
                return false;
        }
        return true;
    }

    bool MatchesTarget(Player& player, Item const& target, ItemTemplate const& source)
    {
        ItemTemplate const* equipped = target.GetTemplate();
        if ((equipped->InventoryType == INVTYPE_2HWEAPON) != (source.InventoryType == INVTYPE_2HWEAPON))
            return false;

        return sTransmogrification->CanTransmogrifyItemWithItem(&player, equipped, &source);
    }

    bool CanInteract(Player& player, ObjectGuid guid)
    {
        Creature* vendor = player.GetNPCIfCanInteractWith(guid, UNIT_NPC_FLAG_NONE);
        return vendor && (vendor->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_TRANSMOGRIFIER)
            || vendor->GetScriptName() == "npc_transmogrifier");
    }

    bool AtVendor(Player& player, ObjectGuid openedVendor)
    {
        if (player.IsInCombat() || !player.IsAlive() || player.IsInFlight())
            return false;

        if (CanInteract(player, openedVendor) || (player.GetTarget() != openedVendor && CanInteract(player, player.GetTarget())))
            return true;

        // The stock interaction can open the transmog panel without selecting the vendor.
        auto check = [&player](Creature* npc) { return CanInteract(player, npc->GetGUID()); };
        Creature* vendor = nullptr;
        Trinity::CreatureSearcher<decltype(check)> searcher(&player, vendor, check);
        player.VisitNearbyObject(12.0f, searcher);
        return vendor != nullptr;
    }

    int64 GoldCost(Item const& item)
    {
        double base = sTransmogrification->GetSpecialPrice(item.GetTemplate());
        int64 scaled = int64(base * sTransmogrification->GetScaledCostModifier());
        return std::max<int64>(0, scaled + sTransmogrification->GetCopperCost());
    }

    void Send(Player& player, std::string const& message)
    {
        WorldPacket data;
        ChatHandler::BuildChatPacket(data, CHAT_MSG_WHISPER, LANG_ADDON, &player, &player,
            message, 0, "", DEFAULT_LOCALE, Wardrobe::Prefix);
        player.GetSession()->SendPacket(&data);
    }

    void SendResult(Player& player, uint32 request, char const* result)
    {
        Send(player, "RESULT " + std::to_string(request) + " " + result);
    }

    template<class Integer>
    bool ReadNumber(std::istringstream& stream, Integer& number)
    {
        std::string token;
        if (!(stream >> token) || token.size() > 20)
            return false;

        auto end = token.data() + token.size();
        auto parsed = std::from_chars(token.data(), end, number);
        return parsed.ec == std::errc() && parsed.ptr == end;
    }

    void ApplyAppearance(Player& player, Item* target, uint32 entry, uint8 slot)
    {
        sTransmogrification->SetFakeEntry(&player, entry, slot, target);
        target->UpdatePlayedTime(&player);
        target->SetNotRefundable(&player);
        target->ClearSoulboundTradeable(&player);
    }

    std::string SafeLabel(std::string name)
    {
        for (char& ch : name)
            if (ch == '|' || uint8(ch) < 32)
                ch = ' ';

        return name;
    }

#ifdef PRESETS
    uint64 OutfitSaveCost(Transmogrification::slotMap const& items)
    {
        if (items.empty())
            return 0;

        double base = 0;
        for (auto const& [slot, entry] : items)
            base += sTransmogrification->GetSpecialPrice(sObjectMgr->GetItemTemplate(entry));

        double scaled = base * sTransmogrification->GetSetCostModifier();
        double maximum = double(MAX_MONEY_AMOUNT) + 1;
        if (!std::isfinite(scaled))
            return uint64(maximum);

        double price = std::trunc(scaled) + sTransmogrification->GetSetCopperCost();
        return uint64(std::clamp(price, 0.0, maximum));
    }

    Transmogrification::slotMap CaptureOutfit(Player const& player, std::set<uint32> const& collected)
    {
        Transmogrification::slotMap look;
        for (uint8 slot : Slots)
        {
            Item const* equipped = player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!equipped)
                continue;

            uint32 visible = equipped->GetVisibleEntry();
            if (visible == equipped->GetEntry() && !collected.count(visible))
                continue;

            ItemTemplate const* appearance = sObjectMgr->GetItemTemplate(visible);
            if (IsCollectible(appearance) && FitsSlot(*appearance, slot) && CanUseAppearance(player, *appearance, slot))
                look.emplace(slot, visible);
        }
        return look;
    }

    void SendOutfits(Player& player, uint32 request, std::set<uint32> const& collected, ObjectGuid vendor)
    {
        auto* transmog = sTransmogrification;
        auto& names = transmog->presetByName[player.GetGUID()];
        auto& sets = transmog->presetById[player.GetGUID()];
        auto current = CaptureOutfit(player, collected);
        std::string id = std::to_string(request);
        bool hasRoom = names.size() < transmog->GetMaxSets();

        std::ostringstream header;
        header << "OUTFITS " << id << ' ' << AtVendor(player, vendor) << ' ' << hasRoom
               << ' ' << current.size() << ' ' << OutfitSaveCost(current);
        Send(player, header.str());

        for (auto const& [preset, rawName] : names)
        {
            auto items = sets.find(preset);
            if (items == sets.end() || items->second.empty())
                continue;

            std::string name = SafeLabel(rawName);
            utf8truncate(name, 40);
            std::string key = id + " " + std::to_string(preset);
            Send(player, "OUTFIT " + key + " " + name);

            std::ostringstream entries;
            entries << "LOOK " << key;
            for (auto const& [slot, entry] : items->second)
                if (std::find(std::begin(Slots), std::end(Slots), slot) != std::end(Slots))
                    entries << ' ' << uint32(slot) << ':' << entry;
            Send(player, entries.str());
        }

        Send(player, "OUTFITSEND " + id);
    }

    void SaveOutfit(Player& player, uint32 request, uint64 quotedPrice, std::string const& name,
        std::set<uint32> const& collected, ObjectGuid vendor)
    {
        if (!AtVendor(player, vendor))
            return SendResult(player, request, "VENDOR");

        std::wstring nameCheck;
        if (name.empty() || name.size() > 48 || name != SafeLabel(name)
            || !Utf8toWStr(std::string_view(name), nameCheck))
            return SendResult(player, request, "OUTFITNAME");

        auto* transmog = sTransmogrification;
        auto& names = transmog->presetByName[player.GetGUID()];
        auto& sets = transmog->presetById[player.GetGUID()];
        uint8 maxSets = transmog->GetMaxSets();
        if (names.size() >= maxSets)
            return SendResult(player, request, "OUTFITFULL");

        for (auto const& [id, existing] : names)
            if (existing == name)
                return SendResult(player, request, "OUTFITEXISTS");

        uint8 preset = 0;
        while (preset < maxSets && names.count(preset))
            ++preset;
        if (preset == maxSets)
            return SendResult(player, request, "OUTFITFULL");

        auto items = CaptureOutfit(player, collected);
        if (items.empty())
            return SendResult(player, request, "OUTFITEMPTY");

        uint64 price = OutfitSaveCost(items);
        if (price != quotedPrice)
            return SendResult(player, request, "OUTFITQUOTE");
        if (!player.HasEnoughMoney(price))
            return SendResult(player, request, "GOLD");

        std::ostringstream entries;
        for (auto const& [slot, entry] : items)
            entries << uint32(slot) << ' ' << entry << ' ';

        std::string escapedName = name;
        CharacterDatabase.EscapeString(escapedName);
        uint32 owner = player.GetGUID().GetCounter();
        std::string setData = entries.str();
        CharacterDatabase.DirectPExecute(
            "INSERT INTO custom_transmogrification_sets (Owner, PresetID, SetName, SetData) VALUES (%u, %u, '%s', '%s')",
            owner, uint32(preset), escapedName.c_str(), setData.c_str());
        QueryResult saved = CharacterDatabase.PQuery(
            "SELECT SetName, SetData FROM custom_transmogrification_sets WHERE Owner = %u AND PresetID = %u",
            owner, uint32(preset));
        if (!saved || saved->Fetch()[0].GetString() != name || saved->Fetch()[1].GetString() != setData)
            return SendResult(player, request, "OUTFITSAVEFAILED");

        if (price)
            player.ModifyMoney(-int64(price), false);
        names.emplace(preset, name);
        sets.insert_or_assign(preset, std::move(items));
        return SendResult(player, request, "OUTFITSAVED");
    }

    void UseOutfit(Player& player, uint32 request, uint8 preset, ObjectGuid vendor)
    {
        if (!AtVendor(player, vendor))
            return SendResult(player, request, "VENDOR");

        auto* transmog = sTransmogrification;
        auto& sets = transmog->presetById[player.GetGUID()];
        auto found = sets.find(preset);
        if (found == sets.end())
            return SendResult(player, request, "OUTFITMISSING");

        uint32 applied = 0;
        uint32 skipped = 0;
        for (auto const& [slot, entry] : found->second)
        {
            ItemTemplate const* source = sObjectMgr->GetItemTemplate(entry);
            if (!IsCollectible(source) || !FitsSlot(*source, slot))
            {
                ++skipped;
                continue;
            }

            Item* target = player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!target)
            {
                ++skipped;
                continue;
            }

            uint32 visible = target->GetVisibleEntry();
            if (visible == entry)
                continue;

            if (entry == target->GetEntry())
                transmog->DeleteFakeEntry(&player, slot, target);
            else
            {
                if (!CanUseAppearance(player, *source, slot) || !MatchesTarget(player, *target, *source))
                {
                    ++skipped;
                    continue;
                }

                ApplyAppearance(player, target, entry, slot);
            }
            ++applied;
        }

        std::ostringstream result;
        result << "RESULT " << request << " OUTFITUSED " << applied << ' ' << skipped;
        Send(player, result.str());
    }

    void DeleteOutfit(Player& player, uint32 request, uint8 preset)
    {
        auto* transmog = sTransmogrification;
        auto& names = transmog->presetByName[player.GetGUID()];
        auto& sets = transmog->presetById[player.GetGUID()];
        if (!names.count(preset))
            return SendResult(player, request, "OUTFITMISSING");

        CharacterDatabase.DirectPExecute("DELETE FROM custom_transmogrification_sets WHERE Owner = %u AND PresetID = %u",
            player.GetGUID().GetCounter(), uint32(preset));
        names.erase(preset);
        sets.erase(preset);
        SendResult(player, request, "OUTFITDELETED");
    }
#endif

    struct Appearance
    {
        ItemTemplate const* Item;
        std::string Name;
        std::wstring SortName;
        bool Compatible;
    };
}

void Wardrobe::RefreshEntries(Player const& player)
{
    _lastRefresh = getMSTime();
    if (QueryResult rows = CharacterDatabase.PQuery(
        "SELECT item_entry FROM account_wardrobe WHERE account_id = %u", player.GetSession()->GetAccountId()))
    {
        do
            _entries.insert(rows->Fetch()[0].GetUInt32());
        while (rows->NextRow());
    }
}

void Wardrobe::Load(Player& player)
{
    if (_loaded)
        return;

    RefreshEntries(player);
    _loaded = true;
    Scan(player);
    SaveNewEntries(player);
}

void Wardrobe::QueueScan(Item const& item)
{
    // Acquisition can set a refund or loot-trade flag after putting the item in the bags.
    // Wait until that operation has finished before checking the inventory.
    if (_loaded && !_needsScan && !_entries.count(item.GetEntry()) && IsCollectible(item.GetTemplate()))
        _needsScan = true;
}

void Wardrobe::CaptureBeforeRemoval(Player& player, Item const& item)
{
    if (_loaded)
    {
        Learn(item, player);
        SaveNewEntries(player);
    }
}

void Wardrobe::Learn(Item const& item, Player const& player)
{
    if (item.GetOwnerGUID() != player.GetGUID() || !IsPermanent(item) || !IsCollectible(item.GetTemplate()))
        return;

    if (_entries.insert(item.GetEntry()).second)
        _newEntries.insert(item.GetEntry());
}

void Wardrobe::Scan(Player const& player)
{
    _needsScan = false;
    player.DoForEachItem([this, &player](Item const* item)
    {
        Learn(*item, player);
        return false;
    });

    for (uint8 slot = 0; slot < VOID_STORAGE_MAX_SLOT; ++slot)
    {
        VoidStorageItem const* item = player.GetVoidStorageItem(slot);
        if (item && IsCollectible(sObjectMgr->GetItemTemplate(item->ItemEntry)) && _entries.insert(item->ItemEntry).second)
            _newEntries.insert(item->ItemEntry);
    }
}

void Wardrobe::SaveNewEntries(Player& player)
{
    if (_newEntries.empty())
        return;

    uint32 account = player.GetSession()->GetAccountId();
    std::string sql = "INSERT IGNORE INTO account_wardrobe (account_id, item_entry) VALUES ";
    bool first = true;
    for (uint32 entry : _newEntries)
    {
        if (!first)
            sql += ',';
        first = false;
        sql += '(' + std::to_string(account) + ',' + std::to_string(entry) + ')';
    }
    CharacterDatabase.DirectExecute(sql.c_str());
    _newEntries.clear();

    if (_subscribed && player.GetSession()->IsAddonRegistered(Prefix))
        Send(player, "CHANGED");
}

void Wardrobe::Update(Player& player)
{
    if (_needsScan)
    {
        Scan(player);
        SaveNewEntries(player);
    }
}

bool Wardrobe::Open(Player& player, Creature const& vendor, bool automatic)
{
    if ((automatic && !_subscribed) || !sWorld->getBoolConfig(CONFIG_ADDON_CHANNEL)
        || !player.GetSession()->IsAddonRegistered(Prefix))
        return false;

    _vendor = vendor.GetGUID();
    CloseGossipMenuFor(&player);
    Send(player, "OPEN");
    return true;
}

void Wardrobe::HandleMessage(Player& player, std::string const& message)
{
    if (!_loaded)
        return;

    if (message == "HELLO")
    {
        _subscribed = true;
        return;
    }

    if (GetMSTimeDiffToNow(_lastRequest) < RequestInterval)
        return;

    _lastRequest = getMSTime();
    std::istringstream stream(message);
    std::string command;
    uint32 request;
    if (!(stream >> command) || !ReadNumber(stream, request))
        return;

    if (command == "O" || command == "S" || command == "U" || command == "D")
    {
#ifdef PRESETS
        if (!sTransmogrification->GetEnableSets())
            return SendResult(player, request, "OUTFITDISABLED");

        if (command == "O")
        {
            Update(player);
            SendOutfits(player, request, _entries, _vendor);
        }
        else if (command == "S")
        {
            uint64 price;
            if (!ReadNumber(stream, price))
                return SendResult(player, request, "OUTFITQUOTE");

            std::string name;
            std::getline(stream >> std::ws, name);
            Update(player);
            SaveOutfit(player, request, price, name, _entries, _vendor);
        }
        else
        {
            uint32 preset;
            std::string extra;
            if (!ReadNumber(stream, preset) || preset > std::numeric_limits<uint8>::max() || (stream >> extra))
                return SendResult(player, request, "OUTFITMISSING");

            if (command == "U")
                UseOutfit(player, request, uint8(preset), _vendor);
            else
                DeleteOutfit(player, request, uint8(preset));
        }
#else
        SendResult(player, request, "OUTFITDISABLED");
#endif
        return;
    }

    uint32 slot;
    if (!ReadNumber(stream, slot) || std::find(std::begin(Slots), std::end(Slots), slot) == std::end(Slots))
        return;

    if (command == "L" || command == "G")
    {
        uint32 page;
        uint32 compatibleOnly;
        if (!ReadNumber(stream, page) || !ReadNumber(stream, compatibleOnly) || compatibleOnly > 1)
            return;

        std::string search;
        std::getline(stream >> std::ws, search);
        if (search.size() <= MaxSearchBytes)
        {
            Update(player);
            if (GetMSTimeDiffToNow(_lastRefresh) >= RefreshInterval)
                RefreshEntries(player);
            _subscribed = true;
            SendPage(player, request, uint8(slot), page, command == "G" ? GalleryPageSize : LegacyPageSize, compatibleOnly != 0, search);
        }
    }
    else if (command == "A")
    {
        uint32 target;
        uint32 source;
        std::string extra;
        if (ReadNumber(stream, target) && ReadNumber(stream, source) && !(stream >> extra))
            Apply(player, request, uint8(slot), target, source);
    }
}

void Wardrobe::SendPage(Player& player, uint32 request, uint8 slot, uint32 page, uint32 pageSize, bool compatibleOnly, std::string const& search)
{
    Item const* target = player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
    uint32 visible = target ? target->GetVisibleEntry() : 0;
    ItemTemplate const* equippedLook = sObjectMgr->GetItemTemplate(visible);
    uint32 visibleDisplay = equippedLook ? equippedLook->DisplayInfoID : 0;

    std::wstring needle;
    if (!search.empty() && !Utf8toWStr(std::string_view(search), needle))
    {
        SendResult(player, request, "SEARCH");
        return;
    }
    wstrToLower(needle);

    std::map<uint32, Appearance> byDisplay;
    for (uint32 entry : _entries)
    {
        ItemTemplate const* item = sObjectMgr->GetItemTemplate(entry);
        if (!IsCollectible(item) || !FitsSlot(*item, slot))
            continue;

        bool usable = CanUseAppearance(player, *item, slot);
        bool compatible = usable && target && MatchesTarget(player, *target, *item);
        bool current = item->DisplayInfoID == visibleDisplay;
        if (compatibleOnly && (!usable || (target && !compatible && !current)))
            continue;

        std::string name = SafeLabel(item->Name1);
        std::wstring sortName;
        if (Utf8toWStr(std::string_view(name), sortName))
            wstrToLower(sortName);
        if (!needle.empty() && sortName.find(needle) == std::wstring::npos)
            continue;

        auto existing = byDisplay.find(item->DisplayInfoID);
        if (existing == byDisplay.end() || (!existing->second.Compatible && compatible))
            byDisplay.insert_or_assign(item->DisplayInfoID, Appearance{ item, std::move(name), std::move(sortName), compatible });
    }

    std::vector<Appearance const*> appearances;
    for (auto const& pair : byDisplay)
        appearances.push_back(&pair.second);
    std::sort(appearances.begin(), appearances.end(), [](Appearance const* a, Appearance const* b)
    {
        if (a->SortName != b->SortName)
            return a->SortName < b->SortName;
        return a->Item->ItemId < b->Item->ItemId;
    });

    uint32 pages = std::max<uint32>(1, (appearances.size() + pageSize - 1) / pageSize);
    page = std::max<uint32>(1, std::min(page, pages));

    uint32 original = target ? target->GetEntry() : 0;
    std::string id = std::to_string(request);
    std::ostringstream header;
    header << "PAGE " << id << ' ' << page << ' ' << pages << ' ' << appearances.size()
           << ' ' << (target ? target->GetGUID().GetCounter() : 0)
           << ' ' << original << ' ' << visible
           << ' ' << (target ? GoldCost(*target) : 0) << ' ' << AtVendor(player, _vendor)
           << ' ' << (sTransmogrification->RequireToken ? sTransmogrification->TokenEntry : 0)
           << ' ' << (sTransmogrification->RequireToken ? sTransmogrification->TokenAmount : 0);
    Send(player, header.str());

    size_t end = std::min<size_t>(size_t(page) * pageSize, appearances.size());
    for (size_t i = size_t(page - 1) * pageSize; i < end; ++i)
    {
        Appearance const& appearance = *appearances[i];
        std::string name = appearance.Name;
        // Leave room for the packet fields even for four-byte characters.
        utf8truncate(name, 44);
        uint32 state = appearance.Item->DisplayInfoID == visibleDisplay ? 2 : uint32(appearance.Compatible);
        Send(player, "ITEM " + id + " " + std::to_string(appearance.Item->ItemId) + " "
            + std::to_string(state) + " " + name);
    }
    Send(player, "END " + id);
}

void Wardrobe::Apply(Player& player, uint32 request, uint8 slot, uint32 targetGuid, uint32 sourceEntry)
{
    if (!AtVendor(player, _vendor))
        return SendResult(player, request, "VENDOR");

    Item* target = player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
    if (!target || target->GetGUID().GetCounter() != targetGuid)
        return SendResult(player, request, "GEAR");

    if (!sourceEntry)
    {
        if (target->GetVisibleEntry() != target->GetEntry() || sTransmogrification->GetFakeEntry(target->GetGUID()))
            sTransmogrification->DeleteFakeEntry(&player, slot, target);
        return SendResult(player, request, "RESET");
    }

    ItemTemplate const* source = sObjectMgr->GetItemTemplate(sourceEntry);
    if (!_entries.count(sourceEntry) || !IsCollectible(source) || !FitsSlot(*source, slot)
        || !CanUseAppearance(player, *source, slot) || !MatchesTarget(player, *target, *source))
        return SendResult(player, request, "INCOMPATIBLE");
    if (ItemTemplate const* equippedLook = sObjectMgr->GetItemTemplate(target->GetVisibleEntry()))
        if (equippedLook->DisplayInfoID == source->DisplayInfoID)
            return SendResult(player, request, "OK");

    int64 cost = GoldCost(*target);
    if (!player.HasEnoughMoney(cost))
        return SendResult(player, request, "GOLD");

    if (sTransmogrification->RequireToken)
    {
        uint32 token = sTransmogrification->TokenEntry;
        uint32 count = sTransmogrification->TokenAmount;
        uint64 available = 0;
        std::vector<Item*> tokens;
        // Only spend tokens from the backpack or bags. The equipped item cannot be consumed.
        if (count)
            player.DoForEachItem([&](Item* item)
            {
                if (item->GetEntry() == token && !item->IsInTrade())
                {
                    tokens.push_back(item);
                    available += item->GetCount();
                }
                return available >= count;
            }, true, true, false, false, false);

        if (available < count)
            return SendResult(player, request, "TOKEN");
        for (Item* item : tokens)
            player.DestroyItemCount(item, count, true);
    }

    if (cost)
        player.ModifyMoney(-cost, false);

    ApplyAppearance(player, target, sourceEntry, slot);
    return SendResult(player, request, "OK");
}
