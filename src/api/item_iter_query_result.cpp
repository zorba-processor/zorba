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

#include <cassert>

#include <zorba/item.h>

#include "diagnostics/xquery_diagnostics.h"
#include "zorbautils/lock.h"

#include "system/globalenv.h"

#include "api/item_iter_query_result.h"
#include "api/unmarshaller.h"
#include "api/xqueryimpl.h"
#include "api/zorbaimpl.h"

#include "context/static_context.h"

#include "runtime/api/plan_wrapper.h"
#include "runtime/base/plan_iterator.h"

#include "store/api/item.h"
#include "store/api/store.h"
#include "common/shared_types.h"

namespace zorba {

// After the query was closed, its diagnostic handler is gone: the error goes
// to the caller.
#define RESULT_ITER_CATCH                                           \
catch (ZorbaException const &e)                                     \
{                                                                   \
  releaseStoreLock();                                               \
                                                                    \
  if (theQuery == NULL)                                             \
    throw;                                                          \
  ZorbaImpl::notifyError(theQuery->theDiagnosticHandler, e);        \
}                                                                   \
catch (std::exception const& e)                                     \
{                                                                   \
  releaseStoreLock();                                               \
                                                                    \
  if (theQuery == NULL)                                             \
    throw;                                                          \
  ZorbaImpl::notifyError(theQuery->theDiagnosticHandler, e.what()); \
}                                                                   \
catch (...)                                                         \
{                                                                   \
  releaseStoreLock();                                               \
                                                                    \
  if (theQuery == NULL)                                             \
    throw;                                                          \
  ZorbaImpl::notifyError(theQuery->theDiagnosticHandler);           \
} 



/*******************************************************************************

********************************************************************************/
ResultIteratorImpl::ResultIteratorImpl(
    XQueryImpl* aQuery,
    const PlanWrapper_t& aPlanWrapper)
  :
  theQuery(aQuery),
  thePlan(aPlanWrapper),
  theIsOpen(false),
  theHaveLock(false)
{
}


/*******************************************************************************

********************************************************************************/
ResultIteratorImpl::~ResultIteratorImpl() 
{
  try
  {
    try
    {
      if (theIsOpen && thePlan)
      {
        theQuery->dispose(thePlan);
      }

      releaseStoreLock();

      // An iterator that holds the store lock is destroyed on its own thread.
      SYNC_CODE(assert(!theHaveLock);)

      if (theQuery)
      {
        theQuery->removeResultIterator(this);
        theQuery = NULL;
      }
    }
    RESULT_ITER_CATCH
  }
  catch (...)
  {
    // A destructor cannot propagate; the query's diagnostic handler has seen the error.
  }
}


/*******************************************************************************

********************************************************************************/
void ResultIteratorImpl::open()
{
  try
  {
    if (!thePlan || !theQuery)
      throw ZORBA_EXCEPTION(zerr::ZAPI0042_ITERATOR_CLOSED);

    if (theIsOpen)  
      throw ZORBA_EXCEPTION(zerr::ZAPI0041_ITERATOR_ALREADY_OPEN);

    lockStore();

    thePlan->open();

    theIsOpen = true;

    theQuery->theExecuting = true;
  } 
  RESULT_ITER_CATCH
}


/*******************************************************************************

********************************************************************************/
bool ResultIteratorImpl::next(Item& aItem)
{
  try
  {
    if (!thePlan)
      throw ZORBA_EXCEPTION(zerr::ZAPI0042_ITERATOR_CLOSED);

    if (!theIsOpen)  
      throw ZORBA_EXCEPTION(zerr::ZAPI0040_ITERATOR_NOT_OPEN);

    lockStore();

    store::Item_t lItem;

    if (!thePlan->next(lItem))
      return false;
    
    aItem = &*lItem;
    return true;
  }
  RESULT_ITER_CATCH
  return false;
}


/*******************************************************************************

********************************************************************************/
void ResultIteratorImpl::close()
{
  try
  {
    if (!thePlan || !theQuery)
      throw ZORBA_EXCEPTION(zerr::ZAPI0042_ITERATOR_CLOSED);

    if (!theIsOpen)  
      throw ZORBA_EXCEPTION(zerr::ZAPI0040_ITERATOR_NOT_OPEN);

    theIsOpen = false;

    theQuery->dispose(thePlan);

    releaseStoreLock();
  }
  RESULT_ITER_CATCH
}


/*******************************************************************************
  Unless it holds it already, the iterator takes the store lock for its
  query's execution, until it is closed: on the thread that opens it.
********************************************************************************/
void ResultIteratorImpl::lockStore()
{
  SYNC_CODE(
  if (!theHaveLock)
  {
    GENV_STORE.getGlobalLock().lock(theQuery->executionLockMode());
    theHaveLock = true;
    theLockHolder = Runnable::self();
  })
}


/*******************************************************************************
  Only the thread that holds the store lock can release it: if the query is
  closed on another thread, the iterator keeps it until its own thread calls
  the iterator (which then raises ZAPI0042) or destroys it.
********************************************************************************/
void ResultIteratorImpl::releaseStoreLock()
{
  SYNC_CODE(
  if (theHaveLock && theLockHolder == Runnable::self())
  {
    GENV_STORE.getGlobalLock().unlock();
    theHaveLock = false;
  })
}


/*******************************************************************************
  Called only from the XQueryImpl::close() method
********************************************************************************/
void ResultIteratorImpl::closeInternal()
{
  if (theIsOpen)
  {
    if (thePlan)
    {
      theQuery->dispose(thePlan);
      thePlan = NULL;
    }

    theIsOpen = false;
  }

  releaseStoreLock();

  assert(theQuery);
  theQuery = NULL;
}


} /* namespace zorba */
/* vim:set et sw=2 ts=2: */
