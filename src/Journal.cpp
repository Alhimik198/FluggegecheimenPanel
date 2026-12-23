// SPDX-License-Identifier: GPL-3.0-or-later
#include "Journal.h"

#include <algorithm>
#include <cctype>

namespace FluggegecheimenPanel
{
    void Journal::Add(JournalEntry entry)
    {
        std::scoped_lock lock(mutex_);
        const auto it = std::find_if(entries_.begin(), entries_.end(), [&](const JournalEntry& e) { return e.refFormID == entry.refFormID; });
        if (it != entries_.end()) {
            entry.times = it->branchOnly && !entry.branchOnly ? 1 : it->times + 1;  // branches first, now the whole plant
            if (entry.size <= 0.0f) {
                entry.size = it->size;
            }
            entries_.erase(it);
        }
        entries_.push_front(std::move(entry));
        if (entries_.size() > kMax) {
            entries_.pop_back();
        }
    }

    void Journal::SetState(std::uint32_t refFormID, bool canRestore, bool excluded)
    {
        std::scoped_lock lock(mutex_);
        for (auto& e : entries_) {
            if (e.refFormID == refFormID) {
                e.canRestore = canRestore;
                e.excluded = excluded;
            }
        }
    }

    void Journal::Clear()
    {
        std::scoped_lock lock(mutex_);
        entries_.clear();
    }

    std::vector<JournalEntry> Journal::Snapshot() const
    {
        std::scoped_lock lock(mutex_);
        return { entries_.begin(), entries_.end() };
    }

    std::string NormalizeModel(std::string m)
    {
        for (auto& c : m) {
            c = c == '/' ? '\\' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        while (!m.empty() && std::isspace(static_cast<unsigned char>(m.back()))) {
            m.pop_back();
        }
        m.erase(0, std::min(m.find_first_not_of(" \t"), m.size()));
        if (m.starts_with("meshes\\")) {
            m.erase(0, 7);
        }
        return m;
    }

    std::string BestName(const std::string& name, const std::string& editorID, const std::string& model)
    {
        if (!name.empty()) {
            return name;
        }
        if (!editorID.empty()) {
            return editorID;
        }
        const auto  slash = model.find_last_of("\\/");
        std::string file = slash == std::string::npos ? model : model.substr(slash + 1);
        if (const auto dot = file.rfind('.'); dot != std::string::npos && dot > 0) {
            file.resize(dot);
        }
        return file.empty() ? "?" : file;
    }
}
