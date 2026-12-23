// SPDX-License-Identifier: MIT
// Public API of FluggegecheimenCore for other SKSE plugins.
// This header alone is MIT-licensed so it can be copied into any project.
//
// Usage (from kPostLoad or later, e.g. in your kDataLoaded handler):
//     if (auto* fg = FluggegecheimenAPI::GetAPI()) {
//         fg->BreakRef(ref->GetFormID(), nullptr, nullptr, 1.0f);
//     }
// All calls are thread-safe: the actual breaking is queued to the game's main thread.
#pragma once

#include <cstdint>

#ifndef FLUGGEGECHEIMEN_API_IMPL  // the plugin itself does not need the lookup helper
#ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#    define NOMINMAX
#endif
#include <Windows.h>

#include <initializer_list>
#endif

namespace FluggegecheimenAPI
{
    inline constexpr std::uint32_t kInterfaceVersion = 2;   // what GetAPI() asks for (IV2); IV1 is still served
    inline constexpr std::uint32_t kInterfaceVersion3 = 3;  // what GetAPI3() asks for (IV3, Fluggegecheimen 1.6.0+)
    inline constexpr std::uint32_t kInterfaceVersion6 = 6;  // what GetAPI6() asks for (IV6, FluggegecheimenCore 1.9.0+)
    inline constexpr std::uint32_t kInterfaceVersion5 = 5;  // what GetAPI5() asks for (IV5, FluggegecheimenCore 1.8.1+)
    inline constexpr std::uint32_t kInterfaceVersion4 = 4;  // what GetAPI4() asks for (IV4, Fluggegecheimen 1.8.0+)

    enum class Result : std::uint32_t
    {
        Queued = 0,      // accepted, the object breaks on the next main-thread update
        InvalidRef,      // no such reference / not a reference
        NotLoaded,       // reference has no 3D (not in a loaded cell) or is disabled
        NotBreakable,    // rejected by the classifier (see CanBreak for the reason)
        AlreadyBroken,
        NotATree,        // BreakBranch on something that is not a tree or bush, or a plant whose model has no boughs (break it whole)
        Disabled         // the mod is switched off in its ini
    };

    // Object kinds reported in BrokenCallback
    enum class Kind : std::uint32_t
    {
        None = 0, Tree, Bush, Rock, Furniture, Container, Pottery, Generic
    };

    // Called on the main thread after an object (or one of its branches) broke.
    // branchOnly = true: only one bough came off, the object itself is still there.
    using BrokenCallback = void (*)(std::uint32_t refFormID, Kind kind, bool branchOnly, void* userData);

    class IV1
    {
    public:
        [[nodiscard]] virtual std::uint32_t GetVersion() const = 0;

        // Breaks the object at once, ignoring its HP. hitPoint/hitDir: world space, 3 floats each, may be null
        // (null point = object centre, null dir = from the player / downwards). force: impulse scale, 1 = normal.
        virtual Result BreakRef(std::uint32_t refFormID, const float* hitPoint, const float* hitDir, float force) = 0;

        // Knocks one bough off a tree/bush; the one nearest to hitPoint (null = random). The tree stays.
        virtual Result BreakBranch(std::uint32_t refFormID, const float* hitPoint, const float* hitDir, float force) = 0;

        // Whether the object can break; reasonBuf (optional) receives the rejection reason ("OK" if breakable).
        virtual bool CanBreak(std::uint32_t refFormID, char* reasonBuf, std::uint32_t reasonBufSize) = 0;

        [[nodiscard]] virtual bool IsBroken(std::uint32_t refFormID) = 0;

        // Brings a broken object back (removes its debris record and enables it). Queued to the main thread.
        virtual bool RestoreRef(std::uint32_t refFormID) = 0;

        virtual void AddBrokenListener(BrokenCallback callback, void* userData) = 0;
        virtual void RemoveBrokenListener(BrokenCallback callback, void* userData) = 0;

    protected:
        ~IV1() = default;
    };

