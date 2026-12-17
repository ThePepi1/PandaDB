#pragma once
#include <string>

#include "../../includes/IIndex.h"

namespace indexing {

    // Exact brute force index over a LinearStorage of raw vectors (id == position).
    // Space uses it as the warm-up index until a bulk-built index (Vamana) has enough vectors.
    class LinearIndex : public IIndex {
        std::string dir;
        std::string storagePath() const;
    public:
        explicit LinearIndex(std::string dir);

        std::string_view name() const override { return "linear"; }
        bool needsBulkBuild() const override { return false; }
        bool exists() const override;
        std::size_t size() override;

        void build(DataStructures::INodeStream& nodes, IndexContext& ctx) override;
        std::size_t add(const data::IVector& vector, IndexContext& ctx) override;
        std::vector<SearchHit> search(const data::IVector& query, std::size_t k, IndexContext& ctx) override;
        std::unique_ptr<DataStructures::INodeStream> nodes(data::FactoryVector& factory) override;
        void drop() override;
    };
}
