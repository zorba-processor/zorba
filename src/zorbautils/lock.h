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
#pragma once
#ifndef ZORBA_STORE_LOCK_H
#define ZORBA_STORE_LOCK_H

#include <zorba/config.h>
#include <vector>

#include "zorbamisc/config/platform.h"

#include "zorbautils/runnable.h"
#include "zorbautils/mutex.h"
#include "zorbautils/condition.h"

namespace zorba { 


/*******************************************************************************

********************************************************************************/

class ZORBA_DLL_PUBLIC Lock
{
public:
  enum Mode { NOLOCK, READ, WRITE };

protected:
  class LockRequest
  {
    friend class Lock;

    Lock::Mode    theMode;
    ulong         theCount;
    bool          theUpgrade;
    ThreadId      theThread;

    LockRequest(Mode m, ThreadId t)
      :
      theMode(m),
      theCount(1),
      theUpgrade(false),
      theThread(t)
    {
    }
  };

protected:
  Mutex                     theMutex;
  Condition                 theCondition;

  Mode                      theMode;
  bool                      theHaveUpgradeReq;
  ulong                     theNumWaiters;
  std::vector<LockRequest>  theHolders;

  // The address ThreadSanitizer's annotations name the lock by: theMutex is at
  // the lock's own address.
  char                      theTsanId;

public:
  Lock();
  ~Lock();

  void lock(Mode aMode);
  void rlock();
  void wlock();
  void unlock();

  // Whether the calling thread holds the lock in WRITE mode.
  bool heldForWrite();

#ifndef NDEBUG
  // Debug builds: the lock counts, per thread, the holds of the calling
  // thread (any mode), so that trackedHeldByThisThread() is a thread-local
  // read that adds no synchronization. Only the store's lock tracks them.
  void trackHolders() { theTracksHolders = true; }

  static bool trackedHeldByThisThread() { return tTrackedHolds != 0; }

 private:
  bool theTracksHolders = false;

  static thread_local unsigned tTrackedHolds;
#endif

 private:
  Lock(const Lock &);
  void operator=(const Lock &);
};



/*******************************************************************************

********************************************************************************/
class ZORBA_DLL_PUBLIC AutoLock
{
private:
  Lock & theLock;

public:
  AutoLock(Lock& l, Lock::Mode m) : theLock(l)
  {
    theLock.lock(m);
  }
    
  ~AutoLock()
  {
    theLock.unlock();
  }
};


}

#endif
/* vim:set et sw=2 ts=2: */
