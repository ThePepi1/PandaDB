#pragma once
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "IIndex.h"

namespace indexing {

    class IndexFactory {
    public:
        // receives the directory the index owns
        using Creator = std::function<std::unique_ptr<IIndex>(const std::string& dir)>;

        static IndexFactory& instance();

        // false when the name is already taken
        bool register_index(const std::string& name, Creator creator);

        // nullptr when no index is registered under that name
        std::unique_ptr<IIndex> create(const std::string& name, const std::string& dir) const;

        std::vector<std::string> registered() const;

    private:
        std::unordered_map<std::string, Creator> creators_;
    };

    // Registers the indexes that ship with PandaDB ("linear", "vamana"). Safe to call many times.
    // To add your own index, add one line to register_builtin_indexes() in src/registerIndexes.cpp.
    void register_builtin_indexes();
}
