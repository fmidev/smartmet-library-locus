// ======================================================================
/*!
 * \brief Interface of class Locus::Query
 */
// ======================================================================

#pragma once

#include "ISO639.h"
#include "SimpleLocation.h"
#include <macgyver/PostgreSQLConnection.h>
#include <macgyver/StringConversion.h>
#include <macgyver/TypeTraits.h>
#include <any>
#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <pqxx/pqxx>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

namespace Locus
{
class QueryOptions;

struct MainResultColumns
{
  int timezone = 0;
  int id = 0;
  int name = 0;
  int ansiname = 0;
  int elevation = 0;
  int dem = 0;
  int iso2 = 0;
  int features_code = 0;
  int municipalities_id = 0;
  int admin1 = 0;
  int lon = 0;
  int lat = 0;
  int population = 0;
  std::optional<int> override_name;
};

class Query
{
 public:
  using return_type = std::vector<SimpleLocation>;
  static const float default_radius;

  ~Query() = default;
  Query() = delete;
  Query(const Query& other) = delete;
  Query& operator=(const Query& other) = delete;
  Query(Query&& other) = delete;
  Query& operator=(Query&& other) = delete;

  Query(const std::string& theHost,
        const std::string& theUser,
        const std::string& thePass,
        const std::string& theDatabase);

  Query(const std::string& theHost,
        const std::string& theUser,
        const std::string& thePass,
        const std::string& theDatabase,
        const std::string& thePort);

  void SetDebug(bool theFlag);

  // Perform the queries
  return_type FetchByName(const QueryOptions& theOptions, const std::string& theName);
  return_type FetchByLatLon(const QueryOptions& theOptions,
                            float theLatitude,
                            float theLongitude,
                            float theRadius = default_radius);
  return_type FetchByLonLat(const QueryOptions& theOptions,
                            float theLongitude,
                            float theLatitude,
                            float theRadius = default_radius);
  return_type FetchById(const QueryOptions& theOptions, int theID);
  return_type FetchByKeyword(const QueryOptions& theOptions, const std::string& theKeyword);
  unsigned int CountKeywordLocations(const QueryOptions& theOptions, const std::string& theKeyword);

  static std::shared_ptr<const ISO639> get_iso639_table();

  void load_iso639_table(
      const std::vector<std::string>& special_codes = std::vector<std::string>());

  void cancel();

 private:
  // Helper methods
  std::string ResolveNameVariant(const QueryOptions& theOptions,
                                 int theId,
                                 const std::string& theSearchWord = "%");
  std::map<int, std::string> ResolveNameVariants(const QueryOptions& theOptions,
                                                 const std::vector<int>& theIds);

  void AddCountryConditions(const QueryOptions& theOptions, std::string& theQuery) const;
  void AddFeatureConditions(const QueryOptions& theOptions, std::string& theQuery) const;
  void AddKeywordConditions(const QueryOptions& theOptions, std::string& theQuery) const;

  return_type build_locations(const QueryOptions& theOptions,
                              const pqxx::result& theR,
                              const std::string& theSearchWord,
                              const std::string& theArea = "");

  std::map<int, std::string> getNameVariants(const QueryOptions& theOptions,
                                             const pqxx::result& theR,
                                             const MainResultColumns& cols,
                                             const std::string& theSearchWord = "%");

  std::map<std::string, std::string> getFeatures(const QueryOptions& theOptions,
                                                 const pqxx::result& theR);

  std::map<std::string, std::string> getCountryNames(const QueryOptions& theOptions,
                                                     const pqxx::result& theR);

  std::map<int, std::string> getMunicipalityNames(const QueryOptions& theOptions,
                                                  const pqxx::result& theR);

  std::map<std::string, std::string> getAdministrativeNames(const QueryOptions& theOptions,
                                                            const pqxx::result& theR);

  std::map<int, int> getFmisids(const QueryOptions& theOptions, const pqxx::result& theR);

  static std::vector<std::string> getLanguageCodes(const std::string& language);

  void SetOptions(const QueryOptions& theOptions);

  static std::shared_ptr<ISO639>& get_mutable_iso639_table();

  // ids for queries
  enum SQLQueryId : std::uint8_t
  {
    eResolveNameVariant,
    eResolveNameVariants,
    eFetchByName,
    eFetchByLonLat,
    eFetchById,
    eFetchByKeyword1,
    eFetchByKeyword2,
    eCountKeywordLocations
  };

