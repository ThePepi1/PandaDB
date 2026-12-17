#include <gtest/gtest.h>
#include <filesystem>
#include <memory>
#include <random>
#include <vector>

#include "../includes/Space.h"
#include "../includes/Vector/FactoryVectorCPU.h"
#include "../../Metrics/includes/register.h"

namespace fs = std::filesystem;

// Full lifecycle: empty -> linear warm-up -> vamana at startSize -> inserts -> reload -> rebuild.
class SpaceTest : public ::testing::Test {
protected:
    fs::path root;
    data::FactoryVectorCPU factory;
    std::mt19937_64 rng{11};
    std::vector<std::unique_ptr<data::IVector>> data;
    static constexpr std::size_t kDim = 8;
    static constexpr std::size_t kStart = 400;

    void SetUp() override {
        metrics::register_builtin_metrics();
        root = fs::temp_directory_path() / "pandadb_space_test";
        fs::remove_all(root);
    }
    void TearDown() override {
        std::error_code ec;
        fs::remove_all(root, ec);
    }

    void configure(DataStructures::Space& space) {
        space.addIndex("vamana").addMetric("euclide").addStartSize(kStart)
             .addNeighborsSize(16).addK(2).addClusters(2).addR(8).addL(32).addEf(64).addBeamSize(4)
             .addAlpha(1.2).addPQ(4, 16).addIterations(5).addTrainingProportion(1.0);
    }

    std::unique_ptr<data::IVector> randomVector() {
        std::uniform_real_distribution<double> d(-1.0, 1.0);
        auto v = factory.createVector(static_cast<int>(kDim));
        for (std::size_t i = 0; i < kDim; ++i) *(*v)[i] = d(rng);
        return v;
    }

    void addN(DataStructures::Space& space, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i) {
            data.push_back(randomVector());
            space.AddVector(*data.back());
        }
    }

    // share of stored vectors whose own top-1 hit is themselves
    double selfRecall(DataStructures::Space& space, std::size_t sample = 100) {
        std::size_t found = 0, step = std::max<std::size_t>(1, data.size() / sample), tried = 0;
        for (std::size_t i = 0; i < data.size(); i += step, ++tried) {
            auto hits = space.getNeighbors(*data[i], 1);
            if (!hits.empty() && hits[0].id == i) ++found;
        }
        return static_cast<double>(found) / static_cast<double>(tried);
    }

    std::string spaceDir() const {
        return (root / std::to_string(std::hash<std::string>{}("test-space"))).string();
    }
};

TEST_F(SpaceTest, EmptySpaceReturnsNothing) {
    DataStructures::Space space("test-space", factory, root.string());
    configure(space);
    auto q = randomVector();
    EXPECT_TRUE(space.getNeighbors(*q, 5).empty());
    EXPECT_EQ(space.activeIndex(), "");
    EXPECT_EQ(space.size(), 0u);
}

TEST_F(SpaceTest, UnknownIndexListsRegisteredOnes) {
    DataStructures::Space space("test-space", factory, root.string());
    try {
        space.addIndex("nope");
        FAIL() << "expected invalid_argument";
    } catch (const std::invalid_argument& e) {
        EXPECT_NE(std::string(e.what()).find("vamana"), std::string::npos) << e.what();
        EXPECT_NE(std::string(e.what()).find("linear"), std::string::npos) << e.what();
    }
}

TEST_F(SpaceTest, LinearWarmUpThenVamanaThenReloadAndRebuild) {
    {
        DataStructures::Space space("test-space", factory, root.string());
        configure(space);

        // warm-up: exact linear search
        addN(space, kStart - 1);
        EXPECT_EQ(space.activeIndex(), "linear");
        EXPECT_EQ(space.size(), kStart - 1);
        EXPECT_DOUBLE_EQ(selfRecall(space), 1.0);

        // reaching startSize builds vamana once and removes the linear files
        addN(space, 1);
        EXPECT_EQ(space.activeIndex(), "vamana");
        EXPECT_EQ(space.size(), kStart);
        EXPECT_FALSE(fs::exists(spaceDir() + "/index/linear"));
        EXPECT_GE(selfRecall(space), 0.9);

        // inserts go straight into the graph, ids keep counting
        addN(space, 100);
        EXPECT_EQ(space.activeIndex(), "vamana");
        EXPECT_EQ(space.size(), kStart + 100);
        auto hits = space.getNeighbors(*data.back(), 1);
        ASSERT_EQ(hits.size(), 1u);
        EXPECT_EQ(hits[0].id, data.size() - 1);
    }

    // a new Space object picks everything up from disk
    DataStructures::Space reloaded("test-space", factory, root.string());
    ASSERT_TRUE(reloaded.LoadSpace());
    EXPECT_EQ(reloaded.activeIndex(), "vamana");
    EXPECT_EQ(reloaded.size(), kStart + 100);
    EXPECT_GE(selfRecall(reloaded), 0.9);

    // client triggered rebuild from the index's own vectors
    reloaded.rebuild();
    EXPECT_EQ(reloaded.activeIndex(), "vamana");
    EXPECT_EQ(reloaded.size(), kStart + 100);
    EXPECT_FALSE(fs::exists(spaceDir() + "/index/vamana.next"));
    EXPECT_GE(selfRecall(reloaded), 0.9);
}

TEST_F(SpaceTest, ReloadDuringWarmUpStaysLinear) {
    {
        DataStructures::Space space("test-space", factory, root.string());
        configure(space);
        addN(space, 20);
    }
    DataStructures::Space reloaded("test-space", factory, root.string());
    ASSERT_TRUE(reloaded.LoadSpace());
    EXPECT_EQ(reloaded.activeIndex(), "linear");
    EXPECT_EQ(reloaded.size(), 20u);
    EXPECT_DOUBLE_EQ(selfRecall(reloaded), 1.0);
}
