#ifndef WARDROBE_H
#define WARDROBE_H

#include "ObjectGuid.h"

#include <set>
#include <string>

class Creature;
class Item;
class Player;

class Wardrobe
{
public:
    static constexpr char Prefix[] = "MoPWardrobe";

    void Load(Player& player);
    void Update(Player& player);
    void QueueScan(Item const& item);
    void QueueVoidScan() { _needsScan = _loaded; }
    void CaptureBeforeRemoval(Player& player, Item const& item);
    bool Open(Player& player, Creature const& vendor, bool automatic = false);
    void HandleMessage(Player& player, std::string const& message);

private:
    void Learn(Item const& item, Player const& player);
    void Scan(Player const& player);
    void RefreshEntries(Player const& player);
    void SaveNewEntries(Player& player);
    void SendPage(Player& player, uint32 request, uint8 slot, uint32 page, uint32 pageSize, bool compatibleOnly, std::string const& search);
    void Apply(Player& player, uint32 request, uint8 slot, uint32 target, uint32 source);

    std::set<uint32> _entries;
    std::set<uint32> _newEntries;
    ObjectGuid _vendor;
    uint32 _lastRequest = 0;
    uint32 _lastRefresh = 0;
    bool _loaded = false;
    bool _needsScan = false;
    bool _subscribed = false;
};

#endif
