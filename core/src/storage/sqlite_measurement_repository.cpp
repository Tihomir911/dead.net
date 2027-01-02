#include "deadnet/storage/sqlite_measurement_repository.hpp"

#include <sqlite3.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace deadnet::storage {

    namespace {

        using Clock = std::chrono::system_clock;
        
        [[noreturn]] void throwSQLiteError(sqlite3* database, const std::string& operation) {

            throw std::runtime_error(operation + ": " + (database != nullptr ? sqlite3_errmsg(database) : "unknown SQLite error"));

        }

        void checkSQLiteResult(sqlite3* database, int result, const std::string& operation) {
            
            if (result != SQLITE_OK) {
                
                throwSQLiteError(database, operation);

            }
        
        }

        struct StatementDeleter {

            void operator()(sqlite3_stmt* statement) const noexcept {

                if (statement != nullptr) {

                    sqlite3_finalize(statement);
                }
        
            }
        };

        using Statement = std::unique_ptr<sqlite3_stmt, StatementDeleter>;
        
        Statement prepareStatement(sqlite3* database, const char* sql) {

            sqlite3_stmt* rawStatement = nullptr;
            
            const int result = sqlite3_prepare_v2(database, sql, -1, &rawStatement, nullptr);

            checkSQLiteResult(database, result, "Failed to prepare SQLite statement");

            return Statement(rawStatement);
        
        }

        void checkStepResult(sqlite3* database, int result, const std::string& operation) {
            
            if (result != SQLITE_ROW && result != SQLITE_DONE) {
            
                throwSQLiteError(database, operation);
            
            }
        }

        class Transaction {

            public:

                explicit Transaction(sqlite3* database) : database_(database) {

                    checkSQLiteResult(database_, sqlite3_exec(database_, "BEGIN IMMEDIATE TRANSACTION;", nullptr, nullptr, nullptr), "Failed to begin SQLite transaction");
            
                }

                ~Transaction() {
                    if (!committed_) {
                    
                        sqlite3_exec(database_, "ROLLBACK;", nullptr, nullptr, nullptr);
                
                    }
                }   

                Transaction(const Transaction&) = delete;
                Transaction& operator=(const Transaction&) = delete;

                void commit() {
                
                    checkSQLiteResult(database_, sqlite3_exec(database_, "COMMIT;", nullptr, nullptr, nullptr), "Failed to commit SQLite transaction");

                    committed_ = true;
                }

            private:

                sqlite3* database_;
                bool committed_{false};
                
            };

        std::tm toUtcTm(std::time_t value) {
            std::tm result{};

            #if defined(_WIN32)
            
            if (gmtime_s(&result, &value) != 0) {
                
                throw std::runtime_error("Failed to convert timestamp to UTC");
            
            }
            #else
            
            if (gmtime_r(&value, &result) == nullptr) {
                
                throw std::runtime_error("Failed to convert timestamp to UTC");
            
            }
            #endif

            return result;
        }

        std::string formatTimestamp(Clock::time_point timestamp) {
            const auto milliseconds = std::chrono::floor<std::chrono::milliseconds>(timestamp.time_since_epoch());

            const auto seconds =std::chrono::floor<std::chrono::seconds>(milliseconds);

            const auto remainder = milliseconds - std::chrono::duration_cast<std::chrono::milliseconds>(seconds);

            const std::time_t time = Clock::to_time_t(Clock::time_point(seconds));

            const std::tm utc = toUtcTm(time);

            std::ostringstream stream;

            stream << std::put_time(&utc, "%Y-%m-%dT%H:%M:%S") << '.' << std::setfill('0') << std::setw(3) << remainder.count() << 'Z';

            return stream.str();
        }

        std::string formatSessionDate(Clock::time_point timestamp) {

            const std::time_t time = Clock::to_time_t(timestamp);
            const std::tm utc = toUtcTm(time);

            std::ostringstream stream;
            stream << std::put_time(&utc, "%Y-%m-%d");

            return stream.str();
        }

        Clock::time_point parseTimestamp(const std::string& value) {

            int year = 0;
            int month = 0;
            int day = 0;
            int hour = 0;
            int minute = 0;
            int second = 0;
            int millisecond = 0;

            const int parsed = std::sscanf(value.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d.%3dZ", &year, &month, &day, &hour, &minute, &second, &millisecond);

            if (parsed != 7) {
                
                throw std::runtime_error("Invalid timestamp stored in database: " + value);
            
            }

            std::tm utc{};

            utc.tm_year = year - 1900;
            utc.tm_mon = month - 1;
            utc.tm_mday = day;
            utc.tm_hour = hour;
            utc.tm_min = minute;
            utc.tm_sec = second;

            #if defined(_WIN32)
            
            const std::time_t time = _mkgmtime(&utc);
            
            #else
            
            const std::time_t time = timegm(&utc);
            
            #endif

            if (time == static_cast<std::time_t>(-1)) {
                
                throw std::runtime_error( "Failed to parse timestamp: " + value);

            }

            return Clock::from_time_t(time) + std::chrono::milliseconds(millisecond);
        }

        const char* connectionTypeToString(network::ConnectionType type) {
            
            switch (type) {
            
                case network::ConnectionType::Unknown:
                    return "Unknown";

                case network::ConnectionType::WiFi:
                    return "WiFi";

                case network::ConnectionType::Ethernet:
                    return "Ethernet";

                case network::ConnectionType::Cellular:
                    return "Cellular";
            }

            throw std::invalid_argument("Unsupported network connection type");
        }

        network::ConnectionType connectionTypeFromString(const std::string& value) {
            
            if (value == "Unknown") {
            
                return network::ConnectionType::Unknown;
            
            }

            if (value == "WiFi") {

                return network::ConnectionType::WiFi;

            }

            if (value == "Ethernet") {

                return network::ConnectionType::Ethernet;
            }

            if (value == "Cellular") {

                return network::ConnectionType::Cellular;

            }

            throw std::runtime_error("Unknown connection type in database: " + value);

        }

        const char* statusToString(measurement::MeasurementStatus status) {
            
            switch (status) {
            
                case measurement::MeasurementStatus::Success:
                    return "success";

                case measurement::MeasurementStatus::Error:
                    return "error";
            }

            throw std::invalid_argument("Unsupported measurement status");
        }

        measurement::MeasurementStatus statusFromString(const std::string& value) {

            if (value == "success") {
            
                return measurement::MeasurementStatus::Success;
            
            }

            if (value == "error") {

                return measurement::MeasurementStatus::Error;

            }

            throw std::runtime_error("Unknown measurement status in database: " + value);
        }

        void bindOptionalDouble(sqlite3* database, sqlite3_stmt* statement, int index, const std::optional<double>& value) {
            
            const int result = value.has_value()
            
                ? sqlite3_bind_double(statement, index, *value) : sqlite3_bind_null(statement, index);

            checkSQLiteResult(database, result, "Failed to bind optional measurement value");
        }

        std::optional<double> readOptionalDouble(sqlite3_stmt* statement, int index) {
            
            if (sqlite3_column_type(statement, index) == SQLITE_NULL) {
            
                return std::nullopt;
            
            }

            return sqlite3_column_double(statement, index);
        }

        std::string readText(sqlite3* database, sqlite3_stmt* statement, int index) {
            
            const auto* value = sqlite3_column_text(statement, index);

            if (value == nullptr) {
                
                throwSQLiteError(database, "Unexpected NULL text value");
            
            }

            return reinterpret_cast<const char*>(value);
        }

        StoredMeasurement readStoredMeasurement(sqlite3* database, sqlite3_stmt* statement) {
            
            StoredMeasurement stored{};

            stored.id = sqlite3_column_int64(statement, 0);

            const double latitude = sqlite3_column_double(statement, 1);

            const double longitude = sqlite3_column_double(statement, 2);

            stored.point.coordinate = geography::GeographicCoordinate(latitude, longitude);

            stored.point.downloadMbps = readOptionalDouble(statement, 3);

            stored.point.uploadMbps = readOptionalDouble(statement, 4);

            stored.point.pingMs = readOptionalDouble(statement, 5);

            stored.point.jitterMs = readOptionalDouble(statement, 6);

            stored.point.packetLossPercent = readOptionalDouble(statement, 7);

            stored.point.connectionType = connectionTypeFromString(readText(database, statement, 8));

            stored.point.timestamp = parseTimestamp(readText(database, statement, 9));

            stored.point.status = statusFromString(readText(database, statement, 10));

            return stored;
        }

        constexpr const char* SELECT_MEASUREMENT_COLUMNS = "SELECT " "id, " "latitude, " "longitude, " "download_mbps, " "upload_mbps, " "ping_ms, " "jitter_ms, " "packet_loss_percent, " "connection_type, " "measured_at, " "status " "FROM measurements ";

        std::int64_t checkedSizeToInt64(std::size_t value) {
            if (value > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())) {
                
                throw std::overflow_error("Query limit or offset is too large");
            }

            return static_cast<std::int64_t>(value);
        }

    }

    class SQLiteMeasurementRepository::Impl {

        public:

            explicit Impl(const std::filesystem::path& databasePath) {
                
                const std::string path = databasePath.string();

                const int result = sqlite3_open_v2(path.c_str(), &database_, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr);

                if (result != SQLITE_OK) {
                    const std::string message = database_ != nullptr ? sqlite3_errmsg(database_) : "Failed to allocate SQLite connection";

                    if (database_ != nullptr) {

                        sqlite3_close(database_);

                        database_ = nullptr;
                    }

                    throw std::runtime_error("Failed to open database '" + path + "': " + message);
                }

                checkSQLiteResult(database_, sqlite3_exec(database_, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr), "Failed to enable SQLite foreign keys");

                checkSQLiteResult(database_, sqlite3_busy_timeout(database_, 5000), "Failed to configure SQLite busy timeout");
            }

            ~Impl() {
            
                if (database_ != nullptr) {
            
                    sqlite3_close(database_);
            
                }
            }

            Impl(const Impl&) = delete;
            Impl& operator=(const Impl&) = delete;

            sqlite3* database() const noexcept {
    
                return database_;
    
            }

        private:

            sqlite3* database_{nullptr};

        };

        SQLiteMeasurementRepository::SQLiteMeasurementRepository(const std::filesystem::path& databasePath) : impl_(std::make_unique<Impl>(databasePath)) {}

        SQLiteMeasurementRepository::~SQLiteMeasurementRepository() = default;

        std::int64_t SQLiteMeasurementRepository::save(const measurement::MeasurementPoint& point) {
        
            if (!point.isValid()) {
        
                throw std::invalid_argument("Cannot save an invalid measurement point");
        
            }

            sqlite3* database = impl_->database();

            Transaction transaction(database);

            const std::string sessionDate = formatSessionDate(point.timestamp);

            auto sessionStatement = prepareStatement(database, "INSERT INTO daily_sessions (session_date) " "VALUES (?1) " "ON CONFLICT(session_date) DO NOTHING;");

            checkSQLiteResult(database, sqlite3_bind_text(sessionStatement.get(), 1, sessionDate.c_str(), -1, SQLITE_TRANSIENT), "Failed to bind session date");

            checkStepResult(database, sqlite3_step(sessionStatement.get()), "Failed to create daily session");

            auto findSessionStatement = prepareStatement(database, "SELECT id " "FROM daily_sessions " "WHERE session_date = ?1;");

            checkSQLiteResult(database, sqlite3_bind_text(findSessionStatement.get(), 1, sessionDate.c_str(), -1, SQLITE_TRANSIENT), "Failed to bind session lookup date");

            const int sessionResult = sqlite3_step(findSessionStatement.get());

            if (sessionResult != SQLITE_ROW) {
            
                throwSQLiteError(database, "Failed to find daily session");
            
            }

            const std::int64_t sessionId = sqlite3_column_int64(findSessionStatement.get(), 0);

            auto insertStatement = prepareStatement(database, "INSERT INTO measurements (" "latitude, " "longitude, " "download_mbps, " "upload_mbps, " "ping_ms, " "jitter_ms, " "packet_loss_percent, " "connection_type, " "measured_at, " "status, " "session_id" ") VALUES (" "?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11" ");");

            checkSQLiteResult(database, sqlite3_bind_double(insertStatement.get(), 1, point.coordinate.latitude()), "Failed to bind latitude");

            checkSQLiteResult(database, sqlite3_bind_double(insertStatement.get(), 2, point.coordinate.longitude()), "Failed to bind longitude");

            bindOptionalDouble(database, insertStatement.get(), 3, point.downloadMbps);

            bindOptionalDouble(database, insertStatement.get(), 4, point.uploadMbps);

            bindOptionalDouble(database, insertStatement.get(), 5, point.pingMs);

            bindOptionalDouble(database, insertStatement.get(), 6, point.jitterMs);

            bindOptionalDouble( database, insertStatement.get(), 7, point.packetLossPercent);

            const std::string connectionType = connectionTypeToString(point.connectionType);

            checkSQLiteResult( database, sqlite3_bind_text( insertStatement.get(), 8, connectionType.c_str(), -1, SQLITE_TRANSIENT), "Failed to bind connection type");

            const std::string timestamp = formatTimestamp(point.timestamp);

            checkSQLiteResult(database, sqlite3_bind_text(insertStatement.get(), 9, timestamp.c_str(), -1, SQLITE_TRANSIENT), "Failed to bind measurement timestamp");

            const std::string status = statusToString(point.status);

            checkSQLiteResult(database, sqlite3_bind_text(insertStatement.get(), 10, status.c_str(), -1, SQLITE_TRANSIENT), "Failed to bind measurement status");

            checkSQLiteResult(database, sqlite3_bind_int64(insertStatement.get(), 11, sessionId ),"Failed to bind daily session ID" );

            checkStepResult(database, sqlite3_step(insertStatement.get()), "Failed to insert measurement");

            const std::int64_t measurementId = sqlite3_last_insert_rowid(database);

            transaction.commit();

            return measurementId;
        }

        std::optional<StoredMeasurement>
        SQLiteMeasurementRepository::findById( std::int64_t id) const {
            if (id <= 0) {
                
                return std::nullopt;
        
            }

            sqlite3* database = impl_->database();

            const std::string sql = std::string(SELECT_MEASUREMENT_COLUMNS) + "WHERE id = ?1;";

            auto statement = prepareStatement(database, sql.c_str());

            checkSQLiteResult(database, sqlite3_bind_int64(statement.get(), 1, id ), "Failed to bind measurement ID");

            const int result = sqlite3_step(statement.get());

            if (result == SQLITE_DONE) {
        
                return std::nullopt;

            }


            checkStepResult(database, result, "Failed to find measurement");

            return readStoredMeasurement(database, statement.get());
        }

        std::vector<StoredMeasurement>
        SQLiteMeasurementRepository::find( const MeasurementQuery& query) const {
        
            if (query.from.has_value() && query.to.has_value() && *query.from > *query.to) {
            
                throw std::invalid_argument("Measurement query start time is after end time");

            }

            sqlite3* database = impl_->database();

            std::string sql = SELECT_MEASUREMENT_COLUMNS;
            sql += "WHERE 1 = 1 ";

            if (query.from.has_value()) {
    
                sql += "AND measured_at >= ? ";
    
            }

            if (query.to.has_value()) {

                sql += "AND measured_at <= ? ";

            }

            if (query.connectionType.has_value()) {

                sql += "AND connection_type = ? ";
        
            }

            sql += "ORDER BY measured_at DESC, id DESC ";
            sql += "LIMIT ? OFFSET ?;";

            auto statement = prepareStatement(database, sql.c_str());

            int parameterIndex = 1;

            if (query.from.has_value()) {
       
                const std::string value = formatTimestamp(*query.from);

                checkSQLiteResult(database, sqlite3_bind_text(statement.get(), parameterIndex++, value.c_str(), -1, SQLITE_TRANSIENT), "Failed to bind query start time");
    
            }

            if (query.to.has_value()) {
    
                const std::string value = formatTimestamp(*query.to);

                checkSQLiteResult(database, sqlite3_bind_text(statement.get(), parameterIndex++, value.c_str(), -1, SQLITE_TRANSIENT), "Failed to bind query end time");
            }

            if (query.connectionType.has_value()) {

                const std::string value = connectionTypeToString(*query.connectionType);

                checkSQLiteResult(database, sqlite3_bind_text(statement.get(), parameterIndex++, value.c_str(), -1, SQLITE_TRANSIENT), "Failed to bind query connection type");
            }

            const std::int64_t limit = checkedSizeToInt64(query.limit);

            const std::int64_t offset = checkedSizeToInt64(query.offset);

            checkSQLiteResult(database, sqlite3_bind_int64(statement.get(), parameterIndex++, limit), "Failed to bind query limit");

            checkSQLiteResult( database, sqlite3_bind_int64(statement.get(), parameterIndex, offset), "Failed to bind query offset");

            std::vector<StoredMeasurement> measurements;

            while (true) {
    
                const int result = sqlite3_step(statement.get());

                if (result == SQLITE_DONE) {
    
                    break;
    
                }

                checkStepResult( database, result, "Failed to retrieve measurements");

                measurements.push_back(readStoredMeasurement( database, statement.get()));
            }

            return measurements;
        }

        std::uint64_t SQLiteMeasurementRepository::count() const {
            sqlite3* database = impl_->database();

            auto statement = prepareStatement(database, "SELECT COUNT(*) FROM measurements;");

            const int result = sqlite3_step(statement.get());

            if (result != SQLITE_ROW) {
            
                throwSQLiteError(database, "Failed to count measurements");
        
            }

            const sqlite3_int64 count = sqlite3_column_int64(statement.get(), 0);

            if (count < 0) {
        
                throw std::runtime_error("SQLite returned a negative measurement count");
        
            }


            return static_cast<std::uint64_t>(count);

        }

        std::uint64_t
        SQLiteMeasurementRepository::removeOlderThan(Clock::time_point timestamp) {
        
            (void)timestamp;


            throw std::logic_error("Measurement retention is not implemented yet: " "aggregation and history retention rules must be agreed first");
        }

    }
