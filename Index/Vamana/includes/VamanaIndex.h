#pragma once
#include <memory>
#include <string>
#include <vector>

#include "../../includes/IIndex.h"
#include "Vamana.h"
#include "../../../KMeans/includes/codeBook.h"
#include "../../../KMeans/includes/productquntizier.h"

namespace indexing {

    // Vamana graph index. Owns everything it needs in its directory:
    //   graph.vamana / graph.entry  - the graph and its entry point (written by Vamana)
    //   codebook.code               - KMeans clusters used to split the build into parts
    //   pq.prod / codes.vec         - product quantizer and one PQ code per node (id == index)
    // build() trains the codebook and PQ from the incoming nodes, then builds the graph.
    class VamanaIndex : public IIndex {
        std::string dir;
        DataStructures::Vamana vamana;
        std::unique_ptr<KMeans::CodeBook> codeBook;
        std::unique_ptr<KMeans::ProductQuantizer> pq;
        std::vector<std::vector<long long>> codes;
        bool loaded = false;

        std::string graphPath() const;
        std::string codeBookPath() const;
        std::string pqPath() const;
        std::string codesPath() const;

        void load(data::FactoryVector& factory);   // no-op when already loaded or nothing on disk
        void save() const;                         // codebook + PQ + all codes
        void appendLastCode() const;               // codes.back() only, used by add()
        static DataStructures::Metadata withDim(const DataStructures::Metadata& metadata, std::size_t dim);

    public:
        explicit VamanaIndex(std::string dir);

        std::string_view name() const override { return "vamana"; }
        bool needsBulkBuild() const override { return true; }
        bool exists() const override;
        std::size_t size() override;

        void build(DataStructures::INodeStream& nodes, IndexContext& ctx) override;
        std::size_t add(const data::IVector& vector, IndexContext& ctx) override;
        std::vector<SearchHit> search(const data::IVector& query, std::size_t k, IndexContext& ctx) override;
        std::unique_ptr<DataStructures::INodeStream> nodes(data::FactoryVector& factory) override;
        void drop() override;
    };
}
