cmake_minimum_required(VERSION 4.2)
project(PandaDB)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(PANDA_TESTS "Build tests" ON)

if(PANDA_TESTS)
    include(FetchContent)
    FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_library(panda_lib SHARED
        MathCompponents/src/Matix/Matrix.cpp
        MathCompponents/src/Matix/Matrix_CPU.cpp
        Utils/config/CASH_SIZE/CASH_SIZE.cpp
        MathCompponents/src/Vector/IVector.cpp
        MathCompponents/includes/Vector/IVector.h
        MathCompponents/src/Vector/Vector_CPU.cpp
        MathCompponents/includes/Vector/Vector_CPU.h
        MathCompponents/includes/Vector/FactoryVector.h
        MathCompponents/src/Vector/FactoryVectorCPU.cpp
        MathCompponents/includes/Vector/FactoryVectorCPU.h
        Metrics/src/IMetrics.cpp
        Metrics/includes/IMetrics.h
        Metrics/src/MetricFactory.cpp
        Metrics/includes/MetricFactory.h
        Metrics/src/EuclideMetrics.cpp
        Metrics/includes/EuclideMetrics.h
        Metrics/src/register.cpp
        Metrics/includes/register.h
        Metrics/src/CosineSimilarityMetric.cpp
        Metrics/includes/CosineSimilarityMetric.h
        Metrics/src/DotMetric.cpp
        Metrics/includes/DotMetric.h
        Data/FlatIndex/src/FlatenIndex.cpp
        Data/FlatIndex/includes/FlatenIndex.h
        Algoritams/src/Sercher.cpp
        Algoritams/includes/Sercher.h
        Algoritams/includes/neighbor.h
        Algoritams/src/neighbor.cpp
        File/includes/FileMenager.h
        File/src/FileMenager.cpp
        File/includes/fileHendler.h
        File/src/fileHendler.cpp
        Utils/config/Block/Block.h
        Utils/config/Block/BLock.cpp
        KMeans/includes/codeBook.h
        Data/VectorStream/includes/VectorStreams.h
        Data/VectorStream/includes/IStream.h
        KMeans/src/codeBook.cpp
        KMeans/includes/productquntizier.h
        KMeans/includes/trainer.h
        KMeans/src/productquntizier.cpp
        KMeans/src/trainer.cpp
        Data/LinearStorage/includes/linearStorage.h
        Data/LinearStorage/src/linearStorage.cpp
        Data/LinearStorage/includes/linearStorageTraits.h
        Data/VectorStream/includes/ReaderStream.h
        Data/VectorStream/src/ReaderStream.cpp
        Data/VectorStream/includes/LoadStream.h
        Data/VectorStream/src/LoadStream.cpp
        Index/Vamana/includes/Vamana.h
        Data/Node/includes/Node.h
        Data/Node/src/Node.cpp
        Data/VectorStream/includes/NodeStream.h
        Data/Space/includes/metadata.h
        Index/Vamana/src/Vamana.cpp
        Index/Vamana/includes/ClusterNode.h
        Index/Vamana/src/ClusterNode.cpp
        Index/Vamana/includes/VamanaIndex.h
        Index/Vamana/src/VamanaIndex.cpp
        Index/Linear/includes/LinearIndex.h
        Index/Linear/src/LinearIndex.cpp
        Index/includes/IIndex.h
        Index/includes/IndexFactory.h
        Index/includes/IndexStreams.h
        Index/src/IndexFactory.cpp
        Index/src/registerIndexes.cpp
        File/includes/fileIO.h
        Utils/helperFunctions/includes/array.h
        Data/Space/src/metadata.cpp
        Data/Space/src/Space.cpp
        Data/VectorStream/src/StreamTransletor.cpp
        Data/VectorStream/includes/StreamTransletor.h
        Plugins/src/plugins.cpp
        Plugins/includes/plugins.h
        Plugins/includes/MetricPlugin.h
        Encoder/includes/IEncoder.h
        Encoder/includes/EncoderFactory.h
        Encoder/src/EncoderFactory.cpp
)

target_include_directories(panda_lib PUBLIC
        MathCompponents/includes
        Metrics/includes
)

set_target_properties(panda_lib PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_link_libraries(panda_lib PUBLIC ${CMAKE_DL_LIBS})

find_package(PkgConfig REQUIRED)
pkg_check_modules(URING REQUIRED IMPORTED_TARGET liburing)
target_link_libraries(panda_lib PUBLIC PkgConfig::URING)

include(CheckCXXCompilerFlag)
check_cxx_compiler_flag("-mavx2" HAS_AVX2)
check_cxx_compiler_flag("-mfma" HAS_FMA)
if(HAS_AVX2 AND HAS_FMA)
    target_compile_options(panda_lib PRIVATE
            -O3
            -mavx2
            -mfma
    )
endif()

find_package(TBB REQUIRED)
target_link_libraries(panda_lib PUBLIC TBB::tbb)


add_executable(PandaDB main.cpp)
target_link_libraries(PandaDB PRIVATE panda_lib)

install(TARGETS panda_lib PandaDB
        LIBRARY DESTINATION lib
        RUNTIME DESTINATION bin)

install(DIRECTORY MathCompponents/includes/ Metrics/includes/
        DESTINATION include/panda
        FILES_MATCHING PATTERN "*.h")

        
if(PANDA_TESTS)
    find_package(HDF5 REQUIRED COMPONENTS C)
    include(GoogleTest)

    add_executable(PandaDB_tests
            MathCompponents/test/matrix_test.cpp
            MathCompponents/test/vector_test.cpp
            Metrics/test/metrics_test.cpp
            Data/FlatIndex/test/FlatIndex_test.cpp
            Algoritams/tests/searcher_test.cpp
            File/test/fileTest.cpp
            Data/LinearStorage/test/linearStorageTest.cpp
            Index/Vamana/test/VamanaSearhTest.cpp
            Index/Vamana/test/VamanaAddTest.cpp
            Index/Linear/test/LinearIndexTest.cpp
            Data/Space/test/SpaceTest.cpp
    )
    target_link_libraries(PandaDB_tests
            PRIVATE
            panda_lib
            GTest::gtest_main
            HDF5::HDF5
    )

    add_executable(PandaDB_long_tests
            KMeans/test/loadTest.cpp
            Index/Vamana/test/VamanaTest.cpp
    )
    target_link_libraries(PandaDB_long_tests
            PRIVATE
            panda_lib
            GTest::gtest_main
    )

    gtest_discover_tests(PandaDB_tests)
    gtest_discover_tests(PandaDB_long_tests
            PROPERTIES LABELS "long"
    )
endif()