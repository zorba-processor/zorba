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

// After a StaticContext::loadProlog() that fails, the static context and its
// children behave as if the call never happened, and a corrected prolog then
// loads into the same context.

#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <zorba/config.h>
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

#define CHECK_NE(actual, unexpected)                                     \
  do {                                                                   \
    std::string const lActual = (actual);                                \
    if (lActual == (unexpected)) {                                       \
      std::cerr << __FILE__ << ":" << __LINE__ << ": unexpected \""      \
                << lActual << "\"" << std::endl;                         \
      ++theFailures;                                                     \
    }                                                                    \
  } while (0)

// Appended to a declaration: the function refers to an undeclared variable
// (XPST0008), after the declaration was bound. The corrected prolog declares
// a function with the same name.
const char FAILING_TAIL[] = "declare function local:fail() { $undeclared };\n";
const char CORRECTED_TAIL[] = "declare function local:fail() { 'ok' };\n";

const char SCTX_IMPORT[] =
  "import module namespace sctx = "
  "'https://zorba-processor.github.io/zorba/modules/sctx';\n";

Zorba_opt_level_t theOptLevel = ZORBA_OPT_LEVEL_O1;

std::string error_code(ZorbaException const& e)
{
  return std::string("error: ") + e.diagnostic().qname().localname();
}

// The string values of the result of aQuery compiled against aSctx, or
// "error: <code>".
std::string query(Zorba* z, StaticContext_t const& aSctx,
                  std::string const& aQuery)
{
  try
  {
    Zorba_CompilerHints_t lHints;
    lHints.opt_level = theOptLevel;
    XQuery_t lQuery = z->compileQuery(aQuery, aSctx, lHints);
    Iterator_t lIter = lQuery->iterator();
    lIter->open();
    std::string lRes;
    Item lItem;
    while (lIter->next(lItem))
    {
      if (!lRes.empty())
        lRes += " ";
      lRes += lItem.getStringValue().str();
    }
    lIter->close();
    return lRes;
  }
  catch (ZorbaException const& e)
  {
    return error_code(e);
  }
}

// A query compiled against a context that a prolog is then loaded into, as
// a child created now sees it: a context must not change once a query was
// compiled against it (debug multithreaded builds assert it).
std::string query_before_load(Zorba* z, StaticContext_t const& aSctx,
                              std::string const& aQuery)
{
  return query(z, aSctx->createChildContext(), aQuery);
}

std::string load(StaticContext_t const& aSctx, std::string const& aProlog)
{
  try
  {
    Zorba_CompilerHints_t lHints;
    lHints.opt_level = theOptLevel;
    aSctx->loadProlog(aProlog, lHints);
    return "loaded";
  }
  catch (ZorbaException const& e)
  {
    return error_code(e);
  }
}

void release_stream(std::istream* aStream)
{
  std::unique_ptr<std::istream> lOwned(aStream);
}

Resource* string_resource(char const* aText)
{
  return StreamResource::create(
      std::make_unique<std::istringstream>(aText).release(), &release_stream);
}

// Library modules urn:m (a variable and a function) and urn:bad (fails), and
// the schema urn:s (one element declaration).
class Resolver : public URLResolver
{
public:
  Resource* resolveURL(String const& aUrl, EntityData const* aData) override
  {
    if (aData->getKind() == EntityData::MODULE && aUrl == "urn:m")
      return string_resource(
          "module namespace m = 'urn:m';\n"
          "declare variable $m:x := 'x';\n"
          "declare function m:f() { 'f' };\n");
    if (aData->getKind() == EntityData::MODULE && aUrl == "urn:bad")
      return string_resource(
          "module namespace b = 'urn:bad';\n"
          "declare variable $b:x := 'x';\n"
          "declare function b:f() { $undeclared };\n");
    if (aData->getKind() == EntityData::SCHEMA && aUrl == "urn:s")
      return string_resource(
          "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'"
          " targetNamespace='urn:s'>"
          "<xs:element name='e' type='xs:integer'/>"
          "</xs:schema>");
    return NULL;
  }
};

Resolver theResolver;

StaticContext_t create_context(Zorba* z)
{
  StaticContext_t lSctx = z->createStaticContext();
  lSctx->registerURLResolver(&theResolver);
  return lSctx;
}

struct Declaration
{
  char const* theKind;
  char const* theProlog;
  char const* theQuery;   // observes the declaration
  bool theChildrenSeeIt;  // children created before the load see it
};

