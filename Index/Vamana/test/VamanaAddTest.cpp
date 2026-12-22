#include <gtest/gtest.h>
#include <filesystem>
#include <memory>
#include <random>
#include <vector>

#include "../includes/Vamana.h"
#include "../../Data/Space/includes/metadata.h"
#include "../../KMeans/includes/productquntizier.h"
#include "../includes/Vector/FactoryVectorCPU.h"
#include "../../Metrics/includes/MetricFactory.h"
#include "../../Metrics/includes/register.h"

namespace fs = std::filesystem;

// Inserting into an EMPTY Vamana one vector at a time (no build, untrained PQ).
// Checks 0-based ids, that add() can write, and that search starts from a valid entry point.
class VamanaAddTest : public ::testing::Test {
protected:
    fs::path dir;
    data::FactoryVectorCPU factory;
    std::unique_ptr<metrics::IMetrics> metric;
    DataStructures::Metadata metadata;

    void SetUp() override {
        metrics::register_builtin_metrics();
        metric = metrics::MetricFactory::instance().create_metric("euclide");
        ASSERT_TRUE(metric);

        dir = fs::temp_directory_path() / "pandadb_vamana_add_test";
        fs::remove_all(dir);
        fs::create_directories(dir);

        metadata.vectorDim     = 8;
        metadata.NeighborsSize = 8;
        metadata.L             = 16;
        metadata.Ef            = 256;  // >= number of vectors, so the exact rerank sees all of them
        metadata.beamSize      = 4;
        metadata.alpha         = 1.2;
    }

    void TearDown() override {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }

    std::unique_ptr<data::IVector> randomVector(std::mt19937_64& rng) {
        std::uniform_real_distribution<double> d(-1.0, 1.0);
        auto v = factory.createVector(static_cast<int>(metadata.vectorDim));
        for (std::size_t i = 0; i < metadata.vectorDim; ++i) *(*v)[i] = d(rng);
        return v;
    }
};

TEST_F(VamanaAddTest, SearchOnEmptyIndexReturnsNothing) {
    DataStructures::Vamana vamana((dir / "index").string());
    KMeans::ProductQuantizer pq(factory);
    std::vector<std::vector<long long>> codes;

    auto q = factory.createVector(static_cast<int>(metadata.vectorDim));
    EXPECT_TRUE(vamana.search(*q, pq, codes, factory, 5, metadata, *metric).empty());
}

TEST_F(VamanaAddTest, AddIntoEmptyIndexFindsEveryVector) {
    DataStructures::Vamana vamana((dir / "index").string());
    KMeans::ProductQuantizer pq(factory);          // untrained: codes are empty
    std::vector<std::vector<long long>> codes;

    std::mt19937_64 rng(42);
    std::vector<std::unique_ptr<data::IVector>> inserted;
    constexpr std::size_t N = 200;   // ~29 KB of nodes: spans several 4 KB file blocks

    for (std::size_t i = 0; i < N; ++i) {
        inserted.push_back(randomVector(rng));
        ASSERT_TRUE(vamana.add(*inserted.back(), pq, codes, factory, metadata, *metric))
            << "add failed at i=" << i;
        ASSERT_EQ(codes.size(), i + 1);
    }

    DataStructures::LinearNodeStorage storage((dir / "index").string() + ".vamana",
                                              DataStructures::OpenMode::Read, true);
    ASSERT_EQ(static_cast<std::size_t>(storage.getSize()), N);
    for (std::size_t i = 0; i < N; ++i) {
        DataStructures::Node node(metadata.NeighborsSize, factory);
        storage.loadVector(static_cast<long long>(i), node);
        EXPECT_EQ(node.getId(), i) << "id must equal position";
    }

    for (std::size_t i = 0; i < N; ++i) {
        auto res = vamana.search(*inserted[i], pq, codes, factory, 1, metadata, *metric);
        ASSERT_EQ(res.size(), 1u);
        EXPECT_EQ(res[0]->getId(), i);
    }
}
