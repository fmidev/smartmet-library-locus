#include "ISO639.h"
#include <boost/regex.hpp>
#include <macgyver/Exception.h>
#include <exception>
#include <iostream>
#include <pqxx/pqxx>
#include <utility>

Locus::ISO639::ISO639(const Fmi::Database::PostgreSQLConnection& conn,
                      const std::vector<std::string>& special_codes)
{
  std::string sql = "select iso_639_1, iso_639_2, iso_639_3, name from languages";
  pqxx::result res = conn.executeNonTransaction(sql);

  const auto idx_iso_639_1 = res.column_number("iso_639_1");
  const auto idx_iso_639_2 = res.column_number("iso_639_2");
  const auto idx_iso_639_3 = res.column_number("iso_639_3");
  const auto idx_name = res.column_number("name");

  for (pqxx::result::const_iterator row = res.begin(); row != res.end(); ++row)
  {
    Entry entry;
    entry.iso639_3 = (*row)[idx_iso_639_3].as<std::string>();
    entry.name = (*row)[idx_name].as<std::string>();
    const auto c1 = (*row)[idx_iso_639_1];
    if (!c1.is_null())
    {
      entry.iso639_1 = c1.as<std::string>();
    }
    const auto c2 = (*row)[idx_iso_639_2];
    if (!c2.is_null())
    {
      entry.iso639_2 = c2.as<std::string>();
    }
    try
    {
      add(entry);
    }
    catch (const std::exception& e)
    {
      std::cout << "Error reading language codes: " << entry << ": " << e.what() << '\n';
    }
  }

  for (const std::string& code : special_codes)
  {
    add_special_code(code);
  }
}

Locus::ISO639::ISO639(const Locus::ISO639& other) : iso639_3_map(other.iso639_3_map)
{
  rebuild_pointers(other);
}

Locus::ISO639& Locus::ISO639::operator=(const Locus::ISO639& other)
{
  if (this != &other)
  {
    iso639_3_map = other.iso639_3_map;
    rebuild_pointers(other);
  }
  return *this;
}

// Make the 639-1 and 639-2 maps point to the entries of this object instead of the other one

void Locus::ISO639::rebuild_pointers(const Locus::ISO639& other)
{
  iso639_1_map.clear();
  iso639_2_map.clear();
  for (const auto& item : other.iso639_1_map)
    iso639_1_map.emplace(item.first, &iso639_3_map.at(item.second->iso639_3));
  for (const auto& item : other.iso639_2_map)
    iso639_2_map.emplace(item.first, &iso639_3_map.at(item.second->iso639_3));
}

void Locus::ISO639::add(const Locus::ISO639::Entry& entry)
{
  // Check everything before changing anything, so that a failed add leaves no partial entry

  const boost::regex r_c2("[a-z][a-z]");
  const boost::regex r_c3("[a-z][a-z][a-z]");
  if (!boost::regex_match(entry.iso639_3, r_c3))
  {
    throw Fmi::Exception(BCP, "Invalid ISO 639-3 language code " + entry.iso639_3);
  }

  if (iso639_3_map.count(entry.iso639_3) > 0)
  {
    throw Fmi::Exception(BCP, "Duplicate ISO 639-3 language code " + entry.iso639_3);
  }

  if (entry.iso639_1)
  {
    if (!boost::regex_match(*entry.iso639_1, r_c2))
    {
      throw Fmi::Exception(BCP, "Invalid ISO 639-1 language code " + *entry.iso639_1);
    }
    if (iso639_1_map.count(*entry.iso639_1) > 0)
    {
      throw Fmi::Exception(BCP, "Duplicate ISO 639-1 language code " + *entry.iso639_1);
    }
  }

  const bool add_639_2 = (entry.iso639_2 && (*entry.iso639_2 != entry.iso639_3));
  if (add_639_2)
  {
    if (!boost::regex_match(*entry.iso639_2, r_c3))
    {
      throw Fmi::Exception(BCP, "Invalid ISO 639-2 language code " + *entry.iso639_2);
    }
    if (iso639_2_map.count(*entry.iso639_2) > 0)
    {
      throw Fmi::Exception(BCP, "Duplicate ISO 639-2 language code " + *entry.iso639_2);
    }
  }

  const Locus::ISO639::Entry* current = &iso639_3_map.emplace(entry.iso639_3, entry).first->second;
  if (entry.iso639_1)
    iso639_1_map.emplace(*entry.iso639_1, current);
  if (add_639_2)
    iso639_2_map.emplace(*entry.iso639_2, current);
}

void Locus::ISO639::add_special_code(const std::string& code)
{
  Entry entry;
  entry.iso639_3 = code;
  iso639_3_map.emplace(code, entry);
}

std::optional<Locus::ISO639::Entry> Locus::ISO639::get(const std::string& name) const
{
  if (name.length() == 2)
  {
    auto it = iso639_1_map.find(name);
    if (it == iso639_1_map.end())
      return std::nullopt;

    return *it->second;
  }

  if (name.length() < 3)
    return std::nullopt;

  auto it1 = iso639_3_map.find(name);
  if (it1 != iso639_3_map.end())
    return it1->second;

  auto it2 = iso639_2_map.find(name);
  if (it2 == iso639_2_map.end())
    return std::nullopt;

  return *it2->second;
}

std::ostream& Locus::operator<<(std::ostream& os, const Locus::ISO639::Entry& entry)
{
  os << R"("LanguageCodes": { "iso_639-3": ")" << entry.iso639_3 << '"';
  if (entry.iso639_1)
  {
    os << R"(, "iso_639-1": ")" << *entry.iso639_1 << "\"";
  }
  if (entry.iso639_2)
  {
    os << R"(, "iso_639-2": ")" << *entry.iso639_2 << "\"";
  }
  os << R"(, "description": ")" << entry.name << "\"}";
  return os;
}

std::vector<std::string> Locus::ISO639::get_codes(const std::string& name) const
{
  std::vector<std::string> result;
  std::optional<Entry> entry = get(name);
  if (entry)
  {
    result.push_back(entry->iso639_3);
    if (entry->iso639_2 && (entry->iso639_2 != entry->iso639_3))
    {
      result.push_back(*entry->iso639_2);
    }
    if (entry->iso639_1)
    {
      result.push_back(*entry->iso639_1);
    }
  }
  else
  {
    // FIXME: do we need this
    result.push_back(name);
  }
  return result;
}