    // Version 2: breaking along a ray (also plants without collision, as the game's own hits can't reach them)
    // and the bough count. Coordinates: world space, 3 floats each.
    class IV2 : public IV1
    {
    public:
        // Breaks the first breakable object on the segment start -> end, hit where the ray meets it.
        // branchOnly: only knock off the bough there (trees/bushes; anything else breaks whole).
        // Queued to the main thread: Queued only means the request was accepted; the event/listener tells what broke.
        virtual Result BreakAlongRay(const float* start, const float* end, float force, bool branchOnly) = 0;

        // MAIN THREAD ONLY (SKSE task, Papyrus native, game hooks). First breakable object on the segment,
        // 0 if none; outHitPoint (optional, 3 floats) receives where the ray met it.
        virtual std::uint32_t FindBreakableAlongRay(const float* start, const float* end, float* outHitPoint) = 0;

        // How many boughs this tree/bush has lost (kept across saves); 0 for anything else.
        [[nodiscard]] virtual std::int32_t GetBrokenBranchCount(std::uint32_t refFormID) = 0;

        // Undo everything this mod keeps in the save: every broken object comes back, every tree regains its
        // boughs, all pieces go. Queued (any thread); returns how many objects/trees it will restore.
        // Call it, then save, before uninstalling the mod.
        virtual std::int32_t RestoreAll() = 0;

    protected:
        ~IV2() = default;
    };


    // ---- Version 3: damage with HP and elements, worn gear, runtime switches -------------------------------

    enum class Element : std::uint32_t
    {
        None = 0,  // plain physical damage
        Fire,      // more damage to wood/plants, sets them burning for a few seconds
        Frost,     // more damage to pottery/rock, makes the object brittle (extra damage from later hits)
        Shock      // more damage to trees (splits them)
    };

    enum class GearSlot : std::uint32_t
    {
        Body = 0, Head, Hands, Feet, Shield
    };

    // Runtime switches (they last until the game is closed or the ini is reloaded; the ini is not rewritten)
    enum class Toggle : std::uint32_t
    {
        GameHitDetection = 0,  // objects take damage from the game's own hits, arrows, spells, shouts
        ElementEffects,        // fire / frost / lightning effects
        GearDamage,            // armour and shields wear out at all (master switch, also for the API calls)
        GameGearDetection,     // gear wears out from the game's own hits (off = only DamageGear/BreakGear)
        GearDamagePlayer,      // the player's gear too
        GearShatter,           // small pieces fly off worn gear on hits (off = only dents)
        PropDents              // (IV4) hits that do not break a prop leave dents
    };

    // Called on the main thread when a worn piece is worn through (durability 0). It stays on the actor, dented.
    using GearBrokenCallback = void (*)(std::uint32_t actorFormID, std::uint32_t armorFormID, GearSlot slot, void* userData);

    class IV3 : public IV2
    {
    public:
        // Damage that uses the object's HP (and the element's effect); the object breaks only when its HP runs out.
        // Works with GameHitDetection off (that only stops the game's own hits). hitPoint/hitDir may be null.
        // Queued to the main thread: Queued means accepted, not broken.
        virtual Result DamageRef(std::uint32_t refFormID, float damage, Element element, const float* hitPoint, const float* hitDir) = 0;

        // HP left (an object never hit has full HP); outMaxHp (optional) receives the full HP.
        // -1 if the object cannot break.
        virtual float GetRefHealth(std::uint32_t refFormID, float* outMaxHp) = 0;

        // Wear on the piece the actor wears in that slot: a dent at a random spot (sometimes a chip flies off).
        // At durability 0 it is worn through and takes no more marks; it is never taken off.
        // false: no such actor, nothing worn there, or gear damage is off. Queued to the main thread.
        virtual bool DamageGear(std::uint32_t actorFormID, GearSlot slot, float damage, Element element) = 0;

        // Durability left of that worn piece; outMax (optional) receives the full durability.
        // -1 if nothing is worn there. A piece never hit has full durability.
        virtual float GetGearDurability(std::uint32_t actorFormID, GearSlot slot, float* outMax) = 0;

