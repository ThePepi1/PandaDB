#pragma once
#include <memory>
#include <vector>

#include "../../Data/VectorStream/includes/NodeStream.h"
#include "../../Data/VectorStream/includes/VectorStreams.h"

namespace indexing {

    // Node stream that also owns the storage it reads from, so an index can hand out
    // a stream without the caller keeping the storage alive.
    template<typename Storage>
    class OwningNodeStream : public DataStructures::INodeStream {
        std::unique_ptr<Storage> storage;
        std::unique_ptr<DataStructures::INodeStream> inner;
    public:
        OwningNodeStream(std::unique_ptr<Storage> storage, std::unique_ptr<DataStructures::INodeStream> inner)
            : storage(std::move(storage)), inner(std::move(inner)) {}

        std::vector<std::shared_ptr<DataStructures::Node>> getVectors(size_t count) override { return inner->getVectors(count); }
        bool hasNext() override { return inner->hasNext(); }
        std::shared_ptr<DataStructures::Node> next() override { return inner->next(); }
        void reset() override { inner->reset(); }
        int getDim() const override { return inner->getDim(); }
        long long getSize() const override { return inner->getSize(); }
    };

    // Shows a node stream as a vector stream (the reverse of StreamTransletor), so the KMeans
    // Trainer can train straight from an index's nodes. No copies: each vector shares
    // ownership with its node.
    class NodeVectorStream : public DataStructures::IVectorStream {
        DataStructures::INodeStream& nodes;
    public:
        explicit NodeVectorStream(DataStructures::INodeStream& nodes) : nodes(nodes) {}

        bool hasNext() override { return nodes.hasNext(); }

        std::shared_ptr<data::IVector> next() override {
            std::shared_ptr<DataStructures::Node> node = nodes.next();
            if (!node) return nullptr;
            const data::IVector& vector = node->getVector();
            return std::shared_ptr<data::IVector>(std::move(node), const_cast<data::IVector*>(&vector));
        }

        std::vector<std::shared_ptr<data::IVector>> getVectors(size_t count) override {
            std::vector<std::shared_ptr<data::IVector>> out;
            out.reserve(count);
            while (out.size() < count && hasNext()) out.push_back(next());
            return out;
        }

        void reset() override { nodes.reset(); }
        int getDim() const override { return nodes.getDim(); }
        long long getSize() const override { return nodes.getSize(); }
    };
}
