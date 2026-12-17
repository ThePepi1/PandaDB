#include <gtest/gtest.h>
#include <algorithm>
#include <filesystem>
#include <memory>
#include <random>
#include <vector>

#include "../includes/LinearIndex.h"
#include "../../includes/IndexFactory.h"
#include "../includes/Vector/FactoryVectorCPU.h"
#include "../../Metrics/includes/MetricFactory.h"
#include "../../Metrics/includes/register.h"

namespace fs = std::filesystem;

class LinearIndexTest : public ::testing::Test {
protected:
    fs::path dir;
    data::FactoryVectorCPU factory;
    std::unique_ptr<metrics::IMetrics> metric;
    DataStructures::Metadata metadata;
    static constexpr std::size_t kDim = 6;

    void SetUp() override {
        metrics::register_builtin_metrics();
        metric = metrics::MetricFactory::instance().create_metric("euclide");
        ASSERT_TRUE(metric);
        dir = fs::temp_directory_path() / "pandadb_linear_index_test";
        fs::remove_all(dir);
    }
    void TearDown() override {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }

    indexing::IndexContext ctx() { return indexing::IndexContext{factory, *metric, metadata}; }

    std::unique_ptr<data::IVector> randomVector(std::mt19937_64& rng) {
        std::uniform_real_distribution<double> d(-1.0, 1.0);
        auto v = factory.createVector(static_cast<int>(kDim));
        for (std::size_t i = 0; i < kDim; ++i) *(*v)[i] = d(rng);
        return v;
    }
};

TEST_F(LinearIndexTest, EmptyIndex) {
    indexing::LinearIndex index(dir.string());
    auto c = ctx();
    auto q = factory.createVector(static_cast<int>(kDim), 0.0);
    EXPECT_FALSE(index.exists());
    EXPECT_EQ(index.size(), 0u);
    EXPECT_TRUE(index.search(*q, 3, c).empty());
    EXPECT_FALSE(index.needsBulkBuild());
}

TEST_F(LinearIndexTest, AddAssignsDenseIdsAndSearchIsExact) {
    indexing::LinearIndex index(dir.string());
    auto c = ctx();
    std::mt19937_64 rng(7);
    std::vector<std::unique_ptr<data::IVector>> data;
    for (std::size_t i = 0; i < 300; ++i) {
        data.push_back(randomVector(rng));
        EXPECT_EQ(index.add(*data.back(), c), i);
    }
    EXPECT_EQ(index.size(), 300u);

    for (int t = 0; t < 10; ++t) {
        auto q = randomVector(rng);
        std::vector<std::pair<double, std::size_t>> truth;
        for (std::size_t i = 0; i < data.size(); ++i) truth.push_back({(*metric)(*data[i], *q), i});
        std::sort(truth.begin(), truth.end());

        auto hits = index.search(*q, 5, c);
        ASSERT_EQ(hits.size(), 5u);
        for (std::size_t i = 0; i < 5; ++i) {
            EXPECT_EQ(hits[i].id, truth[i].second);
            EXPECT_DOUBLE_EQ(hits[i].distance, truth[i].first);
            EXPECT_DOUBLE_EQ((*metric)(*hits[i].vector, *data[hits[i].id]), 0.0);
        }
    }
}

TEST_F(LinearIndexTest, NodesStreamRoundTripsThroughBuild) {
    indexing::LinearIndex source((dir / "a").string());
    indexing::LinearIndex copy((dir / "b").string());
    auto c = ctx();
    std::mt19937_64 rng(3);
    std::vector<std::unique_ptr<data::IVector>> data;
    for (std::size_t i = 0; i < 50; ++i) {
        data.push_back(randomVector(rng));
        source.add(*data.back(), c);
    }
    {
        auto nodes = source.nodes(factory);
        copy.build(*nodes, c);
    }
    ASSERT_EQ(copy.size(), 50u);

    auto nodes = copy.nodes(factory);
    std::size_t expected = 0;
    while (nodes->hasNext()) {
        auto node = nodes->next();
        EXPECT_EQ(node->getId(), expected);
        EXPECT_DOUBLE_EQ((*metric)(node->getVector(), *data[expected]), 0.0);
        ++expected;
    }
    EXPECT_EQ(expected, 50u);
}

TEST(IndexFactoryTest, BuiltinsAreRegistered) {
    indexing::register_builtin_indexes();
    auto names = indexing::IndexFactory::instance().registered();
    EXPECT_NE(std::find(names.begin(), names.end(), "linear"), names.end());
    EXPECT_NE(std::find(names.begin(), names.end(), "vamana"), names.end());
    EXPECT_EQ(indexing::IndexFactory::instance().create("does-not-exist", "/tmp/x"), nullptr);
}
