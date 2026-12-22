#include "../includes/VamanaIndex.h"
#include "../../includes/IndexStreams.h"
#include "../../../Data/LinearStorage/includes/linearStorage.h"
#include "../../../Data/VectorStream/includes/LoadStream.h"
#include "../../../KMeans/includes/trainer.h"
#include "../../../File/includes/fileIO.h"

#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace indexing {

    namespace fs = std::filesystem;
    using DataStructures::LinearNodeStorage;
    using DataStructures::Metadata;
    using DataStructures::OpenMode;

    VamanaIndex::VamanaIndex(std::string dir)
        : dir(std::move(dir)), vamana(this->dir + "/graph") {}

    std::string VamanaIndex::graphPath() const    { return dir + "/graph.vamana"; }
    std::string VamanaIndex::codeBookPath() const { return dir + "/codebook.code"; }
    std::string VamanaIndex::pqPath() const       { return dir + "/pq.prod"; }
    std::string VamanaIndex::codesPath() const    { return dir + "/codes.vec"; }

    Metadata VamanaIndex::withDim(const Metadata& metadata, std::size_t dim) {
        Metadata m = metadata;
        m.vectorDim = dim;
        return m;
    }

    bool VamanaIndex::exists() const {
        return fs::exists(graphPath()) && fs::exists(codeBookPath())
            && fs::exists(pqPath()) && fs::exists(codesPath());
    }

    std::size_t VamanaIndex::size() {
        if (loaded) return codes.size();
        if (!fs::exists(graphPath())) return 0;
        LinearNodeStorage storage(graphPath(), OpenMode::Read, true);
        return static_cast<std::size_t>(storage.getSize());
    }

    void VamanaIndex::load(data::FactoryVector& factory) {
        if (loaded || !exists()) return;

        codeBook = std::make_unique<KMeans::CodeBook>(0, 0, factory, false);
        file::readWhole(codeBookPath(), [&](file::fileReader& r) { r >> *codeBook; });

        pq = std::make_unique<KMeans::ProductQuantizer>(factory);
        file::readWhole(pqPath(), [&](file::fileReader& r) { r >> *pq; });

        codes.clear();
        file::readWhole(codesPath(), [&](file::fileReader& r) { r >> codes; });

        loaded = true;
    }

    void VamanaIndex::save() const {
        file::writeWhole(codeBookPath(), [&](file::fileReaderWriter& w) { w << *codeBook; });
        file::writeWhole(pqPath(),       [&](file::fileReaderWriter& w) { w << *pq; });
        file::writeWhole(codesPath(),    [&](file::fileReaderWriter& w) { w << codes; });
    }

    void VamanaIndex::appendLastCode() const {
        // codes.vec is [count][code 0][code 1]...: bump the count, append the new code
        auto writer = file::FileMenager::getInstance().subbscribeFileReaderWriter(codesPath());
        writer->seek(0);
        *writer << static_cast<std::size_t>(codes.size());
        writer->seek(writer->getFileSize());
        *writer << codes.back();
        writer->commit();
    }

    void VamanaIndex::build(DataStructures::INodeStream& nodes, IndexContext& ctx) {
        const std::size_t n   = static_cast<std::size_t>(nodes.getSize());
        const std::size_t dim = static_cast<std::size_t>(nodes.getDim());
        const Metadata m = withDim(ctx.metadata, dim);

        if (n == 0) throw std::invalid_argument("VamanaIndex::build: no nodes to build from");
        if (m.K == 0 || m.NeighborsSize % m.K != 0)
            throw std::invalid_argument("VamanaIndex::build: NeighborsSize must be a multiple of K");
        if (m.NumberOfClasters < m.K)
            throw std::invalid_argument("VamanaIndex::build: NumberOfClasters must be >= K");

        drop();
        fs::create_directories(dir);

        // 1. train codebook + PQ on the first TrainingProportion of the nodes
        {
            NodeVectorStream vectors(nodes);
            vectors.reset();
            const std::size_t trainCount = std::clamp<std::size_t>(
                static_cast<std::size_t>(static_cast<double>(n) * m.TrainingProportion), 1, n);
            DataStructures::IVectorLoadStream sample(0, trainCount, vectors);

            codeBook = std::make_unique<KMeans::CodeBook>(
                static_cast<int>(m.NumberOfClasters), static_cast<int>(dim), ctx.factory, true);
            pq = std::make_unique<KMeans::ProductQuantizer>(
                static_cast<int>(m.pqSubspaces), static_cast<int>(m.pqCentroids), static_cast<int>(dim), ctx.factory);

            KMeans::Trainer trainer;
            trainer.train(*pq, *codeBook, sample, ctx.metric, static_cast<int>(m.NumberOfIterations));
        }

        // 2. the graph (node ids from the stream are kept)
        nodes.reset();
        if (!vamana.buildIndex(nodes, *codeBook, ctx.factory, m, ctx.metric)) {
            throw std::runtime_error("VamanaIndex::build: building the graph failed");
        }

        // 3. one PQ code per node, stored at codes[id]
        codes.assign(n, {});
        nodes.reset();
        while (nodes.hasNext()) {
            auto node = nodes.next();
            if (node->getId() >= n) {
                throw std::runtime_error("VamanaIndex::build: node id " + std::to_string(node->getId())
                                         + " is outside 0.." + std::to_string(n - 1));
            }
            codes[node->getId()] = pq->quantize(node->getVector(), ctx.metric);
        }

        loaded = true;
        save();
    }

    std::size_t VamanaIndex::add(const data::IVector& vector, IndexContext& ctx) {
        load(ctx.factory);
        if (!loaded) {
            throw std::logic_error("VamanaIndex::add: index has not been built yet");
        }
        const Metadata m = withDim(ctx.metadata, vector.Dimension());
        if (!vamana.add(vector, *pq, codes, ctx.factory, m, ctx.metric)) {
            throw std::runtime_error("VamanaIndex::add: inserting into the graph failed");
        }
        appendLastCode();
        return codes.size() - 1;
    }

    std::vector<SearchHit> VamanaIndex::search(const data::IVector& query, std::size_t k, IndexContext& ctx) {
        load(ctx.factory);
        if (!loaded || k == 0) return {};

        const Metadata m = withDim(ctx.metadata, query.Dimension());
        auto found = vamana.search(query, *pq, codes, ctx.factory, k, m, ctx.metric);

        std::vector<SearchHit> hits;
        hits.reserve(found.size());
        for (auto& node : found) {
            const data::IVector& v = node->getVector();
            hits.push_back({node->getId(), ctx.metric(v, query), v.clone(0, v.Dimension())});
        }
        return hits;
    }

    std::unique_ptr<DataStructures::INodeStream> VamanaIndex::nodes(data::FactoryVector& factory) {
        if (!fs::exists(graphPath())) {
            throw std::runtime_error("VamanaIndex::nodes: index is empty: " + graphPath());
        }
        auto storage = std::make_unique<LinearNodeStorage>(graphPath(), OpenMode::Read, true);
        auto inner = storage->getVectorStream(factory);
        return std::make_unique<OwningNodeStream<LinearNodeStorage>>(std::move(storage), std::move(inner));
    }

    void VamanaIndex::drop() {
        std::error_code ec;
        fs::remove_all(dir, ec);
        codes.clear();
        codeBook.reset();
        pq.reset();
        loaded = false;
    }
}
