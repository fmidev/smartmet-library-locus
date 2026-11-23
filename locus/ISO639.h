#pragma once

#include <macgyver/PostgreSQLConnection.h>
#include <map>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace Locus
{
/**
 *   @brief Provides mapping of ISO 639 language code (all 3 types)
 *
 *   See https://en.wikipedia.org/wiki/List_of_ISO_639-1_codes
 */
class ISO639
{
 public:
  struct Entry
  {
    std::optional<std::string> iso639_1;
    std::optional<std::string> iso639_2;
    std::string iso639_3;
    std::string name;
  };

  ISO639() = default;

  // The 639-1 and 639-2 maps point to the entries of the 639-3 map of the same object
  ISO639(const ISO639& other);
  ISO639& operator=(const ISO639& other);
  ISO639(ISO639&& other) = default;
  ISO639& operator=(ISO639&& other) = default;

  ISO639(const Fmi::Database::PostgreSQLConnection& conn,
         const std::vector<std::string>& special_codes = std::vector<std::string>());

  void add(const Entry& entry);
  void add_special_code(const std::string& code);

  std::optional<Entry> get(const std::string& name) const;

  std::vector<std::string> get_codes(const std::string& name) const;

 private:
  std::map<std::string, const Entry*> iso639_1_map;
  std::map<std::string, const Entry*> iso639_2_map;
  std::map<std::string, Entry> iso639_3_map;

  void rebuild_pointers(const ISO639& other);
};

std::ostream& operator<<(std::ostream& os, const ISO639::Entry& entry);

}  // namespace Locus
