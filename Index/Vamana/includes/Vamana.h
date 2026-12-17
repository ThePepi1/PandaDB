#pragma once
#include <memory>
#include <string>
#include <vector>
#include "../../MathCompponents/includes/Vector/IVector.h"
#include "../includes/Vector/FactoryVector.h"
#include "../../Data/LinearStorage/includes/linearStorage.h"
#include "../../KMeans/includes/codeBook.h"
#include "../../Data/Space/includes/metadata.h"
#include "../../Data/VectorStream/includes/NodeStream.h"

namespace DataStructures{
    class Vamana{ 
        std::string filePath;
        private:
            std::string entryPointPath() const;
            std::size_t loadEntryPoint() const;          // 0 when the file is missing
            void saveEntryPoint(std::size_t id) const;
            // approximate medoid of the whole index, picked from a random sample of nodes
            std::size_t computeEntryPoint(data::FactoryVector &factory, const Metadata &metadata,
                                          metrics::IMetrics &metric, std::size_t sampleSize = 1000) const;
        std::string merge(std::vector<std::string> &files,  data::FactoryVector &factory, const Metadata &metadata);
            bool RobusePune(Node &node, data::FactoryVector &factory, const Metadata &metadata, LinearStorage<Node> &storage, metrics::IMetrics &metric); 
        public:
        std::vector<std::unique_ptr<Node>> search(const data::IVector& query, 
            const KMeans::ProductQuantizer &pq, std::vector<std::vector<long long>>& codebookAssignments,
             data::FactoryVector &factory, size_t K, const Metadata &metadata, metrics::IMetrics &metric);
        Vamana(const std::string& filePath);
        bool add(const data::IVector &vector, const KMeans::ProductQuantizer &pq, 
            std::vector<std::vector<long long>>& codebookAssignments, data::FactoryVector &factory, const Metadata &metadata, metrics::IMetrics &metric);
        bool buildIndex(INodeStream &stream, const KMeans::CodeBook &codebook, data::FactoryVector &factory, const Metadata &metadata, metrics::IMetrics &distance);
    };
    void removeDumpFiles(const std::string& filePath) ;
    
}