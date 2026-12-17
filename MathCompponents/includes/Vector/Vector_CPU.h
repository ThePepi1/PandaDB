#pragma once
#include "IVector.h"
#include <memory>
namespace data {
    class Vector_CPU : public IVector {
    public:
        Vector_CPU(size_t dimension);
        Vector_CPU(size_t dimension, double* external_data);
        Vector_CPU(size_t dimension, double value);
        Vector_CPU(size_t dimension, double* external_data, bool owner);
        Vector_CPU();
        ~Vector_CPU() override = default;

        std::unique_ptr<IVector> operator+(const IVector& other) const override;
        std::unique_ptr<IVector> operator-(const IVector& other) const override;
        double operator*(const IVector& other) const override;
        std::unique_ptr<IVector> operator/(double scalar) const override;
        std::unique_ptr<IVector> operator*(double scalar) const override;
        std::unique_ptr<IVector> operator+(double scalar) const override;
        std::unique_ptr<IVector> operator^(const IVector& other) const override;
        IVector& operator+= (const IVector& other) override;
        IVector& operator-= (const IVector& other) override;
        IVector& operator*= (double scalar) override;
        IVector& operator/= (double scalar) override;
        IVector& operator+= (double scalar) override;
        IVector& operator-= (double scalar) override;
        bool operator==(const IVector& other) override;
        void operator=(const IVector& other) override; 
        double norm() const override;
        std::unique_ptr<IVector> normalize() const override;
        std::unique_ptr<IVector> clone(size_t start, size_t dimension) const override;
        std::unique_ptr<IVector> view(size_t start, size_t dimension) const override;
    };
}
