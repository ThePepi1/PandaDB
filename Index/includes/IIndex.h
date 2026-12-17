#pragma once
#include <cstddef>
#include <memory>
#include <string_view>
#include <vector>

#include "Vector/IVector.h"
#include "Vector/FactoryVector.h"
#include "IMetrics.h"
#include "../../Data/Space/includes/metadata.h"
#include "../../Data/VectorStream/includes/NodeStream.h"

namespace indexing {

    struct SearchHit {
        std::size_t id;
        double distance;
        std::unique_ptr<data::IVector> vector;
    };

    // What Space lends to an index on every call. Anything index specific (graphs, codebooks,
    // PQ codes, ...) is owned and persisted by the index itself.
    struct IndexContext {
        data::FactoryVector&            factory;
        metrics::IMetrics&              metric;
        const DataStructures::Metadata& metadata;
    };

    // Contract every index follows:
    //  - ids are global, dense and 0-based: the n-th vector ever added gets id n
    //  - an index owns one directory and keeps all of its files inside it
    class IIndex {
    public:
        virtual ~IIndex() = default;

        // name the index is registered under in IndexFactory
        virtual std::string_view name() const = 0;

        // true  -> the index can only be bulk built from many vectors at once. Space keeps
        //          vectors in a LinearIndex until metadata.startSize, then calls build().
        // false -> the index can grow from empty one add() at a time.
        virtual bool needsBulkBuild() const = 0;

        // true when the index has data on disk that can be loaded
        virtual bool exists() const = 0;

        virtual std::size_t size() = 0;

        // Replaces whatever the index held with the nodes of the stream. Node ids are kept.
        // Neighbors in the incoming nodes are ignored.
        virtual void build(DataStructures::INodeStream& nodes, IndexContext& ctx) = 0;

        // Inserts one vector and returns its id.
        virtual std::size_t add(const data::IVector& vector, IndexContext& ctx) = 0;

        // Up to k hits, closest first.
        virtual std::vector<SearchHit> search(const data::IVector& query, std::size_t k, IndexContext& ctx) = 0;

        // Every stored (id, vector) in id order. Used to move data into another index
        // (Linear -> Vamana) and to rebuild an index from itself. The stream keeps the index's
        // files open, so destroy it before calling drop().
        virtual std::unique_ptr<DataStructures::INodeStream> nodes(data::FactoryVector& factory) = 0;

        // Deletes every file of this index.
        virtual void drop() = 0;
    };
}
