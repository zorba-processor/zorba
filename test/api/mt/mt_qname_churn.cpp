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

// Threads look up overlapping ranges of names, more than the QName pool's
// cache holds (QNamePool::MAX_CACHE_SIZE), and hold each range while they run:
// names are revived by one thread while another releases them, cached names are
// evicted while revived, and names outside the cache are deleted when released.

#include <string>

#include <zorba/store_manager.h>

#include "mt_test.h"

using namespace zorba;
using namespace zorba::mt_test;

namespace {

const unsigned ROUNDS = 4;

const unsigned NAMES = 40000;

const unsigned OFFSET = 5000;

} // namespace


int
mt_qname_churn(int, char*[])
{
  void* lStore = StoreManager::getStore();
  Zorba* lZorba = Zorba::getInstance(lStore);
  Checker lChecker;

  run_threads([&](unsigned t)
  {
    // Odd names have a prefix: they hold their normalized name.
    std::string const lQuery =
      "count(distinct-values(for $i in 1 to " + std::to_string(NAMES) +
      " let $k := $i + " + std::to_string(t * OFFSET) +
      " return QName('urn:churn', (if ($k mod 2) then 'p:' else '') || 'n' || $k)))";

    for (unsigned r = 0; r < ROUNDS; ++r)
      lChecker.expect("distinct names", t,
                      run(lZorba, lZorba->createStaticContext(), lQuery),
                      std::to_string(NAMES));
  });

  lZorba->shutdown();
  StoreManager::shutdownStore(lStore);
  return lChecker.result();
}
/* vim:set et sw=2 ts=2: */
