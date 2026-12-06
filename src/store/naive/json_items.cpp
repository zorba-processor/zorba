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

#include "json_items.h"
#include "simple_item_factory.h"
#include "simple_store.h"
#include "item_iterator.h"

#include "store/api/copymode.h"

#include "diagnostics/assert.h"
#include "diagnostics/util_macros.h"
#include "util/mem_sizeof.h"

namespace zorba
{

namespace simplestore
{

namespace json
{

/******************************************************************************

*******************************************************************************/
store::Item* JSONNull::getType() const
{
  return GET_STORE().JS_NULL_QNAME;
}


/******************************************************************************

*******************************************************************************/
bool JSONNull::equals(
    const store::Item* other,
    long /* timezone */,
    const XQPCollator* /* collation */) const
{
  return other->getTypeCode() == store::JS_NULL;
}


/******************************************************************************

*******************************************************************************/
uint32_t JSONNull::hash(long /* tmz */, const XQPCollator* /* collation */) const
{
  const void* tmp = this; // there is only one instance in the store
  return hashfun::h32(&tmp, sizeof(void*), FNV_32_INIT);
}


/******************************************************************************

*******************************************************************************/
void JSONNull::getTypedValue(store::Item_t& val, store::Iterator_t& iter) const
{
  iter = NULL;
  val = this;
}


/////////////////////////////////////////////////////////////////////////////////
//                                                                             //
//  JSON Item                                                                  //
//                                                                             //
/////////////////////////////////////////////////////////////////////////////////

/******************************************************************************

*******************************************************************************/
JSONItem::~JSONItem()
{
  delete theCollectionInfo;
}


/******************************************************************************

*******************************************************************************/
void JSONItem::free()
{
  destroy();
}


/******************************************************************************

*******************************************************************************/
void JSONItem::destroy()
{
  // Deleting an item releases its members, which may be the last reference to
  // them. Nested calls leave the members to the outermost call, so that the
  // stack it takes does not depend on how deep the value is. This runs in
  // destructors, also while an exception unwinds the stack when memory has run
  // out, so it must not allocate: the items waiting form a list, linked through
  // their reference counts, which are 0 and which nothing reads any more.
  static_assert(sizeof(long) >= sizeof(JSONItem*));
  static thread_local bool tActive = false;
  static thread_local JSONItem* tPending = nullptr;

  // Before the count becomes a list link: getNodeByReference() reads the
  // count of an item it finds registered.
  GET_STORE().unregisterReferenceToUnusedNode(this);

  if (tActive)
  {
    theRefCount.setDeadLink(reinterpret_cast<long>(tPending));
    tPending = this;
    return;
  }

  tActive = true;
  JSONItem* lItem = this;
  for (;;)
  {
    delete lItem;
    if (tPending == nullptr)
      break;
    lItem = tPending;
    tPending = reinterpret_cast<JSONItem*>(lItem->theRefCount.deadLink());
    lItem->theRefCount.reset();
  }
  tActive = false;
}


/*******************************************************************************

********************************************************************************/
void JSONItem::TreeWalk::reach(store::Item* aMember)
{
  if (aMember->isJSONItem())
  {
    JSONItem* const lItem = static_cast<JSONItem*>(aMember);
    if (lItem->theCollectionInfo != theOld)
      return;

    lItem->theCollectionInfo = reinterpret_cast<CollectionTreeInfoWithTreeId*>(
      theTop != NULL ? theTop : lItem);
    theTop = lItem;
  }
  else if (aMember->isStructuredItem())
  {
    static_cast<StructuredItem*>(aMember)->setCollectionTreeInfo(theNew);
  }
}


/*******************************************************************************

********************************************************************************/
JSONItem* JSONItem::TreeWalk::visitNext()
{
  JSONItem* const lItem = theTop;
  if (lItem == NULL)
    return NULL;

  JSONItem* const lNext = reinterpret_cast<JSONItem*>(lItem->theCollectionInfo);
  theTop = (lNext == lItem ? NULL : lNext);
  lItem->theCollectionInfo = theNew;
  return lItem;
}


/*******************************************************************************
  An item's members can be nested deeper than the limit (see
  runtime/json/nesting.h), the destructor of a value in a collection calls
  this, and so does the undo of an update, so this neither recurses nor
  allocates. The items of the tree share the item's current info.
********************************************************************************/
void JSONItem::setCollectionTreeInfo(CollectionTreeInfo* collectionInfo)
{
  CollectionTreeInfoWithTreeId* const lInfo =
    static_cast<CollectionTreeInfoWithTreeId*>(collectionInfo);
  if (lInfo == theCollectionInfo)
    return;

  TreeWalk lWalk(theCollectionInfo, lInfo);
  lWalk.reach(this);
  while (JSONItem* const lItem = lWalk.visitNext())
    lItem->reachMembers(lWalk);
}


/*******************************************************************************
  After this item and aOther swapped their members: the members of each, which
  still have the collection info of the other, get the info of the item, by a
  walk from the other's.
********************************************************************************/
void JSONItem::giveCollectionInfoToSwappedMembers(JSONItem* aOther)
{
  CollectionTreeInfoWithTreeId* const lInfo = theCollectionInfo;
  CollectionTreeInfoWithTreeId* const lOtherInfo = aOther->theCollectionInfo;
  theCollectionInfo = lOtherInfo;
  aOther->theCollectionInfo = lInfo;
  setCollectionTreeInfo(lInfo);
  aOther->setCollectionTreeInfo(lOtherInfo);
}


/*******************************************************************************

********************************************************************************/
long JSONItem::getCollectionTreeRefCount() const
{
  return getRefCount();
}

/*******************************************************************************

********************************************************************************/
void JSONItem::attachToCollection(
    Collection* aCollection,
    const TreeId& aTreeId,
    csize aPosition)
{
  ASSERT_INVARIANT();

  assert(aCollection);

  // Only the info can fail: the walk of setCollectionTreeInfo() cannot.
  assert(theCollectionInfo == NULL);
  std::unique_ptr<CollectionTreeInfoWithTreeId> collectionInfo =
    std::make_unique<CollectionTreeInfoWithTreeId>();
  collectionInfo->setCollection(aCollection);
  collectionInfo->setTreeId(aTreeId);
  collectionInfo->setPosition(aPosition);
  collectionInfo->setRoot(this);
  setCollectionTreeInfo(collectionInfo.release());
  
  ASSERT_INVARIANT();
}

/*******************************************************************************

********************************************************************************/
void JSONItem::detachFromCollection()
{
  detachKeepingInfo();
}


/*******************************************************************************

********************************************************************************/
std::unique_ptr<CollectionTreeInfo> JSONItem::detachKeepingInfo()
{
  ASSERT_INVARIANT();

  CollectionTreeInfoWithTreeId* collectionInfo = theCollectionInfo;
  assert(collectionInfo);
  setCollectionTreeInfo(NULL);

  ASSERT_INVARIANT();
  return std::unique_ptr<CollectionTreeInfo>(collectionInfo);
}


/*******************************************************************************

********************************************************************************/
void JSONItem::reattachToCollection(std::unique_ptr<CollectionTreeInfo> info)
{
  ASSERT_INVARIANT();

  assert(!theCollectionInfo);
  assert(info->getRoot() == this);
  setCollectionTreeInfo(info.release());

  ASSERT_INVARIANT();
}

#ifndef NDEBUG
/******************************************************************************

*******************************************************************************/
void JSONItem::assertInvariant() const
{
  if (theCollectionInfo != NULL)
  {
    assert(theCollectionInfo->getCollection() != NULL);
    assert(theCollectionInfo->getRoot() != NULL);
    assert(isThisTreeOfAllDescendants(theCollectionInfo));
    assert(theCollectionInfo->getRoot()->isInSubtree(this));
  }
}
#endif


/////////////////////////////////////////////////////////////////////////////////
//                                                                             //
//  Object                                                                     //
//                                                                             //
/////////////////////////////////////////////////////////////////////////////////


/******************************************************************************

*******************************************************************************/
store::Item* JSONObject::getType() const
{
  return GET_STORE().JS_OBJECT_QNAME;
}


/******************************************************************************
  The string of key item KEY: a reference to the item's own string when it is
  an xs:string, otherwise BUF filled with the key's string value.
*******************************************************************************/
static inline zstring const& keyString(store::Item const *key, zstring &buf)
{
  if (key->isAtomic() && key->getTypeCode() == store::XS_STRING)
    return key->getString();
  key->getStringValue2(buf);
  return buf;
}


/******************************************************************************
  Returns the position in thePairs of the key whose string is aNameStr (the
  string of aName), or thePairs.size() if there is none.
*******************************************************************************/
SimpleJSONObject::size_type SimpleJSONObject::findKey(
    store::Item const *aName,
    zstring const &aNameStr) const
{
  if (theKeys)
  {
    Keys::const_iterator ite = theKeys->find(aNameStr);
    return ite == theKeys->end() ? thePairs.size() : ite->second;
  }

  size_type const n = thePairs.size();
  zstring buf;
  for (size_type i = 0; i < n; ++i)
  {
    store::Item const *const key = thePairs[i].first;
    // Objects of one parse share key items: the same item is the same key.
    if (key == aName || keyString(key, buf) == aNameStr)
      return i;
  }
  return n;
}


/******************************************************************************
  Builds theKeys from thePairs.
*******************************************************************************/
void SimpleJSONObject::buildKeyIndex()
{
  std::unique_ptr<Keys> keys(new Keys(thePairs.size() * 2));
  zstring buf;
  for (size_type i = 0; i < thePairs.size(); ++i)
    keys->insert(std::make_pair(keyString(thePairs[i].first, buf), i));
  theKeys = std::move(keys);
}


/******************************************************************************

*******************************************************************************/
SimpleJSONObject::~SimpleJSONObject()
{
  ASSERT_INVARIANT();
  for (Pairs::iterator lIter = thePairs.begin();
       lIter != thePairs.end();
       ++lIter)
  {
    store::Item* lName = lIter->first;
    store::Item* lChild = lIter->second;
    if (getCollection() != NULL && lChild->isStructuredItem())
    {
      assert(dynamic_cast<StructuredItem*>(lChild));
      StructuredItem* lStructuredItem = static_cast<StructuredItem*>(lChild);
      lStructuredItem->setCollectionTreeInfo(NULL);
    }
    lName->removeReference();
    lChild->removeReference();
  }
  theKeys.reset();
  thePairs.clear();
  ASSERT_INVARIANT();
}


/******************************************************************************

*******************************************************************************/

size_t SimpleJSONObject::alloc_size() const
{
  // Goes down into the members.
  json_nesting::check_stack();
  return  ztd::alloc_sizeof( theKeys )
        + ztd::alloc_sizeof( thePairs );
}

size_t SimpleJSONObject::dynamic_size() const
{
  return sizeof( *this );
}

/******************************************************************************

*******************************************************************************/
store::Item* SimpleJSONObject::copy(
    store::Item* parent,
    const store::CopyMode& copymode) const
{
  ASSERT_INVARIANT();
  SimpleJSONObject* lNewObject = const_cast<SimpleJSONObject*>(this);
 
 if (copymode.theDoCopy)
  {
    json_nesting::check_stack();

    lNewObject = new SimpleJSONObject();

    try
    {
      for (Pairs::const_iterator lIter = thePairs.begin();
           lIter != thePairs.end();
           ++lIter)
      {
        store::Item_t lKey = lIter->first;
        store::Item_t lValue = lIter->second;

        if (lValue->isStructuredItem())
        {
          store::Item_t lCopiedValue = lValue->copy(NULL, copymode);
          lNewObject->add(lKey, lCopiedValue, false);
        }
        else
        {
          lNewObject->add(lKey, lValue, false);
        }
      }
    }
    catch (...)
    {
      delete lNewObject;
      throw;
    }
  }

  if (parent)
  {
    assert(parent->isArray());
    assert(dynamic_cast<JSONArray*>(parent));
    JSONArray* a = static_cast<JSONArray*>(parent);

    a->push_back(lNewObject);
  }
  
  return lNewObject;
}


/******************************************************************************

*******************************************************************************/
bool SimpleJSONObject::add(
    const store::Item_t& aName,
    const store::Item_t& aValue,
    bool accumulate)
{
  ContentReader::contentWillChange(&thePairs);
  ASSERT_INVARIANT();
  zstring lBuf;
  zstring const &lName = keyString(aName.getp(), lBuf);

  size_type const lFound = findKey(aName.getp(), lName);

  if (lFound == thePairs.size())
  {
    appendPair(aName.getp(), lName, aValue.getp());

    aName->addReference();
    aValue->addReference();

    ASSERT_INVARIANT();
    return true;
  }
  else if (accumulate)
  {
    size_type lPosition = lFound;

    assert(thePairs[lPosition].first->getStringValue() == lName);

    store::Item* lValue = thePairs[lPosition].second;

    if (lValue->isArray())
    {
      static_cast<SimpleJSONArray*>(lValue)->push_back(aValue);
      addHeightOf(lValue);
    }
    else
    {
      SimpleJSONArray_t array = new SimpleJSONArray();
      array->push_back(lValue);
      array->push_back(aValue);

      addHeightOf(array.getp());

      if (getCollection() != NULL)
      {
        array->setCollectionTreeInfo(theCollectionInfo);
      }

      lValue->removeReference();
      array->addReference();
      thePairs[lPosition].second = array;
    }
    ASSERT_INVARIANT();
    return true;
  }

  ASSERT_INVARIANT();
  return false;
}


/******************************************************************************

*******************************************************************************/
bool SimpleJSONObject::addTakingOver(store::Item_t& aName, store::Item_t& aValue)
{
  ContentReader::contentWillChange(&thePairs);
  ASSERT_INVARIANT();
  zstring lBuf;
  zstring const &lName = keyString(aName.getp(), lBuf);

  if (findKey(aName.getp(), lName) != thePairs.size())
    return false;

  appendPair(aName.getp(), lName, aValue.getp());

  aName.release();
  aValue.release();

  ASSERT_INVARIANT();
  return true;
}


/******************************************************************************
  Stores a pair whose key is not in the object, without counting references.
*******************************************************************************/
void SimpleJSONObject::appendPair(
    store::Item* aName,
    zstring const &aNameStr,
    store::Item* aValue)
{
  addHeightOf(aValue);

  // The index of names records only stored pairs, and the value gets the
  // collection info once stored: a failure leaves the object as it was.
  thePairs.push_back(std::make_pair(aName, aValue));
  try
  {
    if (theKeys)
      theKeys->insert( std::make_pair( aNameStr, thePairs.size() - 1 ) );
    else if (thePairs.size() > KEY_INDEX_THRESHOLD)
      buildKeyIndex();
  }
  catch (...)
  {
    thePairs.pop_back();
    throw;
  }

  if (getCollection() != NULL && (aValue->isStructuredItem()))
  {
    assert( dynamic_cast<StructuredItem*>(aValue) );
    StructuredItem* lStructuredItem = static_cast<StructuredItem*>(aValue);
    lStructuredItem->setCollectionTreeInfo(theCollectionInfo);
  }
}


/******************************************************************************

*******************************************************************************/
store::Item_t SimpleJSONObject::remove(const store::Item_t& aName)
{
  ContentReader::contentWillChange(&thePairs);
  ASSERT_INVARIANT();

  zstring lBuf;
  zstring const &lName = keyString(aName.getp(), lBuf);

  size_type const lPosition = findKey(aName.getp(), lName);
  if (lPosition == thePairs.size())
  {
    ASSERT_INVARIANT();
    return NULL;
  }

  store::Item *const lKey = thePairs[lPosition].first;
  store::Item_t lValue( thePairs[lPosition].second );

  if (getCollection() != NULL && (lValue->isStructuredItem()))
  {
    assert(dynamic_cast<StructuredItem*>(lValue.getp()));
    StructuredItem* lStructuredItem = static_cast<StructuredItem*>(lValue.getp());
    lStructuredItem->setCollectionTreeInfo(NULL);
  }

  thePairs.erase(thePairs.begin() + lPosition);

  if (theKeys && thePairs.size() <= KEY_INDEX_THRESHOLD)
  {
    theKeys.reset();
  }
  else if (theKeys)
  {
    theKeys->erase(lName);
  }

  lKey->removeReference();
  lValue->removeReference();

  if (theKeys && lPosition < thePairs.size())
  {
    Keys::iterator lKeysIte = theKeys->begin();
    Keys::iterator lKeysEnd = theKeys->end();
    for (; lKeysIte != lKeysEnd; ++lKeysIte)
    {
      size_type lPos = lKeysIte->second;
      if (lPos > lPosition)
      {
        lKeysIte->second = lPos - 1;
      }
    }
  }

  if (isDeepest(lValue.getp()))
    recomputeHeight();

  ASSERT_INVARIANT();
  return lValue;
}


/******************************************************************************

*******************************************************************************/
store::Item_t SimpleJSONObject::setValue(
    const store::Item_t& aName,
    const store::Item_t& aValue)
{
  ContentReader::contentWillChange(&thePairs);
  ASSERT_INVARIANT();
  zstring lBuf;
  zstring const &lName = keyString(aName.getp(), lBuf);

  size_type const lPosition = findKey(aName.getp(), lName);
  if (lPosition == thePairs.size())
  {
    ASSERT_INVARIANT();
    return 0;
  }

  assert(thePairs[lPosition].first->getStringValue() == lName);

  store::Item_t lOldValue = thePairs[lPosition].second;

  addHeightOf(aValue.getp());

  if (getCollection() != NULL)
  {
    if (lOldValue->isStructuredItem())
    {
      assert(dynamic_cast<StructuredItem*>(lOldValue.getp()));
      StructuredItem* lStructuredItem =
          static_cast<StructuredItem*>(lOldValue.getp());
      lStructuredItem->setCollectionTreeInfo(NULL);
    }

    if (aValue->isStructuredItem())
    {
      assert(dynamic_cast<StructuredItem*>(aValue.getp()));
      StructuredItem* lStructuredItem =
          static_cast<StructuredItem*>(aValue.getp());
      lStructuredItem->setCollectionTreeInfo(theCollectionInfo);
    }
  }

  lOldValue->removeReference();
  aValue->addReference();
  thePairs[lPosition].second = aValue.getp();

  if (isDeepest(lOldValue.getp()))
    recomputeHeight();

  ASSERT_INVARIANT();
  return lOldValue;
}


/******************************************************************************

*******************************************************************************/
bool SimpleJSONObject::rename(
    const store::Item_t& aName,
    const store::Item_t& aNewName)
{
  ContentReader::contentWillChange(&thePairs);
  ASSERT_INVARIANT();
  zstring lBuf, lNewBuf;
  zstring const &lName = keyString(aName.getp(), lBuf);
  zstring const &lNewName = keyString(aNewName.getp(), lNewBuf);

  if (findKey(aNewName.getp(), lNewName) != thePairs.size())
  {
    ASSERT_INVARIANT();
    return false;
  }

  size_type const lPosition = findKey(aName.getp(), lName);

  if (lPosition == thePairs.size())
  {
    ASSERT_INVARIANT();
    return false;
  }

  assert(thePairs[lPosition].first->getStringValue() == lName);

  if (theKeys)
  {
    theKeys->erase(lName);
    theKeys->insert(std::make_pair(lNewName, lPosition));
  }

  store::Item *const lOldKey = thePairs[lPosition].first;
  aNewName->addReference();
  thePairs[lPosition].first = aNewName.getp();
  lOldKey->removeReference();

  ASSERT_INVARIANT();
  return true;
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::swap(store::Item* anotherItem)
{
  ContentReader::contentWillChange(&thePairs);
  SimpleJSONObject* lOther = dynamic_cast<SimpleJSONObject*>(anotherItem);
  assert(lOther);
  ContentReader::contentWillChange(&lOther->thePairs);
  std::swap(theKeys, lOther->theKeys);
  std::swap(thePairs, lOther->thePairs);
  std::swap(theHeight, lOther->theHeight);
  giveCollectionInfoToSwappedMembers(lOther);
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::reachMembers(TreeWalk& aWalk)
{
  for (Pairs::iterator ite = thePairs.begin();
       ite != thePairs.end();
       ++ite)
  {
    store::Item* value = ite->second;

    aWalk.reach(value);
  }
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::recomputeHeight()
{
  theHeight = 1;
  for (Pairs::const_iterator ite = thePairs.begin();
       ite != thePairs.end();
       ++ite)
  {
    addHeightOf(ite->second);
  }
}


/******************************************************************************

*******************************************************************************/
zstring SimpleJSONObject::getStringValue() const
{
  ASSERT_INVARIANT();
  throw ZORBA_EXCEPTION(jerr::JNTY0024, ERROR_PARAMS("object"));
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::getStringValue2(zstring& val) const
{
  val = getStringValue();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::appendStringValue(zstring& buf) const
{
  buf = getStringValue();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::getTypedValue(store::Item_t& val, store::Iterator_t& iter) const
{
  ASSERT_INVARIANT();
  throw ZORBA_EXCEPTION(jerr::JNTY0004, ERROR_PARAMS("object"));
}


/******************************************************************************

*******************************************************************************/
store::Item_t SimpleJSONObject::getObjectValue(const store::Item_t& aKey) const
{
  ASSERT_INVARIANT();
  zstring lBuf;
  zstring const &lName = keyString(aKey.getp(), lBuf);

  size_type const lPosition = findKey(aKey.getp(), lName);

  if (lPosition == thePairs.size())
  {
    return NULL;
  }

  assert(thePairs[lPosition].first->getStringValue() == lName);

  return thePairs[lPosition].second;
}


/******************************************************************************

*******************************************************************************/
store::Iterator_t SimpleJSONObject::getObjectKeys() const
{
  ASSERT_INVARIANT();
  return new KeyIterator(const_cast<SimpleJSONObject*>(this));
}


/******************************************************************************

*******************************************************************************/
xs_integer SimpleJSONObject::getNumObjectPairs() const
{
  return xs_integer(thePairs.size());
}


#ifndef NDEBUG

/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::assertInvariant() const
{
  JSONItem::assertInvariant();

  for (size_type i = 0; i < thePairs.size(); ++i)
  {
    assert(thePairs[i].first != NULL);
    assert(thePairs[i].first->isAtomic());
    assert(thePairs[i].second != NULL);
  }

  if (!theKeys)
  {
    assert(thePairs.size() <= KEY_INDEX_THRESHOLD);
    return;
  }

  assert(theKeys->size() == thePairs.size());

  for(Keys::const_iterator lIter = theKeys->begin();
      lIter != theKeys->end();
      ++lIter)
  {
    size_type lPosition = lIter->second;
    assert(lPosition < thePairs.size());
    assert(thePairs[lPosition].first != NULL);
    assert(thePairs[lPosition].first->isAtomic());
    assert(thePairs[lPosition].first->getStringValue() == lIter->first);
    assert(thePairs[lPosition].second != NULL);
  }
}


/******************************************************************************

*******************************************************************************/
bool SimpleJSONObject::isThisTreeOfAllDescendants(
    const CollectionTreeInfo* collectionInfo) const
{
  if (theCollectionInfo != collectionInfo)
  {
    return false;
  }

  for (Pairs::const_iterator lIter = thePairs.begin();
       lIter != thePairs.end();
       ++lIter)
  {
    store::Item* lValue = lIter->second;
    const JSONItem* lJSONItem = dynamic_cast<const JSONItem*>(lValue);
    if (lJSONItem != NULL && 
        !lJSONItem->isThisTreeOfAllDescendants(collectionInfo))
    {
      return false;
    }
  }
  return true;
}
#endif // NDEBUG


/******************************************************************************

*******************************************************************************/
bool SimpleJSONObject::isInSubtree(const StructuredItem* anItem) const
{
  if (this == anItem)
  {
    return true;
  }

  json_nesting::check_stack();

  for (Pairs::const_iterator lIter = thePairs.begin();
       lIter != thePairs.end();
       ++lIter)
  {
    store::Item* lValue = lIter->second;
    if (lValue->isStructuredItem())
    {
      const StructuredItem* lStructuredItem =
        static_cast<const StructuredItem*>(lValue);
      if (lStructuredItem->isInSubtree(anItem))
      {
        return true;
      }
    }
  }
  return false;
}


/******************************************************************************

*******************************************************************************/
zstring SimpleJSONObject::show() const
{
  std::stringstream str;
  str << "{ }";

  return str.str();
}


/******************************************************************************

*******************************************************************************/
SimpleJSONObject::KeyIterator::~KeyIterator() 
{
  stopReading();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::KeyIterator::open()
{
  theCopy.clear();
  startReading(&theObject->thePairs);
  thePos = 0;
  theSize = theObject->thePairs.size();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::KeyIterator::copyContent()
{
  std::vector<store::Item_t> keys;
  keys.reserve(theSize);
  for (size_type i = 0; i < theSize; ++i)
    keys.push_back(theObject->thePairs[i].first);
  theCopy.swap(keys);
}


/******************************************************************************

*******************************************************************************/
bool SimpleJSONObject::KeyIterator::next(store::Item_t& res)
{
  if (thePos == theSize)
  {
    theCopy.clear();  // reset() reads the object again
    return false;
  }

  if (isReading())
    res = theObject->thePairs[thePos].first;
  else
    res = theCopy[thePos];

  ++thePos;
  return true;
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::KeyIterator::reset()
{
  open();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONObject::KeyIterator::close()
{
  stopReading();
  theCopy.clear();
  thePos = theSize = 0;
}



/////////////////////////////////////////////////////////////////////////////////
//                                                                             //
//  Array                                                                      //
//                                                                             //
/////////////////////////////////////////////////////////////////////////////////


/******************************************************************************

*******************************************************************************/
store::Item* JSONArray::getType() const
{
  return GET_STORE().JS_ARRAY_QNAME;
}


/******************************************************************************

*******************************************************************************/
SimpleJSONArray::~SimpleJSONArray()
{
  ASSERT_INVARIANT();
  for (Members::const_iterator lIter = theContent.begin();
       lIter != theContent.end();
       ++lIter)
  {
    if (getCollection() != NULL &&
        ((*lIter)->isStructuredItem()))
    {
      assert(dynamic_cast<StructuredItem*>(*lIter));
      StructuredItem* lStructuredItem =
          static_cast<StructuredItem*>(*lIter);
      lStructuredItem->setCollectionTreeInfo(NULL);
    }
    (*lIter)->removeReference();
  }
}


/******************************************************************************

*******************************************************************************/

size_t SimpleJSONArray::alloc_size() const
{
  // Goes down into the members.
  json_nesting::check_stack();
  return ztd::alloc_sizeof( theContent );
}

size_t SimpleJSONArray::dynamic_size() const
{
  return sizeof( *this );
}

/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::push_back(const store::Item_t& aValue)
{
  ContentReader::contentWillChange(&theContent);
  ASSERT_INVARIANT();

  addHeightOf(aValue.getp());

  // Stored first: the member gets the collection info only if it is in.
  theContent.push_back(aValue.getp());
  aValue->addReference();

  if (getCollection() != NULL && (aValue->isStructuredItem()))
  {
    assert(dynamic_cast<StructuredItem*>(aValue.getp()));
    StructuredItem* lStructuredItem =
        static_cast<StructuredItem*>(aValue.getp());
    lStructuredItem->setCollectionTreeInfo(theCollectionInfo);
  }

  ASSERT_INVARIANT();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::push_back(const std::vector<store::Item_t>& members)
{
  ContentReader::contentWillChange(&theContent);
  ASSERT_INVARIANT();
  theContent.reserve(theContent.size() + members.size());
  add(theContent.size(), members);
  ASSERT_INVARIANT();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::push_back(std::vector<store::Item_t>&& members)
{
  ContentReader::contentWillChange(&theContent);
  ASSERT_INVARIANT();
  // Reserved first: nothing below can fail once a reference is taken over.
  theContent.reserve(theContent.size() + members.size());

  for (size_t i = 0; i < members.size(); ++i)
    addHeightOf(members[i].getp());

  for (size_t i = 0; i < members.size(); ++i)
  {
    store::Item* lItem = members[i].getp();

    if (getCollection() != NULL && lItem->isStructuredItem())
    {
      assert(dynamic_cast<StructuredItem*>(lItem));
      static_cast<StructuredItem*>(lItem)->setCollectionTreeInfo(theCollectionInfo);
    }

    theContent.push_back(members[i].release());
  }

  ASSERT_INVARIANT();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::push_front(const std::vector<store::Item_t>& members)
{
  ContentReader::contentWillChange(&theContent);
  ASSERT_INVARIANT();
  theContent.reserve(theContent.size() + members.size());
  add(0, members);
  ASSERT_INVARIANT();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::insert_before(
    const xs_integer& pos,
    const store::Item_t& member)
{
  ContentReader::contentWillChange(&theContent);
  ASSERT_INVARIANT();

  addHeightOf(member.getp());

  // Stored first: the member gets the collection info only if it is in.
  Members::size_type sPos = static_cast<Members::size_type>(cast(pos) - 1);
  theContent.insert(theContent.begin() + sPos, member.getp());
  member->addReference();

  if (getCollection() != NULL &&
      (member->isStructuredItem()))
  {
    assert(dynamic_cast<StructuredItem*>(member.getp()));
    StructuredItem* lStructuredItem =
        static_cast<StructuredItem*>(member.getp());
    lStructuredItem->setCollectionTreeInfo(theCollectionInfo);
  }

  ASSERT_INVARIANT();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::insert_before(
    const xs_integer& aPos,
    const std::vector<store::Item_t>& members)
{
  ContentReader::contentWillChange(&theContent);
  ASSERT_INVARIANT();
  // need to reserve at the beginning because reserve invalidates
  // existing iterators
  theContent.reserve(theContent.size() + members.size());

  add(cast(aPos) - 1, members);

  ASSERT_INVARIANT();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::insert_after(
    const xs_integer& aPos,
    const std::vector<store::Item_t>& members)
{
  ContentReader::contentWillChange(&theContent);
  ASSERT_INVARIANT();
  // need to reserve at the beginning because reserve invalidates
  // existing iterators
  theContent.reserve(theContent.size() + members.size());

  add(cast(aPos), members);
  ASSERT_INVARIANT();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::add(
    uint64_t aTargetPos,
    const std::vector<store::Item_t>& aNewMembers)
{
  ContentReader::contentWillChange(&theContent);
  ASSERT_INVARIANT();

  // Before anything changes.
  for (size_t i = 0; i < aNewMembers.size(); ++i)
    addHeightOf(aNewMembers[i].getp());

  for (size_t i = 0; i < aNewMembers.size(); ++i)
  {
    store::Item* lItem = aNewMembers[i].getp();

    if (getCollection() != NULL &&
        (lItem->isStructuredItem()))
    {
      assert(dynamic_cast<StructuredItem*>(lItem));
      StructuredItem* lStructuredItem =
          static_cast<StructuredItem*>(lItem);
      lStructuredItem->setCollectionTreeInfo(theCollectionInfo);
    }

    Members::size_type sPos = static_cast<Members::size_type>(aTargetPos + i);
    theContent.insert(theContent.begin() + sPos, lItem);
    lItem->addReference();
  }

  ASSERT_INVARIANT();
}


/******************************************************************************

*******************************************************************************/
store::Item_t SimpleJSONArray::remove(const xs_integer& aPos)
{
  ContentReader::contentWillChange(&theContent);
  ASSERT_INVARIANT();
  store::Item_t lItem = getArrayValue(aPos);

  if (getCollection() != NULL &&
      (lItem->isStructuredItem()))
  {
    assert(dynamic_cast<StructuredItem*>(lItem.getp()));
    StructuredItem* lStructuredItem =
        static_cast<StructuredItem*>(lItem.getp());
    lStructuredItem->setCollectionTreeInfo(NULL);
  }

  lItem->removeReference();
  uint64_t lPosStartingZero = cast(aPos) - 1;

  theContent.erase(theContent.begin() + static_cast<Members::size_type>(lPosStartingZero) );

  if (isDeepest(lItem.getp()))
    recomputeHeight();

  ASSERT_INVARIANT();
  return lItem;
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::swap(store::Item* anotherItem)
{
  ContentReader::contentWillChange(&theContent);
  SimpleJSONArray* lOther = dynamic_cast<SimpleJSONArray*>(anotherItem);
  assert(lOther);
  ContentReader::contentWillChange(&lOther->theContent);
  std::swap(theContent, lOther->theContent);
  std::swap(theHeight, lOther->theHeight);
  giveCollectionInfoToSwappedMembers(lOther);
}

/******************************************************************************

*******************************************************************************/
store::Item_t SimpleJSONArray::replace(
    const xs_integer& aPos,
    const store::Item_t& value)
{
  ContentReader::contentWillChange(&theContent);
  ASSERT_INVARIANT();
  store::Item_t lItem = getArrayValue(aPos);

  addHeightOf(value.getp());

  if (getCollection() != NULL &&
      (lItem->isStructuredItem()))
  {
      assert(dynamic_cast<StructuredItem*>(lItem.getp()));
      StructuredItem* lStructuredItem =
          static_cast<StructuredItem*>(lItem.getp());
      lStructuredItem->setCollectionTreeInfo(NULL);
  }

  uint64_t pos = cast(aPos) - 1;

  if (getCollection() != NULL &&
      (value->isStructuredItem()))
  {
    assert(dynamic_cast<StructuredItem*>(value.getp()));
    StructuredItem* lStructuredItem =
        static_cast<StructuredItem*>(value.getp());
    lStructuredItem->setCollectionTreeInfo(theCollectionInfo);
  }
  Members::size_type sPos = static_cast<Members::size_type>(pos);
  theContent[sPos]->removeReference();
  value->addReference();
  theContent[sPos] = value.getp();

  if (isDeepest(lItem.getp()))
    recomputeHeight();

  ASSERT_INVARIANT();
  return lItem;
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::reachMembers(TreeWalk& aWalk)
{
  for (Members::const_iterator ite = theContent.begin();
       ite != theContent.end();
       ++ite)
  {
    store::Item* value = *ite;

    aWalk.reach(value);
  }
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::recomputeHeight()
{
  theHeight = 1;
  for (Members::const_iterator ite = theContent.begin();
       ite != theContent.end();
       ++ite)
  {
    addHeightOf(*ite);
  }
}


/******************************************************************************

*******************************************************************************/
uint64_t SimpleJSONArray::cast(const xs_integer& i)
{
  try 
  {
    return to_xs_unsignedLong(i);
  }
  catch (std::range_error const&)
  {
    throw ZORBA_EXCEPTION(
      zerr::ZSTR0060_RANGE_EXCEPTION,
      ERROR_PARAMS( i )
    );
  }
}


/******************************************************************************

*******************************************************************************/
store::Item_t SimpleJSONArray::getArrayValue(const xs_integer& aPosition) const
{
  ASSERT_INVARIANT();
  uint64_t lPos = cast(aPosition);

  if (lPos == 0 || lPos > theContent.size())
  {
    return 0;
  }
  else
  {
    return theContent[ static_cast<Members::size_type>(lPos-1) ];
  }
}


/******************************************************************************

*******************************************************************************/
store::Iterator_t SimpleJSONArray::getArrayValues() const
{
  ASSERT_INVARIANT();
  return new ValuesIterator(const_cast<SimpleJSONArray*>(this));
}


/******************************************************************************

*******************************************************************************/
xs_integer SimpleJSONArray::getArraySize() const
{
  ASSERT_INVARIANT();
  store::Item_t lRes;
  xs_integer lSize(theContent.size());
  return lSize;
}


/******************************************************************************

*******************************************************************************/
store::Item* SimpleJSONArray::copy(
    store::Item* parent,
    const store::CopyMode& copymode) const
{
  ASSERT_INVARIANT();
  SimpleJSONArray* lNewArray = const_cast<SimpleJSONArray*>(this);

  if (copymode.theDoCopy)
  {
    json_nesting::check_stack();

    lNewArray = new SimpleJSONArray();

    try
    {
      lNewArray->theContent.reserve(theContent.size());

      for (Members::const_iterator lIter = theContent.begin();
           lIter != theContent.end();
           ++lIter)
      {
        store::Item_t lValue = *lIter;

        if (lValue->isStructuredItem())
        {
          lValue = lValue->copy(NULL, copymode);
        }

        lNewArray->push_back(lValue);
      }
    }
    catch (...)
    {
      delete lNewArray;
      throw;
    }
  }

  if (parent)
  {
    assert(parent->isArray());
    JSONArray* a = static_cast<JSONArray*>(parent);
    a->push_back(lNewArray);
  }

  return lNewArray;
}


/******************************************************************************

*******************************************************************************/
zstring SimpleJSONArray::getStringValue() const
{
  ASSERT_INVARIANT();
  throw ZORBA_EXCEPTION(jerr::JNTY0024, ERROR_PARAMS("array"));
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::getStringValue2(zstring& val) const
{
  ASSERT_INVARIANT();
  val = getStringValue();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::appendStringValue(zstring& buf) const
{
  ASSERT_INVARIANT();
  buf = getStringValue();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::getTypedValue(store::Item_t& val, store::Iterator_t& iter) const
{
  ASSERT_INVARIANT();
  throw ZORBA_EXCEPTION(jerr::JNTY0004, ERROR_PARAMS("array"));
}


#ifndef NDEBUG

/******************************************************************************

*******************************************************************************/
bool SimpleJSONArray::isThisTreeOfAllDescendants(
    const CollectionTreeInfo* collectionInfo) const
{
  if (theCollectionInfo != collectionInfo)
  {
    return false;
  }

  for (Members::const_iterator lIter = theContent.begin();
       lIter != theContent.end();
       ++lIter)
  {
    store::Item* lValue = (*lIter);
    const JSONItem* lJSONItem = dynamic_cast<const JSONItem*>(lValue);
    if (lJSONItem != NULL &&
        !lJSONItem->isThisTreeOfAllDescendants(collectionInfo))
    {
      return false;
    }
  }
  return true;
}


#endif // NDEBUG

/******************************************************************************

*******************************************************************************/
bool SimpleJSONArray::isInSubtree(const StructuredItem* anItem) const
{
  if (this == anItem)
  {
    return true;
  }

  json_nesting::check_stack();

  for (Members::const_iterator lIter = theContent.begin();
       lIter != theContent.end();
       ++lIter)
  {
    store::Item* lValue = *lIter;

    if (lValue->isStructuredItem())
    {
      const StructuredItem* structuredItem = 
      static_cast<const StructuredItem*>(lValue);

      if (structuredItem->isInSubtree(anItem))
      {
        return true;
      }
    }
  }

  return false;
}


/******************************************************************************

*******************************************************************************/
zstring SimpleJSONArray::show() const
{
  std::stringstream str;
  str << "Array size: " << theContent.size() << " [";
  for ( ulong i = 0; i < theContent.size(); i++)
   str << theContent[i]->show() << ", ";
  str << "]";
  return str.str();
}


/******************************************************************************

*******************************************************************************/
SimpleJSONArray::ValuesIterator::~ValuesIterator() 
{
  stopReading();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::ValuesIterator::open()
{
  theCopy.clear();
  startReading(&theArray->theContent);
  thePos = 0;
  theSize = theArray->theContent.size();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::ValuesIterator::copyContent()
{
  std::vector<store::Item_t> members(theArray->theContent.begin(),
                                     theArray->theContent.begin() + theSize);
  theCopy.swap(members);
}


/******************************************************************************

*******************************************************************************/
bool SimpleJSONArray::ValuesIterator::next(store::Item_t& res)
{
  if (thePos == theSize)
  {
    theCopy.clear();  // reset() reads the array again
    return false;
  }

  if (isReading())
    res = theArray->theContent[thePos];
  else
    res = theCopy[thePos];

  ++thePos;
  return true;
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::ValuesIterator::reset()
{
  open();
}


/******************************************************************************

*******************************************************************************/
void SimpleJSONArray::ValuesIterator::close()
{
  stopReading();
  theCopy.clear();
  thePos = theSize = 0;
}




} // namespace json
} // namespace simplestore
} // namespace zorba

/*
 * Local variables:
 * mode: c++
 * End:
 */
/* vim:set et sw=2 ts=2: */
