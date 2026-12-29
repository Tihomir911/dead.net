#pragma once

#include "deadnet/measurement/measurement_point.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace deadnet::storage {

    struct StoredMeasurment {

        std::int64_t id{0};
        
        measurement::MeasurementPoint point{};        
    
    };

    struct MeasurementQuery {
        
        std::chrono::system_clock::time_point from{};

        std::chrono::system_clock::time_point to{};

        std::optional<network::ConnectionType> connectiomType{};

        std::size_t limit{100};

        std::size_t offset{0};
    
    };

    class MeasurementRepository {

        public:

            virtual ~MeasurementRepository() = default;

            virtual std::int64_t save(const measurement::MeasurementPoint& point) = 0;

            [[nodiscard]] virtual std::optional<StoredMeasurment> findById(std::int64_t id) const = 0;
            
            [[nodiscard]] virtual std::vector<StoredMeasurment> find(const MeasurementQuery& query) const = 0;

            [[nodiscard]] virtual std::uint64_t count() const = 0;

            virtual std::uint64_t removeOlderThat(std::chrono::system_clock::time_point timestamp) = 0;
    
    };

}
