#pragma once

#include "deadnet/storage/measurement_repository.hpp"

#include <filesystem>
#include <memory>

namespace deadnet::storage {

    class SQLiteMeasurementRepository final : public MeasurementRepository {

        public:

            explicit SQLiteMeasurementRepository(const std::filesystem::path& databasePath);

            ~SQLiteMeasurementRepository() override;

            SQLiteMeasurementRepository(const SQLiteMeasurementRepository&) = delete;

            SQLiteMeasurementRepository& operator=(const SQLiteMeasurementRepository&) = delete;

            std::int64_t save(const measurement::MeasurementPoint& point) override;

            [[nodiscard]] std::optional<StoredMeasurement> findById(std::int64_t id) const override;

            [[nodiscard]] std::vector<StoredMeasurement> find(const MeasurementQuery& query) const override;

            [[nodiscard]] std::uint64_t count() const override;

            std::uint64_t removeOlderThan(std::chrono::system_clock::time_point timestamp) override;

        private:

            class Impl;

            std::unique_ptr<Impl> impl_;

    };

}
