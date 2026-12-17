#include "../includes/IndexFactory.h"
#include "../Linear/includes/LinearIndex.h"
#include "../Vamana/includes/VamanaIndex.h"

#include <iostream>
#include <mutex>

namespace indexing {

    namespace {
        void add(const std::string& name, IndexFactory::Creator creator) {
            if (!IndexFactory::instance().register_index(name, std::move(creator)))
                std::cerr << "[index] '" << name << "' je vec registrovan, preskacem\n";
        }
    }

    void register_builtin_indexes() {
        static std::once_flag once;
        std::call_once(once, [] {
            add("linear", [](const std::string& dir) { return std::make_unique<LinearIndex>(dir); });
            add("vamana", [](const std::string& dir) { return std::make_unique<VamanaIndex>(dir); });
        });
    }
}
