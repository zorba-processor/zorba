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

#include <iostream>
#include <fstream>
#include <sstream>

#include <zorba/zorba.h>
#include <zorba/store_manager.h>
#include <zorba/uri_resolvers.h>
#include <zorba/xquery_exception.h>
#include <zorba/diagnostic_list.h>


using namespace zorba;

bool
context_test_1(Zorba* aZorba)
{
  XQuery_t lQuery = aZorba->compileQuery(".");

  ItemFactory* lFactory = aZorba->getItemFactory();
  Item lItem = lFactory->createInteger(4);

  DynamicContext* lDCtx = lQuery->getDynamicContext();
  bool result;

  try 
  {
    result = lDCtx->setContextPosition(lItem);
    Item rItem;
    result = lDCtx->getContextPosition(rItem);
    if (rItem.getStringValue()!="4") 
      result = false;
  }
  catch (ZorbaException &e)
  {
    std::cerr << e << std::endl;
    return false;
  }

  return result;
}


bool
context_test_2(Zorba* aZorba)
{
  XQuery_t lQuery = aZorba->compileQuery(".");

  ItemFactory* lFactory = aZorba->getItemFactory();
  Item lItem = lFactory->createInteger(4);

  DynamicContext* lDCtx = lQuery->getDynamicContext();
  bool result;

  try
  {
    result = lDCtx->setContextSize(lItem);
    Item rItem;
    result = lDCtx->getContextSize(rItem);
    if (rItem.getStringValue()!="4") 
      result = false;
  }
  catch (ZorbaException &e)
  {
    std::cerr << e << std::endl;
    return false;
  }

  return result;
}


bool
context_test_3(Zorba* aZorba)
{
  XQuery_t lQuery = aZorba->compileQuery("declare variable $x := 2; $x + position()");

  ItemFactory* lFactory = aZorba->getItemFactory();

  Item lItem = lFactory->createInteger(4);

  DynamicContext* lDCtx = lQuery->getDynamicContext();

  try 
  {
    (void)lDCtx->setContextPosition(lItem);

    std::ostringstream stream;
    stream << lQuery;

    std::string result = stream.str();

    if (result != "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n6")
    {
      std::cout << result << std::endl;
      return false;
    }
  }
  catch (ZorbaException &e)
  {
    std::cerr << e << std::endl;
    return false;
  }

  return true;
}


bool
context_test_4(Zorba* aZorba)
{
  XQuery_t lQuery = aZorba->compileQuery(".");

  ItemFactory* lFactory = aZorba->getItemFactory();
  Item lItem = lFactory->createString("4");

  DynamicContext* lDCtx = lQuery->getDynamicContext();
  bool result;

  try
  {
    result = lDCtx->setContextSize(lItem);
  }
  catch (ZorbaException& e)
  {
    std::cerr << e << std::endl;

    if (e.diagnostic() == zerr::ZAPI0024_NON_INTEGER_CONTEXT_SIZE_VALUE)
    {
      return true;
    }

    return false;
  }

  return result;
}


// A global variable read only by the domain of the first for clause: getVariable
// returns it after execution unless the query was compiled for serialization only.
bool
context_test_5(Zorba* aZorba, bool aForSerializationOnly)
{
  Zorba_CompilerHints lHints;
  lHints.for_serialization_only = aForSerializationOnly;

  XQuery_t lQuery = aZorba->createQuery();
  std::istringstream lSource(
    "declare variable $g := (1 to 5) ! (. * 2);\n"
    "for $x in $g where $x gt 4 return $x");
  lQuery->compile(lSource, lHints);

  std::ostringstream lResult;
  lQuery->execute(lResult);

  if (lResult.str().find("6 8 10") == std::string::npos)
  {
    std::cerr << "unexpected result: " << lResult.str() << std::endl;
    return false;
  }

  DynamicContext* lDCtx = lQuery->getDynamicContext();
  Item lItem;
  Iterator_t lIterator;

  try
  {
    bool lFound = lDCtx->getVariable("", "g", lItem, lIterator);

    if (aForSerializationOnly)
    {
      std::cerr << "getVariable returned a streamed global" << std::endl;
      return false;
    }

    if (!lFound || lIterator == NULL)
      return false;

    int lCount = 0;
    lIterator->open();
    while (lIterator->next(lItem))
      ++lCount;
    lIterator->close();
    return lCount == 5;
  }
  catch (ZorbaException& e)
  {
    if (aForSerializationOnly && e.diagnostic() == err::XQDY0054)
      return true;

    std::cerr << e << std::endl;
    return false;
  }
}


int
test_dynamic_context(int argc, char* argv[])
{
  void* lStore = zorba::StoreManager::getStore();

  Zorba* lZorba = Zorba::getInstance(lStore);
  bool res = false;

  std::cout << "executing Context Position test 1" << std::endl;
  res = context_test_1(lZorba);
  if (!res) return 1;
  std::cout << "Passed" << std::endl;

  std::cout << "executing Context Size test 2" << std::endl;
  res = context_test_2(lZorba);
  if (!res) return 1;
  std::cout << "Passed" << std::endl;

  std::cout << "executing Context Size test 3" << std::endl;
  res = context_test_3(lZorba);
  if (!res) return 1;
  std::cout << "Passed" << std::endl;

  std::cout << "executing Context Size test 4" << std::endl;
  res = context_test_4(lZorba);
  if (!res) return 1;
  std::cout << "Passed" << std::endl;

  std::cout << "executing getVariable after execution test 5" << std::endl;
  res = context_test_5(lZorba, false);
  if (!res) return 1;
  std::cout << "Passed" << std::endl;

  std::cout << "executing getVariable after execution test 6" << std::endl;
  res = context_test_5(lZorba, true);
  if (!res) return 1;
  std::cout << "Passed" << std::endl;

  lZorba->shutdown();
  zorba::StoreManager::shutdownStore(lStore);
  return 0;
}
