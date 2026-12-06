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

// API items copied and released on some threads while another thread runs
// updates that move their nodes to other trees: replace value of node (the
// old children leave), replace node, delete, rename (no move), and an update
// that fails and is undone. Each copying thread holds the only references to
// the nodes under its element and drops them, at a varying delay, while the
// update that moves them runs: last releases race the moves. The document is
// dropped at the end of each round, so a release that decrements the wrong
// tree frees a tree too early (ASan) or leaks one (LSan), and a count that
// goes wrong shows in the parents checked at the end of the round.

#include <atomic>
#include <barrier>
#include <chrono>
#include <string>
#include <vector>

#include <zorba/store_manager.h>

#include "mt_test.h"

using namespace zorba;
using namespace zorba::mt_test;

namespace {

// ThreadSanitizer runs it about 30 times slower; it looks for races, which
// fewer rounds show as well.
#ifdef __SANITIZE_THREAD__
const unsigned ROUNDS = 40;
#else
const unsigned ROUNDS = 200;
#endif

// The longest delay before a copying thread drops its nodes, in microseconds.
const unsigned MAX_DELAY = 400;

// Elements 1 to THREADS - 1 (one per copying thread) are the ones moved.
const std::string BUILD =
  "document { <a>{ for $i in 1 to 40 return <b n='{$i}'>t{$i}"
  "{ for $j in 1 to 30 return <c m='{$j}'>{$j}<d/></c> }</b> }</a> }";

// What happens to element i.
struct Update
{
  const char* theQuery;   // $b is element i
  bool theFails;
  const char* theParents; // of b, its text, its first c: "p" or "-"
};

const Update UPDATES[] = {
  { "replace value of node $b with 'x'", false, "p--" },
  { "replace node $b with <z/>", false, "-pp" },
  { "delete node $b", false, "-pp" },
  { "rename node $b as 'r'", false, "ppp" },
  { "(delete node $b, insert node attribute n {'dup'} into $b)", true, "ppp" },
};

const unsigned NUM_UPDATES = sizeof(UPDATES) / sizeof(UPDATES[0]);

Update const& updateOf(unsigned aRound, unsigned aThread)
{
  return UPDATES[(aRound + aThread) % NUM_UPDATES];
}

struct Round
{
  Item theDoc;
  std::vector<std::vector<Item>> theKept;     // per thread: b, text, first c
  std::vector<std::vector<Item>> theDropped;  // per thread: the rest under b
  std::atomic<unsigned> theUpdating{0};       // the thread whose element moves
  std::atomic<bool> theDone{false};
};

std::vector<Item> nodes(Zorba* aZorba, Item const& aDoc,
                        std::string const& aPath)
{
  XQuery_t lQuery = aZorba->compileQuery("declare variable $d external; " +
                                         aPath);
  lQuery->getDynamicContext()->setVariable("d", aDoc);
  Iterator_t lIter = lQuery->iterator();
  lIter->open();
  std::vector<Item> lNodes;
  Item lItem;
  while (lIter->next(lItem))
    lNodes.push_back(lItem);
  lIter->close();
  return lNodes;
}

void prepare(Zorba* aZorba, Round& aRound)
{
  XQuery_t lBuild = aZorba->compileQuery(BUILD);
  Iterator_t lIter = lBuild->iterator();
  lIter->open();
  lIter->next(aRound.theDoc);
  lIter->close();

  aRound.theKept.assign(THREADS, std::vector<Item>());
  aRound.theDropped.assign(THREADS, std::vector<Item>());
  for (unsigned t = 1; t < THREADS; ++t)
  {
    std::string const lB = "$d/a/b[" + std::to_string(t) + "]";
    aRound.theKept[t] = nodes(
      aZorba, aRound.theDoc,
      "(" + lB + ", " + lB + "/text(), " + lB + "/c[1])");
    aRound.theDropped[t] = nodes(aZorba, aRound.theDoc,
                                 lB + "/c[position() gt 1]/(., text(), d)");
  }
}

void update(Zorba* aZorba, Round& aRound, unsigned aRoundNo,
            Checker& aChecker)
{
  // The elements are found by @n: a replaced or deleted one leaves.
  for (unsigned t = 1; t < THREADS; ++t)
  {
    Update const& lUpdate = updateOf(aRoundNo, t);
    bool lFailed = false;
    try
    {
      XQuery_t lUpd = aZorba->compileQuery(
        "declare variable $d external; "
        "let $b := $d/a/*[@n = '" + std::to_string(t) + "'] return " +
        lUpdate.theQuery);
      lUpd->getDynamicContext()->setVariable("d", aRound.theDoc);
      aRound.theUpdating = t;
      lUpd->execute();
    }
    catch (ZorbaException const&)
    {
      lFailed = true;
    }
    aChecker.expect("round " + std::to_string(aRoundNo) + ": " +
                    lUpdate.theQuery + " failed", t,
                    lFailed ? "yes" : "no", lUpdate.theFails ? "yes" : "no");
  }
}

void writer(Zorba* aZorba, Round& aRound, std::barrier<>& aBarrier,
            Checker& aChecker)
{
  for (unsigned r = 0; r < ROUNDS; ++r)
  {
    aRound.theDone = false;
    aRound.theUpdating = 0;
    try
    {
      prepare(aZorba, aRound);
    }
    catch (ZorbaException const& e)
    {
      aChecker.fail("round " + std::to_string(r) + ": " + e.what());
    }
    aBarrier.arrive_and_wait();
    update(aZorba, aRound, r, aChecker);
    aRound.theDoc = Item();
    aRound.theDone = true;
    aBarrier.arrive_and_wait();
    aBarrier.arrive_and_wait();
  }
}

void spin(unsigned aMicroseconds)
{
  auto const lEnd = std::chrono::steady_clock::now() +
                    std::chrono::microseconds(aMicroseconds);
  while (std::chrono::steady_clock::now() < lEnd)
    ;
}

void copier(Round& aRound, std::barrier<>& aBarrier, Checker& aChecker,
            unsigned aThread)
{
  for (unsigned r = 0; r < ROUNDS; ++r)
  {
    aBarrier.arrive_and_wait();
    std::vector<Item> const& lKept = aRound.theKept[aThread];
    std::vector<Item>& lDropped = aRound.theDropped[aThread];

    // Copies and releases above 1 until this thread's element is updated,
    // then, after a delay that varies with the round and thread, the last
    // releases of the nodes under it, while the update moves them.
    while (aRound.theUpdating.load() < aThread && !aRound.theDone.load())
    {
      for (Item const& lNode : lKept)
      {
        Item lCopy(lNode);
        Item lOther(lCopy);
      }
    }
    spin((r * 37 + aThread * 101) % MAX_DELAY);
    lDropped.clear();

    while (!aRound.theDone.load())
    {
      for (Item const& lNode : lKept)
      {
        Item lCopy(lNode);
      }
    }
    aBarrier.arrive_and_wait();

    Update const& lUpdate = updateOf(r, aThread);
    std::string lParents;
    for (Item const& lNode : lKept)
      lParents += lNode.getParent().isNull() ? "-" : "p";
    aChecker.expect("round " + std::to_string(r) + ": parents after " +
                    lUpdate.theQuery, aThread, lParents, lUpdate.theParents);

    aRound.theKept[aThread].clear();
    aBarrier.arrive_and_wait();
  }
}

} // namespace


int
mt_node_moves(int, char*[])
{
  void* lStore = StoreManager::getStore();
  Zorba* lZorba = Zorba::getInstance(lStore);
  Checker lChecker;
  Round lRound;
  std::barrier<> lBarrier(THREADS);

  run_threads([&](unsigned t)
  {
    if (t == 0)
      writer(lZorba, lRound, lBarrier, lChecker);
    else
      copier(lRound, lBarrier, lChecker, t);
  });
  lRound.theKept.clear();
  lRound.theDropped.clear();

  lZorba->shutdown();
  StoreManager::shutdownStore(lStore);
  return lChecker.result();
}
/* vim:set et sw=2 ts=2: */
