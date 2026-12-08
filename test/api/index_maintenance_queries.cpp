/*
 * Copyright 2006-2026 zorba.io
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// Queries compiled one after the other against one static context, each
// closed before the next one runs, update a collection with an automatic
// index declared in a module that the static context imports. Each update
// maintains the index within its own query: the index stays equal to the
// collection whichever query, closed or running, maintained it before.

#include <iostream>
#include <sstream>
#include <string>

#include <zorba/item.h>
#include <zorba/iterator.h>
#include <zorba/static_context.h>
#include <zorba/store_manager.h>
#include <zorba/uri_resolvers.h>
#include <zorba/xquery.h>
#include <zorba/zorba.h>
#include <zorba/zorba_exception.h>

using namespace zorba;

namespace {

int theFailures = 0;

#define CHECK_EQ(actual, expected)                                       \
  do {                                                                   \
    std::string const lActual = (actual);                                \
    std::string const lExpected = (expected);                            \
    if (lActual != lExpected) {                                          \
      std::cerr << __FILE__ << ":" << __LINE__ << ": expected \""        \
                << lExpected << "\", got \"" << lActual << "\""          \
                << std::endl;                                            \
      ++theFailures;                                                     \
    }                                                                    \
  } while (0)

const char MODULE_URL[] = "http://zorba-api.test/index-maintenance/store.xqlib";

const char MODULE_SRC[] =
  "module namespace t = 'urn:zorba:test:index-maintenance';\n"
  "import module namespace dml =\n"
  "  'https://zorba-processor.github.io/zorba/modules/store/static/collections/dml';\n"
  "declare namespace ann = 'https://zorba-processor.github.io/zorba/annotations';\n"
  "declare collection t:items as node()*;\n"
  "declare %ann:value-equality %ann:automatic index t:by-group\n"
  "  on nodes dml:collection(xs:QName('t:items'))\n"
  "  by xs:integer(@g) as xs:integer;\n";

const char PROLOG[] =
  "import module namespace t = 'urn:zorba:test:index-maintenance'\n"
  "  at 'http://zorba-api.test/index-maintenance/store.xqlib';\n"
  "import module namespace ddl =\n"
  "  'https://zorba-processor.github.io/zorba/modules/store/static/collections/ddl';\n"
  "import module namespace dml =\n"
  "  'https://zorba-processor.github.io/zorba/modules/store/static/collections/dml';\n"
  "import module namespace iddl =\n"
  "  'https://zorba-processor.github.io/zorba/modules/store/static/indexes/ddl';\n"
  "import module namespace idml =\n"
  "  'https://zorba-processor.github.io/zorba/modules/store/static/indexes/dml';\n";

// Items in group 1 through the index and through the collection, and the
// number of items in the collection.
const char COUNT_QUERY[] =
  "string-join((\n"
  "  string(count(idml:probe-index-point-value(xs:QName('t:by-group'), 1))),\n"
  "  string(count(dml:collection(xs:QName('t:items'))[@g = 1])),\n"
  "  string(count(dml:collection(xs:QName('t:items'))))), ' ')";

void releaseStream(std::istream* aStream)
{
  delete aStream;
}

class ModuleResolver : public URLResolver
{
public:
  Resource* resolveURL(String const& aUrl, EntityData const* aEntityData) override
  {
    if (aEntityData->getKind() != EntityData::MODULE || aUrl != MODULE_URL)
      return nullptr;
    return StreamResource::create(new std::istringstream(MODULE_SRC),
                                  &releaseStream);
  }
};

// Compiles aQuery against aSctx, runs it and closes it; returns the string
// values of the result, or "error: <message>".
std::string run(Zorba* z, StaticContext_t const& aSctx,
                std::string const& aQuery)
{
  try
  {
    XQuery_t lQuery = z->compileQuery(aQuery, aSctx);
    Iterator_t lIter = lQuery->iterator();
    lIter->open();
    std::string lRes;
    Item lItem;
    while (lIter->next(lItem))
      lRes += (lRes.empty() ? "" : " ") + lItem.getStringValue().str();
    lIter->close();
    lQuery->close();
    return lRes;
  }
  catch (ZorbaException const& e)
  {
    return std::string("error: ") + e.what();
  }
}

std::string item(unsigned aGroup, unsigned aKey)
{
  return "<item g='" + std::to_string(aGroup) + "' k='" +
    std::to_string(aKey) + "'/>";
}

} // namespace


int
index_maintenance_queries(int, char*[])
{
  void* lStore = StoreManager::getStore();
  Zorba* lZorba = Zorba::getInstance(lStore);

  try
  {
    ModuleResolver lResolver;
    StaticContext_t lSctx = lZorba->createStaticContext();
    lSctx->registerURLResolver(&lResolver);
    Zorba_CompilerHints_t lHints;
    lSctx->loadProlog(PROLOG, lHints);

    CHECK_EQ(run(lZorba, lSctx, "ddl:create(xs:QName('t:items'))"), "");
    CHECK_EQ(run(lZorba, lSctx, "iddl:create(xs:QName('t:by-group'))"), "");

    // Updating queries: each one applies its updates at its end.
    for (unsigned k = 0; k < 3; ++k)
    {
      CHECK_EQ(run(lZorba, lSctx,
                   "dml:insert(xs:QName('t:items'), (" + item(1, k) + ", " +
                   item(2, k) + "))"),
               "");
      std::string const n = std::to_string(k + 1);
      CHECK_EQ(run(lZorba, lSctx, COUNT_QUERY),
               n + " " + n + " " + std::to_string(2 * (k + 1)));
    }

    // Sequential queries: each statement applies its updates; each query
    // inserts an item of group 1 and deletes one of group 2.
    for (unsigned k = 3; k < 6; ++k)
    {
      CHECK_EQ(run(lZorba, lSctx,
                   "dml:insert(xs:QName('t:items'), " + item(1, k) + ");\n"
                   "dml:delete(dml:collection(xs:QName('t:items'))"
                   "[@g = 2][1]);\n"
                   "'done'"),
               "done");
      std::string const n = std::to_string(k + 1);
      CHECK_EQ(run(lZorba, lSctx, COUNT_QUERY),
               n + " " + n + " 6");
    }
  }
  catch (ZorbaException const& e)
  {
    std::cerr << "unexpected exception: " << e << std::endl;
    ++theFailures;
  }

  lZorba->shutdown();
  StoreManager::shutdownStore(lStore);

  if (theFailures)
    std::cerr << theFailures << " check(s) failed" << std::endl;
  return theFailures == 0 ? 0 : 1;
}
/* vim:set et sw=2 ts=2: */