  // ids for query parameters
  enum SQLQueryParameterId : std::uint8_t
  {
    eQueryOptions,
    eSearchWord,
    eFeatureCode,
    eGeonamesId,
    eCountryIso2Code,
    eMunicipalityId,
    eLocationName,
    eCountryPriorities,
    eFeaturePriorities,
    eLongitude,
    eLatitude,
    eRadius,
    eAdminCode,
    eGeonameId,
    eKeyword
  };

  std::unique_ptr<Fmi::Database::PostgreSQLConnection> conn;  // Location database connection
  bool debug = false;                                         // Print debug information if true
  bool recursive_query = false;                               // Infinite recursion prevention

  std::string constructSQLStatement(
      SQLQueryId theQueryId,
      const std::map<SQLQueryParameterId,
                     std::any>& theParams);  // construct SQL statement

  template <typename ValueType>
  std::enable_if_t<std::is_same_v<ValueType, std::string>, std::string> quote(
      const ValueType& value) const
  {
    return conn->quote(value);
  }

  template <typename ValueType>
  std::enable_if_t<std::is_integral_v<ValueType>, std::string> quote(const ValueType& value) const
  {
    return Fmi::to_string(value);
  }

  template <typename ContainerType>
  std::enable_if_t<Fmi::is_iterable<ContainerType>::value &&
                       !std::is_same_v<ContainerType, std::string>,
                   std::string>
  quote(const ContainerType& value) const
  {
    std::string result;
    for (const auto& item : value)
    {
      if (!result.empty())
        result += ", ";
      result += quote(item);
    }
    return result;
  }

  template <typename ValueType>
  std::enable_if_t<std::is_same_v<ValueType, std::string> || std::is_integral_v<ValueType>,
                   std::string>
  selectByValueCond(const std::string& column, const ValueType& value)
  {
    return column + "=" + quote(value);
  }

  template <typename ContainerType>
  std::enable_if_t<Fmi::is_iterable<ContainerType>::value, std::string> selectByValueCond(
      const std::string& column, const ContainerType& values) const
  {
    if (values.empty())
      return "";

    std::string result = column + " IN (";
    for (const auto& item : values)
    {
      if (!result.empty() && result.back() != '(')
        result += ", ";
      result += quote(item);
    }
    result += ")";
    return result;
  }
  // SQL generation helpers
  std::string languageCodeCondition(const std::string& language) const;
  std::string buildCasePriority(const std::string& column,
                                const std::list<std::string>& items,
                                const std::string& alias) const;
  std::string buildResolveNameVariantSQL(
      const QueryOptions& opts,
      const std::map<SQLQueryParameterId, std::any>& params) const;
  std::string buildResolveNameVariantsSQL(
      const QueryOptions& opts,
      const std::map<SQLQueryParameterId, std::any>& params) const;
  std::string buildFetchByNameSQL(const QueryOptions& opts,
                                   const std::map<SQLQueryParameterId, std::any>& params) const;
  std::string buildFetchByLonLatSQL(const QueryOptions& opts,
                                     const std::map<SQLQueryParameterId, std::any>& params) const;
  static std::string buildFetchByIdSQL(const std::map<SQLQueryParameterId, std::any>& params);
  std::string buildFetchByKeywordSQL(
      SQLQueryId queryId,
      const QueryOptions& opts,
      const std::map<SQLQueryParameterId, std::any>& params) const;
  std::string buildCountKeywordLocationsSQL(
      const std::map<SQLQueryParameterId, std::any>& params) const;

  // Location building helpers
  static std::optional<SimpleLocation> buildSingleLocation(
      const QueryOptions& opts,
      const pqxx::result::const_iterator& row,
      const MainResultColumns& cols,
      const std::map<int, std::string>& name_variants,
      const std::map<std::string, std::string>& country_cache,
      const std::map<int, std::string>& municipality_cache,
      const std::map<std::string, std::string>& admin_cache,
      const std::map<int, int>& fmisids,
      const std::map<std::string, std::string>& feature_cache,
      const std::string& theArea);
  static void sortByExactMatch(return_type& locations, const std::string& theSearchWord);
  void fetchFinnishMunicipalityNames(std::map<int, std::string>& names,
                                      const std::vector<int>& ids) const;
  void fetchAlternateMunicipalityNames(std::map<int, std::string>& names,
                                        const std::vector<int>& ids,
                                        const std::vector<std::string>& language_codes) const;
};  // class Query

}  // namespace Locus

// ======================================================================
