#include "../includes/Space.h"
#include <filesystem>
#include <functional>
#include <memory>
#include <stdexcept>

#include "../../File/includes/fileIO.h"
#include "../includes/metadata.h"
#include "../../Metrics/includes/MetricFactory.h"
#include "../../Index/includes/IndexFactory.h"
#include "../../Data/VectorStream/includes/StreamTransletor.h"

namespace DataStructures {

    namespace fs = std::filesystem;
    namespace {
        constexpr const char* kLinear = "linear";
    }

    Space::Space(const std::string& name, data::FactoryVector& factory, const std::string& root)
        : name(name), factory(factory) {
        indexing::register_builtin_indexes();
        std::hash<std::string> hasher;
        path = root + "/" + std::to_string(hasher(name));
        if(!fs::exists(path)) {
            fs::create_directories(path);
        }
    }

    // ---------------------------------------------------------------- helpers

    metrics::IMetrics& Space::getMetric() {
        if(!metric) {
            metric = metrics::MetricFactory::instance().create_metric(metadata.metrixSystem);
            if(!metric) {
                throw std::runtime_error("Space: unknown metric '" + metadata.metrixSystem + "'");
            }
        }
        return *metric;
    }

    indexing::IndexContext Space::context() {
        return indexing::IndexContext{factory, getMetric(), metadata};
    }

    std::string Space::indexDir(const std::string& indexName) const {
        return path + "/index/" + indexName;
    }

    std::unique_ptr<indexing::IIndex> Space::createIndex(const std::string& indexName, const std::string& dir) const {
        auto& indexes = indexing::IndexFactory::instance();
        auto created = indexes.create(indexName, dir);
        if(!created) {
            std::string known;
            for(const auto& n : indexes.registered()) known += (known.empty() ? "" : ", ") + n;
            throw std::invalid_argument("Space: unknown index '" + indexName + "', registered: " + known);
        }
        return created;
    }

    bool Space::isWarmingUp() const {
        return index && index->name() == kLinear && metadata.indexType != kLinear;
    }

    void Space::promote() {
        auto target = createIndex(metadata.indexType, indexDir(metadata.indexType));
        target->drop();
        {
            auto nodes = index->nodes(factory);
            auto ctx = context();
            target->build(*nodes, ctx);
        }   // node stream closed here, before the linear files are deleted
        index->drop();
        index = std::move(target);
        this->SaveSpace();
    }

    // ---------------------------------------------------------------- persistence

    bool Space::SaveSpace() {
        file::writeWhole(path + "/metadata.meta", [&](file::fileReaderWriter& w) { w << metadata; });
        return true;
    }

    bool Space::LoadSpace() {
        const bool found = file::readWhole(path + "/metadata.meta", [&](file::fileReader& r) { r >> metadata; });
        if(!found) {
            return false;
        }
        metric.reset();
        getMetric();

        index.reset();
        auto target = createIndex(metadata.indexType, indexDir(metadata.indexType));
        if(target->exists()) {
            index = std::move(target);
        } else if(metadata.indexType != kLinear) {
            auto linear = createIndex(kLinear, indexDir(kLinear));
            if(linear->exists()) {
                index = std::move(linear);
            }
        }
        return true;
    }

    // ---------------------------------------------------------------- data

    Space& Space::GenerateSpace(const LinearStorage<data::IVector>& storage) {
        metadata.vectorDim = storage.getDim();
        auto ctx = context();

        index.reset();
        createIndex(kLinear, indexDir(kLinear))->drop();
        auto target = createIndex(metadata.indexType, indexDir(metadata.indexType));
        target->drop();

        if(target->needsBulkBuild()) {
            StreamTransletor nodes(storage.getVectorStream(factory), static_cast<long long>(metadata.NeighborsSize));
            target->build(nodes, ctx);
        } else {
            auto vectors = storage.getVectorStream(factory);
            while(vectors->hasNext()) {
                target->add(*vectors->next(), ctx);
            }
        }
        index = std::move(target);
        this->SaveSpace();
        return *this;
    }

