#pragma once 
#include "ProcessBase.hpp"

class SinglePointPositioningProcessor : public ProcessBase {
public:
    SinglePointPositioningProcessor() = default;
    ~SinglePointPositioningProcessor() = default;

    int Solve()final;

    mgut::GVector GetAveragePosition() const {
        mgut::GVector average_position(4, 0.0);
        if (solution_vectors_.empty()) return average_position;
        for (const auto& solution : solution_vectors_) {
            average_position += solution;
        }
        average_position /= solution_vectors_.size();
        return average_position;
    }

private:
    void SolveOneFile(const std::string& file_path);

    void Initialize(const ProcessBase::TypePair& initial_types);

    // rover_dataset_ contains GNSS data and the navigation data.
    // solution_vector stores x, y, z, and receiver clock offset.
    bool SolveOneEpoch(mgut::GDS& rover_dataset_, mgut::GVector& solution_vector);

    static constexpr int kMaximumIterationCount = 10;
    mgut::GType::ValueType prefit_code_type_;

    std::vector<mgut::GVector> solution_vectors_;
};