const Declaration DECLARATIONS[] =
{
  { "namespace", "declare namespace p = 'urn:p';\n",
    "namespace-uri(<p:e/>)", true },
  { "default element namespace", "declare default element namespace 'urn:d';\n",
    "namespace-uri(<e/>)", true },
  { "default function namespace",
    "declare default function namespace 'urn:f';\n",
    "count((1, 2))", true },
  { "variable", "declare variable $v := 'v';\n", "$v", true },
  { "function", "declare function local:f() { 'f' };\n", "local:f()", true },
  { "context item", "declare context item := 'c';\n", ".", true },
  { "decimal format",
    "declare default decimal-format decimal-separator = ','"
    " grouping-separator = '.';\n",
    "format-number(1.5, '0,0')", true },
  { "option", "declare namespace o = 'urn:o'; declare option o:x 'v';\n",
    "sctx:option(QName('urn:o', 'x'))", true },
  { "boundary-space", "declare boundary-space preserve;\n",
    "sctx:boundary-space-policy()", true },
  { "ordering", "declare ordering unordered;\n", "sctx:ordering-mode()", true },
  { "empty order", "declare default order empty least;\n",
    "sctx:default-order()", true },
  { "construction", "declare construction strip;\n",
    "sctx:construction-mode()", true },
  { "copy-namespaces", "declare copy-namespaces no-preserve, no-inherit;\n",
    "sctx:copy-namespaces-mode()", false },
  { "base-uri", "declare base-uri 'http://example.org/b/';\n",
    "static-base-uri()", true },
  { "default collation",
    "declare default collation "
    "'https://zorba-processor.github.io/zorba/collations/SECONDARY/en/EN';\n",
    "default-collation()", true },
  { "module import", "import module namespace m = 'urn:m';\n",
    "Q{urn:m}f(), $Q{urn:m}x", true },
#ifndef ZORBA_NO_XMLSCHEMA
  { "schema import", "import schema namespace s = 'urn:s';\n",
    "count(sctx:in-scope-element-declarations()"
    "[namespace-uri-from-QName(.) eq 'urn:s'])", false },
#endif
};

// Every declaration kind, in a prolog that fails after binding it: the
// context, a child created before the failure and one created after it see
// what a fresh context sees. The corrected prolog then loads, and the
// children see the declaration unless they took the setting from the context
// when they were created (copy-namespaces) or have their own (schemas).
void test_declaration(Zorba* z, Declaration const& aDecl)
{
  std::cout << "  " << aDecl.theKind << std::endl;
  std::string const lQuery = std::string(SCTX_IMPORT) + aDecl.theQuery;

  std::string const lBefore = query(z, create_context(z), lQuery);
  StaticContext_t lLoaded = create_context(z);
  CHECK_EQ(load(lLoaded, aDecl.theProlog), "loaded");
  std::string const lAfter = query(z, lLoaded, lQuery);
  CHECK_NE(lAfter, lBefore);

  StaticContext_t lSctx = create_context(z);
  StaticContext_t lEarlyChild = lSctx->createChildContext();
  CHECK_EQ(load(lSctx, std::string(aDecl.theProlog) + FAILING_TAIL),
           "error: XPST0008");
  StaticContext_t lLateChild = lSctx->createChildContext();
  CHECK_EQ(query_before_load(z, lSctx, lQuery), lBefore);
  CHECK_EQ(query(z, lEarlyChild, lQuery), lBefore);
  CHECK_EQ(query(z, lLateChild, lQuery), lBefore);
  CHECK_EQ(query_before_load(z, lSctx, "local:fail()"), "error: XPST0017");

  CHECK_EQ(load(lSctx, std::string(aDecl.theProlog) + CORRECTED_TAIL),
           "loaded");
  CHECK_EQ(query(z, lSctx, lQuery), lAfter);
  std::string const lChildAfter = aDecl.theChildrenSeeIt ? lAfter : lBefore;
  CHECK_EQ(query(z, lEarlyChild, lQuery), lChildAfter);
  CHECK_EQ(query(z, lLateChild, lQuery), lChildAfter);
  CHECK_EQ(query(z, lSctx, "local:fail()"), "ok");
}

// A prolog that fails while it compiles an imported module binds nothing of
// it, and the context then loads another import.
void test_failed_module(Zorba* z)
{
  StaticContext_t lSctx = create_context(z);
  CHECK_EQ(load(lSctx, "import module namespace b = 'urn:bad';\n"),
           "error: XPST0008");
  CHECK_EQ(query_before_load(z, lSctx, "$Q{urn:bad}x"), "error: XPST0008");
  CHECK_EQ(query_before_load(z, lSctx, "b:f()"), "error: XPST0081");
  CHECK_EQ(load(lSctx, "import module namespace m = 'urn:m';\n"), "loaded");
  CHECK_EQ(query(z, lSctx, "m:f(), $m:x"), "f x");
}

