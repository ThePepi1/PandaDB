#pragma once
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "../includes/metadata.h"
#include "../../Data/LinearStorage/includes/linearStorage.h"
#include "../../Index/includes/IIndex.h"
#include "Vector/IVector.h"
#include "Vector/FactoryVector.h"
#include "IMetrics.h"

namespace DataStructures {

    // A named collection of vectors. Space owns the metadata and the metric; the index that
    // answers queries owns its own files under <path>/index/<index name>.
    //
    // Lifecycle when the chosen index (metadata.indexType) needs a bulk build, like "vamana":
    //   empty -> AddVector goes into a "linear" index (exact search)
    //         -> once it holds metadata.startSize vectors, the chosen index is built from it
    //            ONE time and the linear index is deleted
    //         -> from then on AddVector inserts into the chosen index; rebuild() is up to the client
    // An index that can grow from empty skips the linear phase.
    class Space {
        private:
            std::string name;
            std::string path;
            Metadata metadata;
            data::FactoryVector &factory;
            std::unique_ptr<metrics::IMetrics> metric;
            std::unique_ptr<indexing::IIndex> index;   // the index answering queries right now, null when empty

            bool SaveSpace();
            metrics::IMetrics& getMetric();
            indexing::IndexContext context();
            std::string indexDir(const std::string& indexName) const;
            std::unique_ptr<indexing::IIndex> createIndex(const std::string& indexName, const std::string& dir) const;
            bool isWarmingUp() const;    // vectors still live in the linear warm-up index
            void promote();              // build the chosen index from the linear one, drop linear

        public:
            Space(const std::string& name, data::FactoryVector& factory, const std::string& root = "Data/Space");

            // Builds the chosen index straight from a storage of vectors (no linear phase).
            Space& GenerateSpace(const LinearStorage<data::IVector>& storage);
            bool LoadSpace();
            Space& AddVector(const data::IVector& vector);
            std::vector<indexing::SearchHit> getNeighbors(const data::IVector& query, std::size_t k);

            // Rebuilds the current index from its own vectors (retrains everything it trains).
            // While still warming up, this builds the chosen index early.
            Space& rebuild();

            std::size_t size();
            // name of the index answering queries ("" when the space is empty)
            std::string_view activeIndex() const;

            Space& addIndex(const std::string& indexName);
            Space& addMetric(const std::string& metricName);
            Space& addVecDim(std::size_t dim);
            Space& addNeighborsSize(std::size_t size);
            Space& addBeamSize(std::size_t size);
            Space& addK(std::size_t k);
            Space& addL(std::size_t l);
            Space& addR(std::size_t r);
            Space& addEf(std::size_t ef);
            Space& addAlpha(double alpha);
            Space& addClusters(std::size_t clusters);
            Space& addIterations(std::size_t iterations);
            Space& addTrainingProportion(double proportion);
            Space& addStartSize(std::size_t size);
            Space& addPQ(std::size_t subspaces, std::size_t centroids);
    };
}
