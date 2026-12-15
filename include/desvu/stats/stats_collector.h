#pragma once

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <limits>
#include <memory>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "event_stats.h"
#include "time_weighted_stats.h"

namespace desvu {

/**
 * @brief Container for managing multiple statistics collectors.
 *
 * Provides a unified interface for collecting both event-based observations
 * and time-weighted statistics. Statistics are automatically created on
 * first use.
 */
class StatsCollector {
 private:
  std::unordered_map<std::string, std::unique_ptr<EventStats>> event_stats_;
  std::unordered_map<std::string, std::unique_ptr<TimeWeightedStats>>
      time_weighted_stats_;

 public:
  /**
   * @brief Default constructor.
   */
  StatsCollector() = default;

  /**
   * @brief Adds an event-based observation.
   *
   * Creates the statistic if it doesn't exist.
   *
   * @param name The name of the statistic
   * @param value The observed value
   */
  void Add(const std::string& name, double value) {
    auto it = event_stats_.find(name);
    if (it == event_stats_.end()) {
      event_stats_[name] = std::make_unique<EventStats>(name);
    }
    event_stats_[name]->Add(value);
  }

  /**
   * @brief Updates a time-weighted statistic to a new value.
   *
   * Creates the statistic if it doesn't exist.
   *
   * @param name The name of the statistic
   * @param time The current simulation time
   * @param value The new value
   */
  void Update(const std::string& name, double time, double value) {
    auto it = time_weighted_stats_.find(name);
    if (it == time_weighted_stats_.end()) {
      time_weighted_stats_[name] = std::make_unique<TimeWeightedStats>(name);
    }
    time_weighted_stats_[name]->Update(time, value);
  }

  /**
   * @brief Deprecated name of Update(name, time, value).
   */
  [[deprecated("Use Update(name, time, value) for time-weighted statistics")]]
  void Add(const std::string& name, double time, double value) {
    Update(name, time, value);
  }

  /**
   * @brief Gets an event-based statistic by name.
   * @param name The name of the statistic
   * @return The EventStats with this name
   * @throws std::out_of_range if there is no event-based statistic named name
   */
  const EventStats& GetEvent(const std::string& name) const {
    auto it = event_stats_.find(name);
    if (it == event_stats_.end())
      throw std::out_of_range(
          "StatsCollector::GetEvent: no event-based statistic named '" + name +
          "'");
    return *it->second;
  }


  /**
   * @brief Gets a time-weighted statistic by name.
   * @param name The name of the statistic
   * @return The TimeWeightedStats with this name
   * @throws std::out_of_range if there is no time-weighted statistic named name
   */
  const TimeWeightedStats& GetTimeWeighted(const std::string& name) const {
    auto it = time_weighted_stats_.find(name);
    if (it == time_weighted_stats_.end())
      throw std::out_of_range(
          "StatsCollector::GetTimeWeighted: no time-weighted statistic "
          "named '" + name + "'");
    return *it->second;
  }

  /**
   * @brief Checks if an event-based statistic exists.
   * @param name The name to check
   * @return true if the statistic exists
   */
  bool HasEvent(const std::string& name) const {
    return event_stats_.find(name) != event_stats_.end();
  }

  /**
   * @brief Checks if a time-weighted statistic exists.
   * @param name The name to check
   * @return true if the statistic exists
   */
  bool HasTimeWeighted(const std::string& name) const {
    return time_weighted_stats_.find(name) != time_weighted_stats_.end();
  }

  /**
   * @brief Gets all event-based statistic names.
   * @return Vector of names
   */
  std::vector<std::string> EventNames() const {
    std::vector<std::string> names;
    names.reserve(event_stats_.size());
    for (const auto& pair : event_stats_) {
      names.push_back(pair.first);
    }
    return names;
  }

  /**
   * @brief Gets all time-weighted statistic names.
   * @return Vector of names
   */
  std::vector<std::string> TimeWeightedNames() const {
    std::vector<std::string> names;
    names.reserve(time_weighted_stats_.size());
    for (const auto& pair : time_weighted_stats_) {
      names.push_back(pair.first);
    }
    return names;
  }

  /**
   * @brief Generates a full report of all statistics.
   * @param end_time The end time of the simulation (for time-weighted stats)
   * @return Formatted string with all statistics
   */
  std::string Report(double end_time) const {
    std::ostringstream oss;
    oss << "=== Statistics Report ===\n";

    bool first = true;
    for (const auto& pair : event_stats_) {
      if (!first) oss << "\n\n";
      oss << pair.second->Report();
      first = false;
    }

    for (const auto& pair : time_weighted_stats_) {
      if (!first) oss << "\n\n";
      oss << pair.second->Report(end_time);
      first = false;
    }

    return oss.str();
  }

  /**
   * @brief Writes all event-based observations as CSV (comma-separated).
   *
   * One column per statistic, sorted by name, and one observation per row.
   * Shorter columns are padded with empty cells. Values are written with
   * full precision. Time-weighted statistics are not included.
   *
   * @param out Stream to write to, e.g. a std::ofstream
   */
  void WriteCsv(std::ostream& out) const {
    std::vector<std::string> names = EventNames();
    std::sort(names.begin(), names.end());

    std::ostringstream csv;
    csv << std::setprecision(std::numeric_limits<double>::max_digits10);

    std::vector<const std::vector<double>*> columns;
    std::size_t row_count = 0;
    for (const std::string& name : names) {
      const std::vector<double>& values = GetEvent(name).Observations();
      columns.push_back(&values);
      row_count = std::max(row_count, values.size());
      csv << (columns.size() > 1 ? "," : "") << CsvField(name);
    }
    if (!columns.empty()) csv << '\n';

    for (std::size_t row = 0; row < row_count; ++row) {
      for (std::size_t col = 0; col < columns.size(); ++col) {
        if (col > 0) csv << ',';
        if (row < columns[col]->size()) csv << (*columns[col])[row];
      }
      csv << '\n';
    }

    out << csv.str();
  }

 private:
  /**
   * @brief Quotes a CSV field if it contains a comma, quote or line break.
   * @param text The field text
   * @return The text, quoted with inner quotes doubled when needed
   */
  static std::string CsvField(const std::string& text) {
    if (text.find_first_of(",\"\r\n") == std::string::npos) return text;

    std::string quoted = "\"";
    for (char c : text) {
      if (c == '"') quoted += '"';
      quoted += c;
    }
    return quoted + '"';
  }
};

}  // namespace desvu
