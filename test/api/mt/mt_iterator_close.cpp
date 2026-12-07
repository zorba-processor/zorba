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

// Lock order of the store lock and a query's mutex. An open result iterator
// holds the store lock until it is closed, and closing its query takes the
// query's mutex; a call on the query from another thread must therefore take
// the store lock before the query's mutex, otherwise:
//
//   writer:        the iterator of a sequential query holds the store lock
//                  (WRITE); the other thread holds the query's mutex and waits
//                  for the store lock; the iterator's thread closes the query
//                  and waits for the mutex.
//   reader-writer: the iterator holds READ; an updating query waits for WRITE;
//                  the other thread holds the query's mutex and waits behind
//                  the writer (writer preference); the iterator's thread
//                  closes the query and waits for the mutex.
//
// Closing the query on another thread does not release the iterator's store
// lock: its own thread releases it when it next calls the iterator.
//
// The iterator's thread waits a moment before it closes the query so that the
// other threads are blocked on their locks by then. A scenario that does not
// finish within the time limit is a deadlock: the test reports it and exits
// with failure.

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <functional>
#include <future>
#include <string>

#include <zorba/diagnostic_handler.h>
#include <zorba/store_manager.h>

#include "mt_test.h"

using namespace zorba;
using namespace zorba::mt_test;

namespace {

const auto TIME_LIMIT = std::chrono::seconds(60);

// How long the iterator's thread waits before it closes the query: the other
// threads have reached their locks by then.
const auto SETTLE = std::chrono::milliseconds(500);

const char PROLOG[] =
  "import module namespace ddl =\n"
  "  'http://zorba.io/modules/store/dynamic/collections/ddl';\n"
  "import module namespace dml =\n"
  "  'http://zorba.io/modules/store/dynamic/collections/dml';\n";

// A one-shot signal from the iterator's thread to the threads it waits for.
class Signal
{
  std::mutex theMutex;
  std::condition_variable theCondition;
  bool theRaised = false;

public:
  void raise()
  {
    std::lock_guard<std::mutex> lGuard(theMutex);
    theRaised = true;
    theCondition.notify_all();
  }

  void wait()
  {
    std::unique_lock<std::mutex> lGuard(theMutex);
    theCondition.wait(lGuard, [this]() { return theRaised; });
  }
};

// The error a call raised, as its local name; "none" if it raised none.
std::string error_of(std::function<void()> const& aCall)
{
  try
  {
    aCall();
  }
  catch (ZorbaException const& e)
  {
    return e.diagnostic().qname().localname();
  }
  return "none";
}

// Runs the bodies on their own threads; exits the process if they do not all
// finish within TIME_LIMIT (deadlocked threads cannot be joined).
template <class... Bodies>
void run_scenario(std::string const& aName, Bodies... aBodies)
{
  std::vector<std::future<void>> lDone;
  std::vector<std::thread> lThreads;
  auto lStart = [&](auto aBody)
  {
    std::packaged_task<void()> lTask(aBody);
    lDone.push_back(lTask.get_future());
    lThreads.emplace_back(std::move(lTask));
  };
  (lStart(aBodies), ...);

  auto const lDeadline = std::chrono::steady_clock::now() + TIME_LIMIT;
  for (std::future<void>& lFuture : lDone)
  {
    if (lFuture.wait_until(lDeadline) != std::future_status::ready)
    {
      std::cerr << "scenario " << aName << ": deadlock, the threads did not "
                << "finish within " << TIME_LIMIT.count() << " s" << std::endl;
      std::_Exit(1);
    }
  }
  for (std::thread& lThread : lThreads)
    lThread.join();
  for (std::future<void>& lFuture : lDone)
    lFuture.get();
}

// Opens the iterator of aQuery, reads its first item, raises the signal, waits
// SETTLE and closes the query with the iterator still open.
void iterate_then_close(XQuery_t const& aQuery, Signal& aSignal,
                        Checker& aChecker, std::string const& aScenario)
{
  Iterator_t lIter = aQuery->iterator();
  lIter->open();
  Item lItem;
  aChecker.expect(aScenario + ": first item", 0,
                  lIter->next(lItem) ? lItem.getStringValue().str() : "",
                  "1");
  aSignal.raise();
  std::this_thread::sleep_for(SETTLE);
  aQuery->close();
}

} // namespace


