<div align="center">

# 🐼 PandaDB
### ⚡ High-performance vector search engine in C++20

**Fast approximate nearest-neighbor search, modular indexing, and vector-oriented infrastructure.**

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-4.2%2B-064F8C?logo=cmake&logoColor=white)
![Status](https://img.shields.io/badge/status-in%20development-orange)
![Recall](https://img.shields.io/badge/Recall%4010-92%25-brightgreen)
![Latency](https://img.shields.io/badge/query_latency-~8%20ms-blue)
![ANN](https://img.shields.io/badge/search-ANN-8A2BE2)
![Vamana](https://img.shields.io/badge/index-Vamana-ff69b4)
![Tests](https://img.shields.io/badge/tests-GoogleTest-34A853?logo=google)

**🕸️ Graph indexing · 📐 Similarity metrics · 🧠 Quantization · 🚀 Optimized C++**

</div>

---

## 🌟 Why PandaDB?

> **Find the nearest vectors without searching every vector.** PandaDB brings together graph-based indexing, efficient distance computation, and modular storage in a performance-focused C++ codebase.

## 🚀 Overview

**PandaDB** is a C++20 project focused on efficient vector storage, similarity search, and approximate nearest-neighbor (ANN) indexing. Its modular design separates search algorithms, distance metrics, storage, quantization, and mathematical primitives.

### 🏎️ Performance snapshot

| Metric | Result |
|:--|--:|
| **Recall@10** | **92%** |
| **Average query latency** | **~8 ms / query** |
| **Approximate throughput (1 / latency)** | **~125 queries/s** |

> 📌 These are developer-reported measurements, not independently reproduced benchmarks. Dataset, hardware, index configuration, concurrency, and benchmark methodology have not been specified. The throughput figure is a simple reciprocal of latency, not a measured concurrent throughput.

## ✨ Features at a glance

- 🗃️ **Spaces** — named vector collections that pick their index by name, persist themselves, and reload from disk.
- 🧩 **Index layer** — every index implements one `IIndex` interface and is registered by name, so new index types can be added without touching `Space`.
- 🕸️ **Vamana graph index** — disk-based ANN search with PQ-guided beam search and exact re-ranking.
- 📏 **Linear index** — exact brute-force search, used automatically while a space is too small for a graph.
- 🔁 **Incremental inserts and rebuilds** — vectors are inserted into a live graph; a full rebuild from the index's own data runs when the client asks for it.
- 📐 **Similarity metrics** — Euclidean distance, cosine similarity, and dot product (plus `.so` metric plugins).
- 🧠 **K-means and product quantization** — training and codebook modules.
- 📦 **Vector streams and file handling** — block-based file I/O with crash-safe whole-file saves.
- 🧮 **CPU vector and matrix primitives** — numerical building blocks.
- ⚙️ **Performance-oriented build** — optional AVX2/FMA compilation flags, TBB, and liburing integration.
- 🧪 **GoogleTest suite** — tests covering core modules, indexes, spaces and search quality.

## 🧩 Inside the engine

| Component | Role |
|:--|:--|
| 🗃️ **Space** | Owns metadata and the metric, routes inserts and queries to the active index |
| 🧩 **Index** | `IIndex` interface, `IndexFactory` (lookup by name), built-in `linear` and `vamana` |
| 🕸️ **Vamana** | Graph-based approximate nearest-neighbor indexing |
| 📏 **Linear** | Exact brute-force search over a linear vector storage |
| 🎯 **Metrics** | Vector distance and similarity scoring |
| 🧠 **K-means / PQ** | Clustering and quantization components |
| 💾 **Storage** | Linear storage of vectors and graph nodes, flat index |
| 🧮 **Math** | CPU vector and matrix operations |
| 🔍 **Search** | Neighbor discovery and query processing |

## 🗂️ Project structure

```text
PandaDB/
├── Algoritams/          # Search and neighbor logic (flat index search)
├── Data/
│   ├── FlatIndex/       # Flat indexing
│   ├── LinearStorage/   # Fixed-size record storage for vectors and nodes
│   ├── Node/            # Graph node: id + vector + neighbor list
│   ├── Space/           # Space, metadata (settings)
│   └── VectorStream/    # Vector / node streams
├── Encoder/             # Encoder interfaces and factory
├── File/                # Block-based file I/O, FileMenager, whole-file helpers
├── Index/
│   ├── includes/, src/  # IIndex, IndexFactory, index registration, shared streams
│   ├── Linear/          # LinearIndex (exact search)
│   └── Vamana/          # Vamana graph, cluster build, VamanaIndex
├── KMeans/              # K-means, codebooks and product quantization
├── MathCompponents/     # CPU vector and matrix operations
├── Metrics/             # Distance and similarity metrics
├── Plugins/             # Loading metric plugins from .so files
├── Utils/               # Configuration and helpers
├── CMakeLists.txt
└── main.cpp
```

## 🛠️ Build from source

### 📋 Requirements

- C++20-compatible compiler
- CMake **4.2+**
- Ninja or another supported CMake generator
- Intel oneTBB development package
- `liburing` development package and `pkg-config`
- HDF5 C development package (for the test target)
- Internet access during first configuration to fetch GoogleTest v1.14.0

On Debian/Ubuntu, the system dependencies can typically be installed with:

```bash
sudo apt update
sudo apt install build-essential ninja-build pkg-config libtbb-dev liburing-dev libhdf5-dev
```

Install a suitable CMake 4.2+ version separately if your distribution ships an older version.

### 🔧 Configure and compile

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

### 🧪 Run tests

```bash
ctest --test-dir build --output-on-failure -LE long
```

`-LE long` skips the long-running tests (full KMeans training and a full Vamana build on SIFT-1M). Run them with `-L long`. The SIFT tests need `downloadedDataTest/sift-128-euclidean.*`: `VamanaSearchTest` is skipped when the data is missing, the long tests fail.

> 💡 The current `main.cpp` is a minimal entry point. PandaDB is primarily represented by its `panda_lib` library and module tests; a full CLI or server interface is not documented here.

## 🧭 Architecture at a glance

```text
                 Input vectors
                       │
                     Space ──────── Metadata (settings) · Metric
                       │
              IIndex (picked by name)
                       │
        ┌──────────────┴──────────────┐
        │                             │
   LinearIndex                   VamanaIndex
   exact scan                    PQ-guided graph search
        │                             │  + exact re-ranking
  LinearStorage<IVector>   LinearStorage<Node> · KMeans / PQ
        │                             │
        └──────────────┬──────────────┘
                       │
             File layer (blocks, FileMenager)
```

## 🗃️ Spaces and indexes

A **Space** is a named collection of vectors. It owns the settings and the metric. The **index** that answers queries owns its own files and does its own reading and writing.

### Lifecycle

```text
Empty ──add──▶ Linear (exact) ──(size reaches startSize, once)──▶ Vamana ──add──▶ Vamana ...
                                 train PQ + codebook, build graph,     incremental insert
                                 delete the linear files

Vamana ──rebuild() (client decides)──▶ fresh Vamana built from its own vectors
```

- An index that can only be **bulk built** (`needsBulkBuild() == true`, like Vamana) starts as a `LinearIndex`. When the space reaches `startSize` vectors, the chosen index is built from the linear one **once**, and the linear files are removed.
- An index that can grow from empty skips the linear phase.
- After that, inserts go straight into the chosen index. There is no automatic rebuild: call `rebuild()` when you want one.
- Vector ids are global, dense and 0-based: the n-th vector ever added gets id `n`, whichever index stores it.

### Usage

```cpp
#include "Data/Space/includes/Space.h"
#include "Metrics/includes/register.h"
#include "Vector/FactoryVectorCPU.h"

metrics::register_builtin_metrics();            // indexes register themselves in Space's constructor
data::FactoryVectorCPU factory;

DataStructures::Space space("my-space", factory);   // files under Data/Space/<hash of name>/
space.addIndex("vamana").addMetric("euclide").addStartSize(10000);

auto v = factory.createVector(128);
for (std::size_t i = 0; i < 128; ++i) (*v)(i) = /* value */ 0.0;
space.AddVector(*v);                            // goes to linear until startSize, then to vamana

for (const auto& hit : space.getNeighbors(*v, 10))   // closest first
    std::cout << hit.id << " " << hit.distance << "\n";

space.rebuild();                                // optional, client triggered
```

Reopen it later with `space.LoadSpace()` (returns `false` when nothing was saved). To index an existing `LinearStorage<data::IVector>` in one go, use `space.GenerateSpace(storage)`, which builds the chosen index directly without the linear phase.

### Settings

| Setter | Metadata field | Default | Meaning |
|:--|:--|--:|:--|
| `addIndex` | `indexType` | `vamana` | Index name in `IndexFactory`; unknown names throw and list the registered ones |
| `addMetric` | `metrixSystem` | `euclide` | Metric name in `MetricFactory` |
| `addStartSize` | `startSize` | 10000 | Vectors kept in the linear index before the first build |
| `addNeighborsSize` | `NeighborsSize` | 64 | Max out-degree per node (must be a multiple of `K`) |
| `addK` | `K` | 2 | Clusters each vector is assigned to during the build |
| `addClusters` | `NumberOfClasters` | 2 | Clusters in the build codebook (must be `>= K`) |
| `addR` | `R` | 32 | Random neighbors before the first build pass |
| `addL` | `L` | 50 | Candidate list size while building |
| `addAlpha` | `alpha` | 1.2 | Pruning factor (second build pass and inserts) |
| `addEf` | `Ef` | 256 | Candidate list size while searching |
| `addBeamSize` | `beamSize` | 4 | Nodes read from disk per search step |
| `addPQ` | `pqSubspaces`, `pqCentroids` | 8, 256 | Product quantizer shape |
| `addIterations` | `NumberOfIterations` | 25 | K-means iterations for the codebook and PQ |
| `addTrainingProportion` | `TrainingProportion` | 0.5 | Share of vectors used to train the codebook and PQ |
| `addVecDim` | `vectorDim` | 0 | Set automatically from the first vector |

### Files on disk

```text
Data/Space/<hash of name>/
├── metadata.meta
└── index/
    ├── linear/vectors.linstore      # only while warming up
    └── vamana/
        ├── graph.vamana             # nodes: id + vector + neighbor ids
        ├── graph.entry              # search entry point (approximate medoid)
        ├── codebook.code            # K-means clusters used by the build
        ├── pq.prod                  # product quantizer
        └── codes.vec                # one PQ code per vector, index == id
```

Whole-file saves (metadata, codebook, PQ, codes after a build) are written to `<file>.tmp` and renamed over the old file, so a crash never leaves a half-written file. A rebuild is built in `index/<name>.next` and swapped in when it is complete.

### Adding a new index

1. Implement `indexing::IIndex` (`Index/includes/IIndex.h`): `name`, `needsBulkBuild`, `exists`, `size`, `build`, `add`, `search`, `nodes`, `drop`. Keep all files inside the directory you are given and keep ids dense and 0-based.
2. Register it with one line in `register_builtin_indexes()` (`Index/src/registerIndexes.cpp`):
   ```cpp
   add("myindex", [](const std::string& dir) { return std::make_unique<MyIndex>(dir); });
   ```
   or from your own code with `indexing::IndexFactory::instance().register_index(...)`.
3. Select it with `space.addIndex("myindex")`.

`nodes()` is what makes the switch from the linear index and `rebuild()` work for any index: it streams every `(id, vector)` the index holds, in id order.

## 📊 Benchmark transparency

The headline **92% Recall@10** and **~8 ms per query** describe the reported current result. To reproduce or compare it fairly, publish the dataset and vector dimensionality, number of indexed vectors, ground-truth method, hardware, compiler flags, graph/index parameters, query count, warm-up policy, and latency distribution (mean/p50/p95/p99).

## 🚧 Development status

PandaDB is under active development. Public API stability, production readiness, supported platforms, and licensing should not be assumed from this README.

---

<div align="center">

### 🐼 PandaDB

**Built for fast vector search. Designed for experimentation.**

⚡ Speed &nbsp; · &nbsp; 🎯 Accuracy &nbsp; · &nbsp; 🧩 Modularity

</div>