// What the application set on the context before the failed prolog stays.
void test_api_settings_stay(Zorba* z)
{
  StaticContext_t lSctx = create_context(z);
  lSctx->addNamespace("q", "urn:api");
  lSctx->setBaseURI("http://example.org/api/");
  lSctx->setBoundarySpacePolicy(preserve_space);
  std::vector<String> lURIPath(1, "/api/path/");
  lSctx->setURIPath(lURIPath);

  CHECK_EQ(load(lSctx, std::string("declare namespace p = 'urn:p';\n"
                                   "declare boundary-space strip;\n")
                       + FAILING_TAIL),
           "error: XPST0008");

  CHECK_EQ(query(z, lSctx, "namespace-uri(<q:e/>)"), "urn:api");
  CHECK_EQ(query(z, lSctx, "static-base-uri()"), "http://example.org/api/");
  CHECK_EQ(query(z, lSctx,
                 std::string(SCTX_IMPORT) + "sctx:boundary-space-policy()"),
           "preserve");
  std::vector<String> lGot;
  lSctx->getURIPath(lGot);
  CHECK_EQ(lGot.size() == 1 ? lGot[0].str() : std::string("?"), "/api/path/");
}

// A child that fails to extend the prolog of its parent leaves that prolog
// intact, and then extends it.
void test_child_of_loaded_parent(Zorba* z)
{
  StaticContext_t lParent = create_context(z);
  CHECK_EQ(load(lParent, "declare variable $pv := 'p';\n"
                         "declare function local:pf() { 'pf' };\n"),
           "loaded");
  StaticContext_t lChild = lParent->createChildContext();
  CHECK_EQ(load(lChild, std::string("declare variable $cv := 'c';\n")
                        + FAILING_TAIL),
           "error: XPST0008");
  CHECK_EQ(query_before_load(z, lChild, "$pv, local:pf()"), "p pf");
  CHECK_EQ(query_before_load(z, lChild, "$cv"), "error: XPST0008");
  CHECK_EQ(query(z, lParent, "$pv, local:pf()"), "p pf");
  CHECK_EQ(load(lChild, "declare variable $cv := 'c';\n"
                        "declare function local:cf() { $pv, $cv };\n"),
           "loaded");
  CHECK_EQ(query(z, lChild, "local:cf()"), "p c");
}

// A child created before the failure outlives the application's handle on
// its parent.
void test_child_outlives_parent(Zorba* z)
{
  StaticContext_t lChild;
  {
    StaticContext_t lParent = create_context(z);
    lChild = lParent->createChildContext();
    CHECK_EQ(load(lParent, std::string("declare variable $v := 'v';\n")
                           + FAILING_TAIL),
             "error: XPST0008");
  }
  CHECK_EQ(query_before_load(z, lChild, "$v"), "error: XPST0008");
  CHECK_EQ(load(lChild, "declare variable $v := 'v';\n"), "loaded");
  CHECK_EQ(query(z, lChild, "$v"), "v");
}

} // namespace


int
load_prolog_failure(int argc, char* argv[])
{
  void* lStore = StoreManager::getStore();
  Zorba* lZorba = Zorba::getInstance(lStore);

  const Zorba_opt_level_t OPT_LEVELS[] =
    { ZORBA_OPT_LEVEL_O0, ZORBA_OPT_LEVEL_O1, ZORBA_OPT_LEVEL_O2 };

  try
  {
    for (Zorba_opt_level_t lLevel : OPT_LEVELS)
    {
      theOptLevel = lLevel;
      std::cout << "O" << static_cast<int>(lLevel) << std::endl;
      std::cout << "test_declaration" << std::endl;
      for (Declaration const& lDecl : DECLARATIONS)
        test_declaration(lZorba, lDecl);
      std::cout << "test_failed_module" << std::endl;
      test_failed_module(lZorba);
      std::cout << "test_api_settings_stay" << std::endl;
      test_api_settings_stay(lZorba);
      std::cout << "test_child_of_loaded_parent" << std::endl;
      test_child_of_loaded_parent(lZorba);
      std::cout << "test_child_outlives_parent" << std::endl;
      test_child_outlives_parent(lZorba);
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