        // Wears the piece in that slot through at once (several heavy dents and chips). Queued to the main thread.
        virtual bool BreakGear(std::uint32_t actorFormID, GearSlot slot) = 0;

        virtual void AddGearBrokenListener(GearBrokenCallback callback, void* userData) = 0;
        virtual void RemoveGearBrokenListener(GearBrokenCallback callback, void* userData) = 0;

        [[nodiscard]] virtual bool GetToggle(Toggle t) = 0;
        virtual void SetToggle(Toggle t, bool on) = 0;

    protected:
        ~IV3() = default;
    };

    // ---- Version 4: dents in objects (furniture, containers, fences, rocks...) ------------------------------
    class IV4 : public IV3
    {
    public:
        // A dent where hitPoint is (null = middle of the object), pressed along hitDir (null = from the player).
        // radius: world units, 0 = the ini's fPropDentSize. chips: small pieces fly off. Ignores HP and the
        // PropDents switch; the object stays. Saved with the game. Trees and bushes: NotBreakable.
        // Queued to the main thread (one dent at a time per object: Queued while one is under way).
        virtual Result DentRef(std::uint32_t refFormID, const float* hitPoint, const float* hitDir, float radius, bool chips) = 0;

        // How many dents the object has (kept in the save)
        [[nodiscard]] virtual std::int32_t GetDentCount(std::uint32_t refFormID) = 0;

        // The object looks whole again (its dents are forgotten). Queued to the main thread.
        virtual bool ClearDents(std::uint32_t refFormID) = 0;

    protected:
        ~IV4() = default;
    };

    // ---- Version 5: gear repair ----------------------------------------------------------------------------
    class IV5 : public IV4
    {
    public:
        // The piece worn in that slot gets its full durability back and loses its dents. Queued to the main thread.
        // false: no such actor or nothing worn there.
        virtual bool RepairGear(std::uint32_t actorFormID, GearSlot slot) = 0;

    protected:
        ~IV5() = default;
    };

    // ---- Version 6: settings, inspector, highlight, exclusions (what a settings panel needs) ----------------
    enum class SettingType : std::uint32_t
    {
        Bool = 0,  // 0 or 1
        Int,
        Float
    };

    struct SettingInfo
    {
        const char* name;     // ini key, e.g. "fTreeHP"; valid until the game closes
        const char* section;  // ini section, e.g. "Categories"
        SettingType type;
        float       minValue;
        float       maxValue;
        float       defaultValue;
    };

    // What the framework knows about an object. Texts are UTF-8, empty if unknown.
    struct RefInfo
    {
        std::uint32_t structSize;    // set to sizeof(RefInfo) before the call
        std::uint32_t refFormID;
        std::uint32_t baseFormID;
        std::uint32_t formType;      // type of the base object
        Kind          kind;
        std::uint32_t breakable;     // 0/1
        std::uint32_t chipsOnly;     // 1 = a big rock: pieces come off, it never breaks
        std::uint32_t broken;        // 1 = broken now (see RestoreRef)
        float         health;
        float         maxHealth;
        float         size;          // diagonal, game units; 0 if it has no 3D now
        std::int32_t  dents;
        std::int32_t  lostBoughs;
        char          reason[32];    // "OK" or why it does not break ("Blacklisted" = in the exclusions)
        char          name[128];
        char          editorID[128]; // often empty without powerofthree's Tweaks
        char          plugin[64];    // file the base object comes from
        char          model[260];    // for AddExclusion
    };

    struct HighlightMark
    {
        std::uint32_t refFormID;
        float         center[3];  // world space
        float         radius;
        std::uint32_t breakable;  // 0/1
    };

    struct Stats
    {
        std::uint32_t structSize;    // set to sizeof(Stats) before the call
        std::uint32_t activePieces;
        std::uint32_t stumps;
        std::uint32_t brokenObjects; // kept in the save
        std::uint32_t cachedMeshes;
    };

    enum HighlightFlags : std::uint32_t
    {
        kHighlightOff = 0,
        kHighlightBreakable = 1u << 0,  // green = breaks, yellow = only chips, violet = in the exclusions
        kHighlightProtected = 1u << 1   // also what does not break, red
    };

