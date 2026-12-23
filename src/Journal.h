// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace FluggegecheimenPanel
{
    // What broke lately, newest first (this session only)
    struct JournalEntry
    {
        std::uint32_t refFormID{ 0 };
        std::uint32_t baseFormID{ 0 };
        std::uint32_t kind{ 0 };
        bool          branchOnly{ false };  // only branches came off so far
        std::uint32_t times{ 1 };           // events of this object merged into the entry
        float         size{ 0.0f };
        std::string   name;
        std::string   editorID;
        std::string   plugin;
        std::string   model;
        std::string   gameTime;
        // kept up to date while the Exclusions tab is open
        bool          canRestore{ true };
        bool          excluded{ false };
    };

    class Journal
    {
    public:
        static constexpr std::size_t kMax = 100;

        // The same object again: its entry moves to the top
        void Add(JournalEntry entry);
        void SetState(std::uint32_t refFormID, bool canRestore, bool excluded);
        void Clear();
        [[nodiscard]] std::vector<JournalEntry> Snapshot() const;

    private:
        mutable std::mutex       mutex_;
        std::deque<JournalEntry> entries_;
    };

    // The form the core keeps model paths in: lower case, backslashes, without "meshes\\"
    [[nodiscard]] std::string NormalizeModel(std::string model);

    // Display name, else editor ID, else the model's file name
    [[nodiscard]] std::string BestName(const std::string& name, const std::string& editorID, const std::string& model);
}