int
mt_iterator_close(int, char*[])
{
  void* lStore = StoreManager::getStore();
  Zorba* lZorba = Zorba::getInstance(lStore);
  Checker lChecker;

  try
  {
    StaticContext_t lShared = lZorba->createStaticContext();
    Zorba_CompilerHints_t lHints;
    lShared->loadProlog(PROLOG, lHints);
    lZorba->compileQuery("ddl:create(xs:QName('local:log'))", lShared)
      ->execute();

    // The other thread clones the query: the clone takes the store lock in
    // READ for the query's functions. The query is closed by then, or is
    // closed while it waits, and reports ZAPI0006 to its diagnostic handler,
    // which the test owns so that it outlives close().
    DiagnosticHandler lHandler;
    {
      Signal lSignal;
      XQuery_t lQuery = lZorba->compileQuery(
        "dml:apply-insert-last(xs:QName('local:log'), <entry/>); (1, 2)",
        lShared, &lHandler);
      std::string lCloneError;
      run_scenario("writer",
                   [&]()
                   {
                     iterate_then_close(lQuery, lSignal, lChecker, "writer");
                   },
                   [&]()
                   {
                     lSignal.wait();
                     lCloneError = error_of([&]() { lQuery->clone(); });
                   });
      lChecker.expect("writer: clone", 0, lCloneError, "ZAPI0006");
    }

    {
      Signal lSignal;
      XQuery_t lQuery = lZorba->compileQuery("1 to 3", &lHandler);
      XQuery_t lInsert = lZorba->compileQuery(
        "dml:insert-last(xs:QName('local:log'), <entry/>)", lShared);
      std::string lCloneError;
      run_scenario("reader-writer",
                   [&]()
                   {
                     iterate_then_close(lQuery, lSignal, lChecker,
                                        "reader-writer");
                   },
                   [&]()
                   {
                     lSignal.wait();
                     lInsert->execute();
                   },
                   [&]()
                   {
                     lSignal.wait();
                     // The insert is waiting for WRITE by then.
                     std::this_thread::sleep_for(SETTLE / 2);
                     lCloneError = error_of([&]() { lQuery->clone(); });
                   });
      lChecker.expect("reader-writer: clone", 0, lCloneError, "ZAPI0006");
      lChecker.expect("reader-writer: inserted", 0,
                      run(lZorba, lShared,
                          "count(dml:collection(xs:QName('local:log')))"),
                      "2");
    }

    // The query is closed on another thread than its open iterator's: the
    // iterator's thread keeps the store lock until it calls the iterator,
    // which raises ZAPI0042; then the lock is free for a writer.
    {
      Signal lOpened;
      Signal lClosed;
      XQuery_t lQuery = lZorba->compileQuery("1 to 3", &lHandler);
      XQuery_t lInsert = lZorba->compileQuery(
        "dml:insert-last(xs:QName('local:log'), <entry/>)", lShared);
      std::string lNextError;
      run_scenario("close on another thread",
                   [&]()
                   {
                     Iterator_t lIter = lQuery->iterator();
                     lIter->open();
                     Item lItem;
                     lIter->next(lItem);
                     lOpened.raise();
                     lClosed.wait();
                     lNextError = error_of([&]() { lIter->next(lItem); });
                   },
                   [&]()
                   {
                     lOpened.wait();
                     lQuery->close();
                     lClosed.raise();
                   });
      lChecker.expect("close on another thread: next", 0, lNextError,
                      "ZAPI0042");
      run_scenario("close on another thread, then a writer",
                   [&]() { lInsert->execute(); });
      lChecker.expect("close on another thread: inserted", 0,
                      run(lZorba, lShared,
                          "count(dml:collection(xs:QName('local:log')))"),
                      "3");
    }
  }
  catch (ZorbaException const& e)
  {
    lChecker.fail(std::string("error: ") + e.what());
  }

  lZorba->shutdown();
  StoreManager::shutdownStore(lStore);
  return lChecker.result();
}
/* vim:set et sw=2 ts=2: */