    Space& Space::AddVector(const data::IVector& vector) {
        if(metadata.vectorDim == 0) {
            metadata.vectorDim = vector.Dimension();
        } else if(vector.Dimension() != metadata.vectorDim) {
            throw std::invalid_argument("Space::AddVector: vector has dimension " + std::to_string(vector.Dimension())
                                        + ", space has " + std::to_string(metadata.vectorDim));
        }

        if(!index) {
            auto target = createIndex(metadata.indexType, indexDir(metadata.indexType));
            index = target->needsBulkBuild() ? createIndex(kLinear, indexDir(kLinear)) : std::move(target);
            this->SaveSpace();
        }

        auto ctx = context();
        index->add(vector, ctx);

        if(isWarmingUp() && index->size() >= metadata.startSize) {
            promote();
        }
        return *this;
    }

    std::vector<indexing::SearchHit> Space::getNeighbors(const data::IVector& query, std::size_t k) {
        if(!index) {
            return {};
        }
        auto ctx = context();
        return index->search(query, k, ctx);
    }

    Space& Space::rebuild() {
        if(!index) {
            return *this;
        }
        if(isWarmingUp()) {
            promote();
            return *this;
        }

        const std::string dir  = indexDir(metadata.indexType);
        const std::string next = dir + ".next";
        auto fresh = createIndex(metadata.indexType, next);
        fresh->drop();
        {
            auto nodes = index->nodes(factory);
            auto ctx = context();
            fresh->build(*nodes, ctx);
        }   // node stream closed here, before the old files are deleted

        index->drop();
        index.reset();
        fresh.reset();
        fs::rename(next, dir);
        index = createIndex(metadata.indexType, dir);
        this->SaveSpace();
        return *this;
    }

    std::size_t Space::size() {
        return index ? index->size() : 0;
    }

    std::string_view Space::activeIndex() const {
        return index ? index->name() : std::string_view{};
    }

    // ---------------------------------------------------------------- settings

    Space& Space::addIndex(const std::string& indexName) {
        createIndex(indexName, indexDir(indexName));   // throws with the registered names if unknown
        this->metadata.indexType = indexName;
        return *this;
    }
    Space& Space::addMetric(const std::string& metricName) {
        this->metadata.metrixSystem = metricName;
        this->metric.reset();
        return *this;
    }
    Space& Space::addVecDim(std::size_t dim) {
        this->metadata.vectorDim = dim;
        return *this;
    }
    Space& Space::addNeighborsSize(std::size_t size) {
        this->metadata.NeighborsSize = size;
        return *this;
    }
    Space& Space::addBeamSize(std::size_t size) {
        this->metadata.beamSize = size;
        return *this;
    }
    Space& Space::addK(std::size_t k) {
        this->metadata.K = k;
        return *this;
    }
    Space& Space::addL(std::size_t l) {
        this->metadata.L = l;
        return *this;
    }
    Space& Space::addR(std::size_t r) {
        this->metadata.R = r;
        return *this;
    }
    Space& Space::addEf(std::size_t ef) {
        this->metadata.Ef = ef;
        return *this;
    }
    Space& Space::addAlpha(double alpha) {
        this->metadata.alpha = alpha;
        return *this;
    }
    Space& Space::addClusters(std::size_t clusters) {
        this->metadata.NumberOfClasters = clusters;
        return *this;
    }
    Space& Space::addIterations(std::size_t iterations) {
        this->metadata.NumberOfIterations = iterations;
        return *this;
    }
    Space& Space::addTrainingProportion(double proportion) {
        this->metadata.TrainingProportion = proportion;
        return *this;
    }
    Space& Space::addStartSize(std::size_t size) {
        this->metadata.startSize = size;
        return *this;
    }
    Space& Space::addPQ(std::size_t subspaces, std::size_t centroids) {
        this->metadata.pqSubspaces = subspaces;
        this->metadata.pqCentroids = centroids;
        return *this;
    }
}