    class IV6 : public IV5
    {
    public:
        // Settings by ini key. A change applies at once; SaveSettings writes the changed keys to the ini (its
        // comments stay). A game load saves them too, then reads the ini again.
        [[nodiscard]] virtual std::uint32_t GetSettingCount() = 0;
        virtual bool GetSettingInfo(std::uint32_t index, SettingInfo* out) = 0;
        virtual bool GetSetting(const char* name, float* outValue) = 0;
        virtual bool SetSetting(const char* name, float value) = 0;  // clamped to the allowed range
        virtual bool SaveSettings() = 0;
        virtual bool ReloadSettings() = 0;  // reads the ini again, drops unsaved changes
        virtual void ResetSettings() = 0;   // defaults (the language stays); not saved until SaveSettings

        // MAIN THREAD ONLY. Object under the crosshair (up to 600 units, also plants without collision), 0 if none.
        virtual std::uint32_t GetCrosshairRef() = 0;
        // MAIN THREAD ONLY. Also works for a broken object. false: no such reference.
        virtual bool GetRefInfo(std::uint32_t refFormID, RefInfo* out) = 0;

        // Tints objects around the player. flags: HighlightFlags; range in game units (200-6000).
        // Not kept in the ini or the save.
        virtual void SetHighlight(std::uint32_t flags, float range) = 0;
        virtual void SetSelectedRef(std::uint32_t refFormID) = 0;  // tinted cyan while the highlight is on, 0 = none
        // The tinted objects; returns how many were written to out.
        virtual std::uint32_t GetHighlightMarks(HighlightMark* out, std::uint32_t capacity) = 0;

        // Exclusions: models that never break (saved at once in <plugin>_blacklist.txt). false: already / not there.
        virtual bool AddExclusion(const char* model) = 0;
        virtual bool RemoveExclusion(const char* model) = 0;
        [[nodiscard]] virtual std::uint32_t GetExclusionCount() = 0;
        virtual bool GetExclusion(std::uint32_t index, char* buf, std::uint32_t bufSize) = 0;

        virtual void GetStats(Stats* out) = 0;
        virtual void ClearPieces() = 0;  // removes all debris. Queued to the main thread.

    protected:
        ~IV6() = default;
    };

    using RequestPluginAPIFn = void* (*)(std::uint32_t interfaceVersion);

#ifndef FLUGGEGECHEIMEN_API_IMPL
    inline void* RequestAPI(std::uint32_t version)
    {
        // The full mod first: when both are installed, FluggegecheimenCore stays idle and serves nothing
        for (const wchar_t* name : { L"Fluggegecheimen.dll", L"FluggegecheimenCore.dll" }) {
            if (HMODULE mod = ::GetModuleHandleW(name)) {
                if (auto fn = reinterpret_cast<RequestPluginAPIFn>(::GetProcAddress(mod, "RequestPluginAPI"))) {
                    if (void* api = fn(version)) {
                        return api;
                    }
                }
            }
        }
        return nullptr;
    }

    // Null if neither Fluggegecheimen nor FluggegecheimenCore is loaded and active.
    inline IV2* GetAPI() { return static_cast<IV2*>(RequestAPI(kInterfaceVersion)); }

    // Null also when the installed version is older than 1.6.0 (no IV3).
    inline IV3* GetAPI3() { return static_cast<IV3*>(RequestAPI(kInterfaceVersion3)); }

    // Null also when the installed version is older than 1.8.0 (no IV4).
    inline IV4* GetAPI4() { return static_cast<IV4*>(RequestAPI(kInterfaceVersion4)); }

    // Null also when the installed version is older than 1.8.1 (no IV5).
    inline IV5* GetAPI5() { return static_cast<IV5*>(RequestAPI(kInterfaceVersion5)); }

    // Null also when the installed version is older than 1.9.0 (no IV6), and before kDataLoaded.
    inline IV6* GetAPI6() { return static_cast<IV6*>(RequestAPI(kInterfaceVersion6)); }
#endif
}
