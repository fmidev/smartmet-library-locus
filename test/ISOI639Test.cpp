#include "ISO639.h"
#include "Query.h"
#include <macgyver/PostgreSQLConnection.h>
#include <regression/tframe.h>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

using namespace std;
using namespace Locus;

#ifndef DATABASE_HOST
#define DATABASE_HOST "smartmet-test"
#endif
#ifndef DATABASE_USER
#define DATABASE_USER "fminames_user"
#endif
#ifndef DATABASE_PASS
#define DATABASE_PASS "fminames_pw"
#endif
#ifndef DATABASE_PORT
#define DATABASE_PORT "5444"
#endif
#ifndef DATABASE
#define DATABASE "fminames"
#endif

namespace ISO639Test
{
void search_by_iso_639_1_name()
{
  ISO639 iso639;
  const ISO639::Entry e1 = {std::string("fi"), std::string("fin"), "fin", ""};
  const ISO639::Entry e2 = {std::string("fo"), std::string("bar"), "foo", ""};
  iso639.add(e1);
  iso639.add(e2);

  std::optional<ISO639::Entry> entry;
  entry = iso639.get("fi");
  if (!entry)
  {
    TEST_FAILED("Did not found language codes for Finland");
  }

  if (entry)
  {
    // std::cout << *entry << std::endl;
    if (entry->iso639_1)
    {
      if (*entry->iso639_1 != "fi")
      {
        TEST_FAILED("Got ISO 639-1 name '" + *entry->iso639_1 + "' ('fi' expected)");
      }
    }
    else
    {
      TEST_FAILED("ISO 639-1 name missing ('fi' expected)");
    }
  }

  entry = iso639.get("bar");
  if (!entry)
  {
    TEST_FAILED("Search by ISO 639-2 name failed");
  }

  if (entry)
  {
    // std::cout << *entry << std::endl;
    if (entry->iso639_1)
    {
      if (*entry->iso639_1 != "fo")
      {
        TEST_FAILED("Got ISO 639-1 name '" + *entry->iso639_1 + "' ('fo' expected)");
      }
    }
    else
    {
      TEST_FAILED("ISO 639-1 name missing ('fo' expected)");
    }

    if (entry->iso639_2)
    {
      if (*entry->iso639_2 != "bar")
      {
        TEST_FAILED("Got ISO 639-2 name '" + *entry->iso639_2 + "' ('bar' expected)");
      }
    }
    else
    {
      TEST_FAILED("ISO 639-2 name missing ('bar' expected)");
    }
  }

  TEST_PASSED();
}

// A copy must not refer to the entries of the object it was copied from

void copy_is_independent()
{
  ISO639 original;
  original.add({std::string("fi"), std::string("fin"), "fin", "Finnish"});

  ISO639 copy = original;

  // Replace the contents of the original object
  ISO639 other;
  other.add({std::string("sv"), std::string("swe"), "swe", "Swedish"});
  original = other;

  std::optional<ISO639::Entry> entry = copy.get("fi");
  if (!entry)
    TEST_FAILED("Did not find language code 'fi' from the copy");
  if (entry->iso639_3 != "fin" || entry->name != "Finnish")
    TEST_FAILED("Got ISO 639-3 code '" + entry->iso639_3 + "' named '" + entry->name +
                "' from the copy ('fin' named 'Finnish' expected)");

  // And the same for an assigned object
  ISO639 assigned;
  assigned = copy;
  copy = other;

  entry = assigned.get("fi");
  if (!entry)
    TEST_FAILED("Did not find language code 'fi' from the assigned object");
  if (entry->iso639_3 != "fin" || entry->name != "Finnish")
    TEST_FAILED("Got ISO 639-3 code '" + entry->iso639_3 + "' named '" + entry->name +
                "' from the assigned object ('fin' named 'Finnish' expected)");

  TEST_PASSED();
}

void failed_add_changes_nothing()
{
  ISO639 iso;
  iso.add({std::string("fi"), std::string("fin"), "fin", "Finnish"});

  // An invalid 639-1 code, then a duplicate one
  for (const std::string code : {"f1", "fi"})
  {
    try
    {
      iso.add({code, std::string("abc"), "abc", "Test"});
      TEST_FAILED("Adding ISO 639-1 code '" + code + "' should have failed");
    }
    catch (const tframe::failed&)
    {
      throw;
    }
    catch (...)
    {
    }
    if (iso.get("abc"))
      TEST_FAILED("A failed add with ISO 639-1 code '" + code + "' left code 'abc' behind");
  }

  // The entry can then be added with valid codes
  iso.add({std::string("ab"), std::string("abc"), "abc", "Test"});
  if (!iso.get("ab") || iso.get("ab")->iso639_3 != "abc")
    TEST_FAILED("Did not find language code 'ab' after a valid add");

  TEST_PASSED();
}

void load_from_geonames_and_search()
{
  Query lq(DATABASE_HOST, DATABASE_USER, DATABASE_PASS, DATABASE, DATABASE_PORT);

  std::optional<ISO639::Entry> entry;

  entry = lq.get_iso639_table()->get("lv");
  if (entry)
  {
    TEST_FAILED("Language codes not yet loaded");
  }

  lq.load_iso639_table({"wmo", "fmisid", "lpnn"});

  entry = lq.get_iso639_table()->get("lv");
  if (!entry)
  {
    TEST_FAILED("Did not found language codes for Latvia");
  }
  else
  {
    // std::cout << *entry << std::endl;
    if (!entry->iso639_1 || (*entry->iso639_1 != "lv") ||
        (!entry->iso639_2 || (*entry->iso639_2 != "lav")) || (entry->iso639_3 != "lav"))
    {
      std::ostringstream tmp;
      tmp << *entry;
      TEST_FAILED("Returned language codes " + tmp.str() + " differs from expected ones");
    }
  }

  // Houm: tietokannassa ovat ISO 639-2/T koodit. Pitäisikö olla ISO 639-2/B koodeja?
  //       https://en.wikipedia.org/wiki/List_of_ISO_639-1_codes
  // Sen vuoksi osa tarkistuksia alhaalla ovat kommntoittu pois

  entry = lq.get_iso639_table()->get("de");
  if (!entry)
  {
    TEST_FAILED("Searching 'ger' should return language codes for Germany");
  }
  else
  {
    // std::cout << *entry << std::endl;
    if (!entry->iso639_1 ||
        (*entry->iso639_1 != "de")
        //	  || (!entry->iso639_2 || (*entry->iso639_2 != "ger"))
        || (entry->iso639_3 != "deu"))
    {
      std::ostringstream tmp;
      tmp << *entry;
      TEST_FAILED("Returned language codes " + tmp.str() + " differs from expected ones");
    }

    //      const ISO639::Entry* entry2 = lq.get_iso639_table()->get("ger");
    //      if (entry2 != entry) {
    //	TEST_FAILED("Searching 'ger' should also return language codes for Germany");
    //    }

    std::optional<ISO639::Entry> entry3 = lq.get_iso639_table()->get("deu");
    if (!entry3 || (entry3->iso639_3 != entry->iso639_3))
    {
      TEST_FAILED("Searching 'deu' should also return language codes for Germany");
    }
  }

  entry = lq.get_iso639_table()->get("fmisid");
  if (!entry)
  {
    TEST_FAILED("Searching for fmisid should return special codes");
  }
  else
  {
    if (entry->iso639_1 || entry->iso639_2 || (entry->iso639_3 != "fmisid"))
    {
      std::ostringstream tmp;
      tmp << *entry;
      TEST_FAILED("Returned language codes " + tmp.str() + " differs from expected ones");
    }
  }

  TEST_PASSED();
}

// The actual test driver
class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void)
  {
    TEST(search_by_iso_639_1_name);
    TEST(copy_is_independent);
    TEST(failed_add_changes_nothing);
    TEST(load_from_geonames_and_search);
  }
};

}  // namespace ISO639Test

int main(void)
{
  cout << endl
       << "ISO639 (language codes) tester" << endl
       << "=============================" << endl;
  Fmi::Database::PostgreSQLConnection::disableReconnect();
  ISO639Test::tests t;
  return t.run();
}
