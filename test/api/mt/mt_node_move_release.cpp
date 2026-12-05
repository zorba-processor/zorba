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

// API items copied and released on some threads while another thread deletes
// their nodes. The delete moves each node to a tree of its own, and the
// document's tree is freed once the update is done; a copy or release that
// read the node's tree before the move must not touch the freed tree.

#include <atomic>
#include <barrier>
#include <string>
#include <vector>

#include <zorba/store_manager.h>

#include "mt_test.h"

using namespace zorba;
using namespace zorba::mt_test;

namespace {

const unsigned ROUNDS = 300;

const std::string BUILD =
  "document { <a>{ for $i in 1 to 100 return <b n='{$i}'/> }</a> }";

const std::string SELECTED =
  "$d/a/b[position() le " + std::to_string(THREADS - 1) + "]";

struct Round
{
  std::vector<Item> theNodes;
  std::atomic<bool> theDeleted{false};
};

// Builds the document and hands its first elements to the other threads.
// The update that deletes them then holds the document's last reference.
XQuery_t prepare(Zorba* aZorba, Round& aRound)
{
  Item lDoc;
  XQuery_t lBuild = aZorba->compileQuery(BUILD);
  Iterator_t lIter = lBuild->iterator();
  lIter->open();
  lIter->next(lDoc);
  lIter->close();

  XQuery_t lSelect =
    aZorba->compileQuery("declare variable $d external; " + SELECTED);
  lSelect->getDynamicContext()->setVariable("d", lDoc);
  lIter = lSelect->iterator();
  lIter->open();
  Item lNode;
  while (lIter->next(lNode))
    aRound.theNodes.push_back(lNode);
  lIter->close();

  XQuery_t lDelete = aZorba->compileQuery(
    "declare variable $d external; delete nodes " + SELECTED);
  lDelete->getDynamicContext()->setVariable("d", lDoc);
  return lDelete;
}

void deleteNodes(Zorba* aZorba, Round& aRound, std::barrier<>& aBarrier,
                 Checker& aChecker)
{
  for (unsigned r = 0; r < ROUNDS; ++r)
  {
    aRound.theNodes.clear();
    aRound.theDeleted = false;
    XQuery_t lDelete;
    try
    {
      lDelete = prepare(aZorba, aRound);
    }
    catch (ZorbaException const& e)
    {
      aChecker.fail("round " + std::to_string(r) + ": " + e.what());
    }

    aBarrier.arrive_and_wait();
    try
    {
      if (lDelete)
        lDelete->execute();
      lDelete = NULL;
    }
    catch (ZorbaException const& e)
    {
      aChecker.fail("round " + std::to_string(r) + ": " + e.what());
    }
    aRound.theDeleted = true;
    aBarrier.arrive_and_wait();
  }
}

void copyAndRelease(Round& aRound, std::barrier<>& aBarrier,
                    Checker& aChecker, unsigned aThread)
{
  for (unsigned r = 0; r < ROUNDS; ++r)
  {
    aBarrier.arrive_and_wait();
    if (aRound.theNodes.size() >= aThread)
    {
      Item const& lNode = aRound.theNodes[aThread - 1];
      while (!aRound.theDeleted.load())
      {
        Item lCopy(lNode);
        Item lOther(lCopy);
      }
      aChecker.expect("round " + std::to_string(r) + ": parent", aThread,
                      lNode.getParent().isNull() ? "none" : "some", "none");
    }
    else
      aChecker.fail("round " + std::to_string(r) + ": too few nodes");
    aBarrier.arrive_and_wait();
  }
}

} // namespace


int
mt_node_move_release(int, char*[])
{
  void* lStore = StoreManager::getStore();
  Zorba* lZorba = Zorba::getInstance(lStore);
  Checker lChecker;
  Round lRound;
  std::barrier<> lBarrier(THREADS);

  run_threads([&](unsigned t)
  {
    if (t == 0)
      deleteNodes(lZorba, lRound, lBarrier, lChecker);
    else
      copyAndRelease(lRound, lBarrier, lChecker, t);
  });
  lRound.theNodes.clear();

  lZorba->shutdown();
  StoreManager::shutdownStore(lStore);
  return lChecker.result();
}
/* vim:set et sw=2 ts=2: */
