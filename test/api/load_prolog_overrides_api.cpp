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

// A namespace prefix or default collation set through the StaticContext API is
// overridden by a prolog that declares the same prefix or a default collation,
// both a prolog loaded with StaticContext::loadProlog() and the prolog of a
// query compiled against the context. Two declarations within one prolog are
// still XQST0033 / XQST0038.

#include <iostream>
#include <string>

#include <zorba/config.h>
#include <zorba/item.h>
#include <zorba/iterator.h>
#include <zorba/static_context.h>
#include <zorba/store_manager.h>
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

const char CODEPOINT[] =
  "http://www.w3.org/2005/xpath-functions/collation/codepoint";
const char SECONDARY[] =
  "https://zorba-processor.github.io/zorba/collations/SECONDARY/en/EN";

// 'a' = 'A' under SECONDARY. Without ICU a collation has no strengths and
// compares code points, so the default collation is also observed by its URI.
#ifndef ZORBA_NO_ICU
const char SECONDARY_A_EQ_UPPER_A[] = "true";
#else
const char SECONDARY_A_EQ_UPPER_A[] = "false";
#endif /* ZORBA_NO_ICU */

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
    XQuery_t lQuery = z->compileQuery(aQuery, aSctx);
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

// "loaded", or "error: <code>".
std::string load(StaticContext_t const& aSctx, std::string const& aProlog)
{
  try
  {
    Zorba_CompilerHints_t lHints;
    aSctx->loadProlog(aProlog, lHints);
    return "loaded";
  }
  catch (ZorbaException const& e)
  {
    return error_code(e);
  }
}

// "added", or "error: <code>".
std::string add_namespace(StaticContext_t const& aSctx,
                          std::string const& aPrefix, std::string const& aURI)
{
  try
  {
    aSctx->addNamespace(aPrefix, aURI);
    return "added";
  }
  catch (ZorbaException const& e)
  {
    return error_code(e);
  }
}

// "set", or "error: <code>".
std::string set_default_collation(StaticContext_t const& aSctx,
                                  std::string const& aURI)
{
  try
  {
    aSctx->setDefaultCollation(aURI);
    return "set";
  }
  catch (ZorbaException const& e)
  {
    return error_code(e);
  }
}

const char NS_PROLOG[] =
  "declare namespace p = 'urn:prolog';\n"
  "declare function local:ns() { namespace-uri(<p:e/>) };\n";

const char COLLATION_PROLOG[] =
  "declare default collation "
  "'http://www.w3.org/2005/xpath-functions/collation/codepoint';\n"
  "declare function local:collation() { default-collation(), 'a' = 'A' };\n";

const char NS_AND_COLLATION_PROLOG[] =
  "declare namespace p = 'urn:prolog';\n"
  "declare default collation "
  "'http://www.w3.org/2005/xpath-functions/collation/codepoint';\n"
  "declare function local:ns() { namespace-uri(<p:e/>) };\n"
  "declare function local:collation() { default-collation(), 'a' = 'A' };\n";

void test_loaded_prolog_overrides_api_namespace(Zorba* z)
{
  StaticContext_t lSctx = z->createStaticContext();
  lSctx->addNamespace("p", "urn:api");
  CHECK_EQ(load(lSctx, NS_PROLOG), "loaded");
  // The API cannot rebind a prefix that the loaded prolog declared. (It runs
  // before any query: a context does not change after a compile against it.)
  CHECK_EQ(add_namespace(lSctx, "p", "urn:api2"), "error: XQST0033");
  CHECK_EQ(query(z, lSctx, "namespace-uri(<p:e/>), local:ns()"),
           "urn:prolog urn:prolog");
  CHECK_EQ(lSctx->getNamespaceURIByPrefix("p").str(), "urn:prolog");
  CHECK_EQ(query(z, lSctx->createChildContext(), "namespace-uri(<p:e/>)"),
           "urn:prolog");
}

void test_query_prolog_overrides_api_namespace(Zorba* z)
{
  StaticContext_t lSctx = z->createStaticContext();
  lSctx->addNamespace("p", "urn:api");
  CHECK_EQ(query(z, lSctx,
                 "declare namespace p = 'urn:query'; namespace-uri(<p:e/>)"),
           "urn:query");
  CHECK_EQ(query(z, lSctx, "namespace-uri(<p:e/>)"), "urn:api");
}

void test_loaded_prolog_overrides_api_collation(Zorba* z)
{
  StaticContext_t lSctx = z->createStaticContext();
  lSctx->setDefaultCollation(SECONDARY);
  // Observed through a child: a context does not change after a compile
  // against it, and the prolog loads into lSctx below.
  CHECK_EQ(query(z, lSctx->createChildContext(), "'a' = 'A'"),
           SECONDARY_A_EQ_UPPER_A);
  CHECK_EQ(load(lSctx, COLLATION_PROLOG), "loaded");
  // The API cannot set it again once the loaded prolog declared it.
  CHECK_EQ(set_default_collation(lSctx, SECONDARY), "error: XQST0038");
  CHECK_EQ(query(z, lSctx, "default-collation(), 'a' = 'A', local:collation()"),
           std::string(CODEPOINT) + " false " + CODEPOINT + " false");
  CHECK_EQ(lSctx->getDefaultCollation().str(), CODEPOINT);
}

