#pragma once
#include <cstddef>
#include <string>
#include "../../File/includes/fileHendler.h"
namespace DataStructures {
    struct Metadata { 
        std::size_t vectorDim = 0;
        std::size_t NeighborsSize = 64; // Number of neighbors to store for each vector (must be divisible by K)
        std::size_t beamSize = 4; // Number of candidates to consider during search
        std::size_t K = 2; // number of clusters to assign vectors
        std::size_t L = 50; // Number of candidates generated during index Building by Greedy Search
        std::size_t R = 32; // Number of candidates generated during index Building by Random 
        std::size_t Ef = 256;// Number of candidates generated during search it can change if K is bigger than Ef`
        std::size_t NumberOfClasters = 2;
        std::size_t NumberOfIterations = 25;
        std::size_t startSize = 10000; //Size where i change from Linear to Vamana graph search and do rebuild 
        std::size_t pqSubspaces = 8;   // ProductQuantizer: number of subspaces
        std::size_t pqCentroids = 256; // ProductQuantizer: centroids per subspace
        double alpha = 1.2;
        double TrainingProportion = 0.5; 
        std::string metrixSystem = "euclide";
        std::string indexType = "vamana";   // name registered in indexing::IndexFactory
        friend file::fileReader &operator>>(file::fileReader& reader, Metadata& metadata);
        friend file::fileReaderWriter &operator<<(file::fileReaderWriter& writer, const Metadata& metadata);
        friend file::fileReaderWriter &operator>>(file::fileReaderWriter& rw, Metadata& metadata) ;
    }; 
}