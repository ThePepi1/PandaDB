#include "../includes/IndexFactory.h"

#include <algorithm>

namespace indexing {

    IndexFactory& IndexFactory::instance() {
        static IndexFactory factory;
        return factory;
    }

    bool IndexFactory::register_index(const std::string& name, Creator creator) {
        return creators_.emplace(name, std::move(creator)).second;
    }

    std::unique_ptr<IIndex> IndexFactory::create(const std::string& name, const std::string& dir) const {
        auto it = creators_.find(name);
        if (it == creators_.end()) return nullptr;
        return it->second(dir);
    }

    std::vector<std::string> IndexFactory::registered() const {
        std::vector<std::string> names;
        names.reserve(creators_.size());
        for (const auto& [name, creator] : creators_) names.push_back(name);
        std::sort(names.begin(), names.end());
        return names;
    }
}
