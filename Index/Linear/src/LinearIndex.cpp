#include "../includes/LinearIndex.h"
#include "../../includes/IndexStreams.h"
#include "../../../Data/LinearStorage/includes/linearStorage.h"
#include "../../../Data/VectorStream/includes/StreamTransletor.h"

#include <algorithm>
#include <filesystem>
#include <queue>
#include <stdexcept>
#include <utility>

namespace indexing {

    namespace fs = std::filesystem;
    using DataStructures::LinearVectorStorage;
    using DataStructures::OpenMode;

    LinearIndex::LinearIndex(std::string dir) : dir(std::move(dir)) {}

    std::string LinearIndex::storagePath() const {
        return dir + "/vectors.linstore";
    }

    bool LinearIndex::exists() const {
        return fs::exists(storagePath());
    }

    std::size_t LinearIndex::size() {
        if (!exists()) return 0;
        LinearVectorStorage storage(storagePath(), OpenMode::Read, false);
        return static_cast<std::size_t>(storage.getSize());
    }

    void LinearIndex::build(DataStructures::INodeStream& nodes, IndexContext&) {
        drop();
        fs::create_directories(dir);
        LinearVectorStorage storage(storagePath(), static_cast<size_t>(nodes.getDim()), 0);

        nodes.reset();
        std::size_t expected = 0;
        while (nodes.hasNext()) {
            auto node = nodes.next();
            if (node->getId() != expected) {
                throw std::runtime_error("LinearIndex::build: node ids must be 0..n-1 in order, got "
                                         + std::to_string(node->getId()) + " at position "
                                         + std::to_string(expected));
            }
            storage.saveVector(node->getVector());
            ++expected;
        }
        storage.commit();
    }

    std::size_t LinearIndex::add(const data::IVector& vector, IndexContext&) {
        fs::create_directories(dir);
        auto storage = exists()
            ? std::make_unique<LinearVectorStorage>(storagePath(), OpenMode::Write, false)
            : std::make_unique<LinearVectorStorage>(storagePath(), vector.Dimension(), 0);

        if (storage->getDim() != vector.Dimension()) {
            throw std::invalid_argument("LinearIndex::add: vector has dimension "
                                        + std::to_string(vector.Dimension()) + ", index has "
                                        + std::to_string(storage->getDim()));
        }
        const std::size_t id = static_cast<std::size_t>(storage->getSize());
        storage->saveVector(vector);
        storage->commit();
        return id;
    }

    std::vector<SearchHit> LinearIndex::search(const data::IVector& query, std::size_t k, IndexContext& ctx) {
        if (k == 0 || !exists()) return {};

        LinearVectorStorage storage(storagePath(), OpenMode::Read, false);
        auto stream = storage.getVectorStream(ctx.factory);

        // max-heap on distance: top() is the worst of the k best seen so far
        std::priority_queue<std::pair<double, std::size_t>> best;
        std::size_t id = 0;
        while (stream->hasNext()) {
            auto vector = stream->next();
            const double d = ctx.metric(*vector, query);
            if (best.size() < k) {
                best.emplace(d, id);
            } else if (d < best.top().first) {
                best.pop();
                best.emplace(d, id);
            }
            ++id;
        }

        std::vector<std::pair<double, std::size_t>> sorted;
        sorted.reserve(best.size());
        while (!best.empty()) { sorted.push_back(best.top()); best.pop(); }
        std::reverse(sorted.begin(), sorted.end());

        std::vector<SearchHit> hits;
        hits.reserve(sorted.size());
        for (const auto& [distance, hitId] : sorted) {
            auto vector = ctx.factory.createVector();
            storage.loadVector(static_cast<long long>(hitId), *vector);
            hits.push_back({hitId, distance, std::move(vector)});
        }
        return hits;
    }

    std::unique_ptr<DataStructures::INodeStream> LinearIndex::nodes(data::FactoryVector& factory) {
        if (!exists()) {
            throw std::runtime_error("LinearIndex::nodes: index is empty: " + storagePath());
        }
        auto storage = std::make_unique<LinearVectorStorage>(storagePath(), OpenMode::Read, false);
        // StreamTransletor numbers nodes 0..n-1 in file order, which is exactly id == position
        auto inner = std::make_unique<DataStructures::StreamTransletor>(storage->getVectorStream(factory), 0);
        return std::make_unique<OwningNodeStream<LinearVectorStorage>>(std::move(storage), std::move(inner));
    }

    void LinearIndex::drop() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
}
