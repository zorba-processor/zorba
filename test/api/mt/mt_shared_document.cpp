/*
 * Copyright 2006-2016 zorba.io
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

// Queries on 2, 4 and 8 threads that navigate one shared document, and API
// items of its nodes copied and released between the queries. The nodes of
// the document go from 0 to 1 references and back on every thread; once
// enough of those changes come from different threads, the document's tree
// counts them on per-thread slots. Every result must be the one of a single
// thread, and the document must be freed once released.

#include <string>
#include <vector>

#include <zorba/store_manager.h>

#include "mt_test.h"

using namespace zorba;
using namespace zorba::mt_test;

namespace {

const unsigned RUNS = 4;

const std::string BUILD =
  "document { <a>{ for $i in 1 to 150 "
  "return <b n='{$i}' m='{$i mod 17}'>{ for $j in 1 to 3 "
  "return <c k='{$j}'>{$i * $j}</c> }</b> }</a> }";

const char* const QUERIES[] = {
  "declare variable $d external; "
  "count(for $x in $d//b, $y in $d//b where $x/@m = $y/@n return 1)",
  "declare variable $d external; "
  "string-join(for $b in $d/a/b[c/@k = 2] return string($b/c[2]), ',')",
  "declare variable $d external; "
  "sum(for $c in $d//c return xs:integer($c))",
};

std::string query(Zorba* aZorba, Item const& aDoc, const char* aQuery,
                  std::vector<Item>* aKeep)
{
  XQuery_t lQuery = aZorba->compileQuery(aQuery);
  lQuery->getDynamicContext()->setVariable("d", aDoc);
  std::string const lResult = drain(lQuery);

  if (aKeep != NULL)
  {
    XQuery_t lNodes = aZorba->compileQuery(
      "declare variable $d external; $d//c[@k = 3]");
    lNodes->getDynamicContext()->setVariable("d", aDoc);
    Iterator_t lIter = lNodes->iterator();
    lIter->open();
    Item lNode;
    while (lIter->next(lNode))
      aKeep->push_back(lNode);
    lIter->close();
  }
  return lResult;
}

} // namespace


int
mt_shared_document(int, char*[])
{
  void* lStore = StoreManager::getStore();
  Zorba* lZorba = Zorba::getInstance(lStore);
  Checker lChecker;

  Item lDoc;
  {
    XQuery_t lBuild = lZorba->compileQuery(BUILD);
    Iterator_t lIter = lBuild->iterator();
    lIter->open();
    lIter->next(lDoc);
    lIter->close();
  }

  std::vector<std::string> lWant;
  for (const char* lQuery : QUERIES)
    lWant.push_back(query(lZorba, lDoc, lQuery, NULL));

  for (unsigned lThreads : {2u, 4u, 8u})
  {
    run_threads([&](unsigned t)
    {
      if (t >= lThreads)
        return;
      try
      {
        for (unsigned r = 0; r < RUNS; ++r)
        {
          std::vector<Item> lKept;
          for (unsigned q = 0; q < lWant.size(); ++q)
          {
            unsigned const lQuery = (q + t) % lWant.size();
            lChecker.expect(std::to_string(lThreads) + " threads, query " +
                            std::to_string(lQuery), t,
                            query(lZorba, lDoc, QUERIES[lQuery], &lKept),
                            lWant[lQuery]);
          }
          for (Item const& lNode : lKept)
          {
            Item lCopy(lNode);
          }
        }
      }
      catch (ZorbaException const& e)
      {
        lChecker.fail(std::to_string(lThreads) + " threads: " + e.what());
      }
    });
  }

  lDoc = Item();
  lZorba->shutdown();
  StoreManager::shutdownStore(lStore);
  return lChecker.result();
}
/* vim:set et sw=2 ts=2: */