void test_query_prolog_overrides_api_collation(Zorba* z)
{
  StaticContext_t lSctx = z->createStaticContext();
  lSctx->setDefaultCollation(SECONDARY);
  CHECK_EQ(query(z, lSctx,
                 std::string("declare default collation '") + CODEPOINT +
                 "'; default-collation(), 'a' = 'A'"),
           std::string(CODEPOINT) + " false");
  CHECK_EQ(query(z, lSctx, "default-collation()"), SECONDARY);
}

// Two bindings of a prefix within one prolog are XQST0033, whether or not the
// context has the prefix from the API; two default collations are XQST0038.
void test_duplicates_within_one_prolog(Zorba* z)
{
  const std::string lTwoNamespaces =
    "declare namespace p = 'urn:one';\n"
    "declare namespace p = 'urn:two';\n";
  const std::string lTwoCollations =
    std::string("declare default collation '") + CODEPOINT + "';\n"
    "declare default collation '" + SECONDARY + "';\n";

  CHECK_EQ(load(z->createStaticContext(), lTwoNamespaces), "error: XQST0033");
  CHECK_EQ(load(z->createStaticContext(), lTwoCollations), "error: XQST0038");

  StaticContext_t lSctx = z->createStaticContext();
  lSctx->addNamespace("p", "urn:api");
  lSctx->setDefaultCollation(SECONDARY);
  CHECK_EQ(load(lSctx, lTwoNamespaces), "error: XQST0033");
  lSctx = z->createStaticContext();
  lSctx->addNamespace("p", "urn:api");
  lSctx->setDefaultCollation(SECONDARY);
  CHECK_EQ(load(lSctx, lTwoCollations), "error: XQST0038");

  lSctx = z->createStaticContext();
  lSctx->addNamespace("p", "urn:api");
  lSctx->setDefaultCollation(SECONDARY);
  CHECK_EQ(query(z, lSctx, lTwoNamespaces + "1"), "error: XQST0033");
  CHECK_EQ(query(z, lSctx, lTwoCollations + "1"), "error: XQST0038");
}

// A child that loads a prolog overrides the values set through the API on the
// child itself and on its parent; the parent keeps its own.
void test_child_contexts(Zorba* z)
{
  StaticContext_t lParent = z->createStaticContext();
  lParent->addNamespace("p", "urn:api");
  lParent->setDefaultCollation(SECONDARY);

  StaticContext_t lChild = lParent->createChildContext();
  CHECK_EQ(load(lChild, NS_AND_COLLATION_PROLOG), "loaded");
  CHECK_EQ(query(z, lChild, "namespace-uri(<p:e/>), default-collation()"),
           std::string("urn:prolog ") + CODEPOINT);
  CHECK_EQ(query(z, lChild, "'a' = 'A'"), "false");
  CHECK_EQ(query(z, lParent, "namespace-uri(<p:e/>), default-collation()"),
           std::string("urn:api ") + SECONDARY);
  CHECK_EQ(query(z, lParent, "'a' = 'A'"), SECONDARY_A_EQ_UPPER_A);

  StaticContext_t lOwnChild = lParent->createChildContext();
  lOwnChild->addNamespace("p", "urn:child");
  lOwnChild->setDefaultCollation(SECONDARY);
  CHECK_EQ(load(lOwnChild, NS_AND_COLLATION_PROLOG),
           "loaded");
  CHECK_EQ(query(z, lOwnChild->createChildContext(),
                 "namespace-uri(<p:e/>), local:ns(), local:collation()"),
           std::string("urn:prolog urn:prolog ") + CODEPOINT + " false");
}

} // namespace


int
load_prolog_overrides_api(int argc, char* argv[])
{
  void* lStore = StoreManager::getStore();
  Zorba* lZorba = Zorba::getInstance(lStore);

  try
  {
    std::cout << "test_loaded_prolog_overrides_api_namespace" << std::endl;
    test_loaded_prolog_overrides_api_namespace(lZorba);
    std::cout << "test_query_prolog_overrides_api_namespace" << std::endl;
    test_query_prolog_overrides_api_namespace(lZorba);
    std::cout << "test_loaded_prolog_overrides_api_collation" << std::endl;
    test_loaded_prolog_overrides_api_collation(lZorba);
    std::cout << "test_query_prolog_overrides_api_collation" << std::endl;
    test_query_prolog_overrides_api_collation(lZorba);
    std::cout << "test_duplicates_within_one_prolog" << std::endl;
    test_duplicates_within_one_prolog(lZorba);
    std::cout << "test_child_contexts" << std::endl;
    test_child_contexts(lZorba);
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
