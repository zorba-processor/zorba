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

#ifndef ZORBA_SIMPLE_STORE_NODE_ITEMS
#define ZORBA_SIMPLE_STORE_NODE_ITEMS

#include <atomic>
#include <cassert>
#include <cstdint>
#include <deque>
#include <limits>
#include <memory>
#include <stack>
#include <thread>
#include <utility>
#include <vector>

#include <store/api/item.h>

#include <zorba/config.h>
#include <zorba/error.h>
#ifndef ZORBA_NO_FULL_TEXT
#include <zorba/tokenizer.h>
#include <zorba/util/locale.h>
#endif /* ZORBA_NO_FULL_TEXT */
#include "diagnostics/assert.h"
#include "zorbatypes/zstring.h"
#include "zorbautils/fatal.h"
#include "zorbautils/hashfun.h"

#ifndef ZORBA_NO_FULL_TEXT
#include "ft_token_store.h"
#endif /* ZORBA_NO_FULL_TEXT */
#include "item_vector.h"
#include "nsbindings.h" // TODO remove by introducing explicit destructors
#include "node_label.h"
#include "ptr_vector.h"
#include "shared_types.h"
#include "store.h"
#include "store_defs.h"
#include "text_node_content.h"
#include "tree_id.h"
#include "simple_store.h"
#include "structured_item.h"
#include "collection_tree_info.h"
#include "collection.h"

// Note: whether the EMBEDED_TYPE is defined or not is done in store_defs.h
#ifndef EMBEDED_TYPE
#include "hashmap_nodep.h"
#endif /* EMBEDED_TYPE */


namespace zorba
{

class QueryLoc;


namespace store
{
  class CopyMode;
}


namespace simplestore
{

namespace json {
  class JSONItem;
}

class AttributeNode;
class CommentNode;
class DocumentNode;
class ElementNode;
class GuideNode;
class InternalNode;
class LabeledNode;
class NsBindingsContext;
class PiNode;
class TextNode;

class UpdatePrimitive;
class UpdDelete;
class UpdInsertChildren;
class UpdInsertSiblings;
class UpdInsertAttributes;
class UpdReplaceChild;
class UpdReplaceAttribute;
class UpdReplaceElemContent;
class UpdRenameElem;
class UpdReplaceAttrValue;
class UpdRenameAttr;
class UpdReplaceTextValue;
class UpdReplacePiValue;
class UpdRenamePi;
class UpdReplaceCommentValue;
class NodeTypeInfo;

class Collection;

class CollectionTreeInfoGetters;

typedef std::vector<NodeTypeInfo> TypeUndoList;

typedef rchandle<NsBindingsContext> NsBindingsContext_t;

#ifndef ZORBA_NO_FULL_TEXT
class XmlNodeTokenizerCallback;
#endif /* ZORBA_NO_FULL_TEXT */


#define NODE_STOP \
  ZORBA_FATAL(0, "Invalid method invocation on " \
              << store::StoreConsts::toString(getNodeKind()))


/*******************************************************************************

  Class XmlTree contains top-level information about an xml tree. Every node of
  such a tree has a pointer to the associated XmlTree object.

  theRefCount:
  ------------
  The tree's count. Nodes are not destroyed one by one: all the nodes of a
  tree are destroyed together when this count goes to 0 (i.e. when there are
  no refs to any of the nodes in the tree). With ZORBA_FOR_ONE_THREAD_ONLY it
  is the sum of the counts of the tree's nodes.

  Reference counts (multithreaded build):
  ---------------------------------------
  A node's Item::theRefCount is a word:

    count (bits 0-39) | slot (bits 40-44) | gen (bits 45-62)

  theRefCount does not add up the nodes' counts: it counts each node with a
  nonzero count once, either itself (slot 0) or through theSlots (slots 1 to
  NUM_SLOTS), padded counters of the nonzero nodes with that slot, each of
  which counts once in theRefCount while it is not 0. It also counts the pins
  of the tree (NodeMove, AttachRecord, Item::addReferenceUnlessFreed()).

  So a copy or release changes only the node's word, with one atomic
  operation, unless it takes the count from 0 to 1 or from 1 to 0. A 0-to-1
  counts on slot 0, or, once the tree has slots, on the calling thread's
  slot, so that threads holding nodes of one shared tree do not all write
  theRefCount; a tree gets slots when its 0-to-1 changes keep coming from
  different threads (theSwitches). A count of 0 has slot 0.

  A 1-to-0 decrements the tree it read before its compare-and-swap, which
  fails if the node moved in between: a move pins each node it moves that
  has references (count + 1) and bumps its gen first (NodeMove::move()).
  There is no lock; each operation says which ordering it relies on.

  theTreeId:
  ----------
  A collection-relative id for this tree. Uniquely identifies the tree within a
  collection, or if the tree does not belong to any collection, its id is unique
  among all the other trees that do not belong to any collection either. NOTE:
  when a tree becomes member of a colection or gets removed from a collection,
  it gets a new id. 
 
  theCollectionInfo:
  ------------------
  Contains info that is relevant only if the tree belongs to a collection (see
  class CollectionTreeInfo for more details). Note: the object pointed to by
  theCollectionInfo is owned by this tree iff the tree belongs to a collection
  directly.

  theRootNode:
  ------------
  The root node of this XML tree.

  theIsValidated : 
  ----------------
  True if the tree has ever undergone schema validation.

  theIsRecursive :
  ----------------
  True if the tree contains at least one pair of element nodes that have the 
  same tag name and are in an ancestor-descendant relationship with each other.

  theTypesMap:
  ------------
  For each element/attribute node in the tree, it maps the node to its data type
  (specified as a qname). Nodes whose type is xs:untyped are not included in this
  map.

  theEmptyContentValues:
  ----------------------
  For each element node of a user-defined atomic type whose content is empty
  and that has the HaveEmptyContentValue flag, the typed value of its empty
  content, set by validation and revalidation (the store has no schema to
  compute it). NULL until the first such node.

  theTokens:
  ----------
********************************************************************************/
class XmlTree
{
  friend class XmlNode;

  // make sure that only created by the factory
  friend class NodeFactory;
  
  // For setting positions directly.
  friend class SimpleCollection;

#ifndef EMBEDED_TYPE
  typedef NodePointerHashMap<store::Item_t> NodeTypeMap;
#endif

protected:
  mutable long              theRefCount;

  CollectionTreeInfo      * theCollectionInfo;

  TreeId                    theTreeId;

  XmlNode                 * theRootNode;

  // The next tree that free() has still to destroy on this thread.
  XmlTree                 * theNextToFree = NULL;

#ifdef DATAGUIDE
  GuideNode               * theDataGuideRootNode;
#endif

  bool                      theIsValidated;

  bool                      theIsRecursive;

#ifndef EMBEDED_TYPE
  std::unique_ptr<NodeTypeMap> theTypesMap;
#endif

  std::unique_ptr<NodePointerHashMap<store::Item_t>> theEmptyContentValues;

#ifndef ZORBA_NO_FULL_TEXT
  FTTokenStore              theTokens;
#endif

#ifndef ZORBA_FOR_ONE_THREAD_ONLY
public:
  static constexpr long COUNT_MASK = (1L << 40) - 1;
  static constexpr int SLOT_SHIFT = 40;
  static constexpr long SLOT_MASK = 31L << SLOT_SHIFT;
  static constexpr long GEN_ONE = 1L << 45;
  static constexpr long GEN_MASK =
      std::numeric_limits<long>::max() & ~(GEN_ONE - 1);

  static constexpr unsigned NUM_SLOTS = 16;

  // 0-to-1 changes by a thread other than the previous one before the tree
  // gets slots.
  static constexpr unsigned SWITCHES_FOR_SLOTS = 64;

  struct alignas(64) Slot
  {
    std::atomic<long> theCount{0};
  };

private:
  std::atomic<Slot*>        theSlots{nullptr};
  std::atomic<unsigned>     theLastThread{0};
  std::atomic<unsigned>     theSwitches{0};

#ifndef NDEBUG
  // For the assertions on 0-to-1 changes and moves (see XmlNode).
  std::thread::id           theCreator = std::this_thread::get_id();
#endif
#endif

protected:
  XmlTree(XmlNode* root, const TreeId& id);

public:
  XmlTree();

  ~XmlTree();

  void free();

  void destroy() throw();

#ifdef ZORBA_FOR_ONE_THREAD_ONLY
  long getRefCount() const { return theRefCount; }

  long addRefCount(long delta) const { return theRefCount += delta; }

  void pinTree() { ++theRefCount; }

  void unpinTree()
  {
    if (--theRefCount == 0)
      free();
  }
#else
  long getRefCount() const { return counter().load(std::memory_order_relaxed); }

  std::atomic_ref<long> counter() const
  {
    return std::atomic_ref<long>(theRefCount);
  }

  // The caller reaches the tree through a counted reference or owns it.
  void pinTree() { counter().fetch_add(1, std::memory_order_relaxed); }

  // For a holder of a raw pointer to one of the tree's nodes that the tree's
  // destruction clears under a lock the caller holds: 0 means being freed.
  bool pinTreeUnlessFreed();

  void unpinTree()
  {
    if (counter().fetch_sub(1, std::memory_order_acq_rel) == 1)
      free();
  }

  Slot* slots() const { return theSlots.load(std::memory_order_acquire); }

  // A node of the tree went from 0 to 1 on slot 0.
  void countOnTree()
  {
    counter().fetch_add(1, std::memory_order_relaxed);
    unsigned const thread = threadSlot();
    if (theLastThread.load(std::memory_order_relaxed) != thread)
      noteSwitch(thread);
  }

  // A node of the tree is about to go from 0 to 1 on slot s (see
  // XmlNode::addReferenceOnSlot()).
  void countOnSlot(unsigned s)
  {
    if (theSlots.load(std::memory_order_relaxed)[s - 1].theCount.fetch_add(
            1, std::memory_order_relaxed) == 0)
      counter().fetch_add(1, std::memory_order_relaxed);
  }

  // A node of the tree that counted on slot s went from 1 to 0, or a move took
  // it away. Returns true when the tree has no references left; the caller
  // then frees it.
  bool uncount(long s)
  {
    // acq_rel: the thread that takes the tree to 0 sees what every releaser
    // did before its release.
    if (s != 0 &&
        theSlots.load(std::memory_order_relaxed)[s - 1].theCount.fetch_sub(
            1, std::memory_order_acq_rel) != 1)
      return false;
    return counter().fetch_sub(1, std::memory_order_acq_rel) == 1;
  }

  // At least 1 while the tree has references, greater than 1 when it has
  // more than one (see Item::getSharedRefCount()).
  long countReferencedNodes() const;

  // The slot of the calling thread, 1 to NUM_SLOTS.
  static unsigned threadSlot()
  {
    thread_local unsigned tSlot = 0;
    if (tSlot == 0)
      tSlot = newThreadSlot();
    return tSlot;
  }

private:
  static unsigned newThreadSlot();

  void noteSwitch(unsigned thread);

public:
#ifndef NDEBUG
  bool createdByThisThread() const
  {
    return theCreator == std::this_thread::get_id();
  }
#endif
#endif

  const TreeId& getTreeId() const { return theTreeId; }

  CollectionTreeInfo* getCollectionTreeInfo() const { return theCollectionInfo; }

  void setCollectionTreeInfo(CollectionTreeInfo* collectionInfo);

  void attachToCollection(
      simplestore::Collection* collection,
      const TreeId& treeId,
      csize pos);

  void detachFromCollection();

  std::unique_ptr<CollectionTreeInfo> detachKeepingInfo();

  void reattachToCollection(std::unique_ptr<CollectionTreeInfo> info);

  ulong getCollectionId() const
  {
    return (theCollectionInfo ? theCollectionInfo->getCollection()->getId() : 0);
  }

  const store::Collection* getCollection() const
  {
    return (theCollectionInfo ? theCollectionInfo->getCollection() : NULL);
  }

  csize getPosition() const
  {
    ZORBA_ASSERT(theCollectionInfo);
    return theCollectionInfo->getPosition();
  }

  void setPosition(csize pos) const
  {
    ZORBA_ASSERT(theCollectionInfo);
    return theCollectionInfo->setPosition(pos);
  }

  XmlNode* getRoot() const { return theRootNode; }

  void setRoot(XmlNode* root) { theRootNode = root; }

  bool isValidated() const { return theIsValidated; }

  void markValidated() { theIsValidated = true; }

  void setRecursive() { theIsRecursive = true; }

  bool isRecursive() const { return theIsRecursive; }

#ifdef DATAGUIDE
  GuideNode* getDataGuide() const { return theDataGuideRootNode; }

  void setDataGuide(GuideNode* root) { theDataGuideRootNode = root; }
#endif

#ifndef EMBEDED_TYPE
  store::Item* getType(const XmlNode* n) const;

  void addType(const XmlNode* n, store::Item_t& type);

  void setType(const XmlNode* n, store::Item_t& type);

  void removeType(const XmlNode* n);

  void copyTypesMap(const XmlTree* source);

  void reserveTypes();
#endif

  store::Item* getEmptyContentValue(const XmlNode* n) const;

  void setEmptyContentValue(const XmlNode* n, store::Item_t& value);

  void removeEmptyContentValue(const XmlNode* n);

#ifndef ZORBA_NO_FULL_TEXT
  FTTokenStore& getTokenStore() { return theTokens; }
#endif
};


/*******************************************************************************
  What XmlNode::finishDetach() needs, made by XmlNode::prepareDetach() while the
  update that removes the node is applied, so that detaching it after the
  updates are committed allocates nothing.

  theNewTree     : The node's tree once detached; freed with the record if not
                   used (with theBaseUriAttr, its root until then).
  theMoved       : The nodes that move, the node first; the new tree already has
                   their types.
  theOwnContexts : The elements that get a namespace context of their own, with
                   it.
  theInheriting  : The elements that take their parent's namespace context.
  theBaseUriAttr : The hidden base-uri attribute that keeps the base URI the
                   node inherited, or NULL.
  theText        : For a typed text node, its text.
********************************************************************************/
class DetachRecord
{
public:
  XmlTree                                               * theNewTree = NULL;
  std::vector<XmlNode*>                                   theMoved;
  std::vector<std::pair<ElementNode*, rchandle<NsBindingsContext> > >
                                                          theOwnContexts;
  std::vector<ElementNode*>                               theInheriting;
  AttributeNode                                         * theBaseUriAttr = NULL;
  zstring                                                 theText;
  bool                                                    theRevertText = false;

  DetachRecord() = default;

  DetachRecord(const DetachRecord&) = delete;

  DetachRecord& operator=(const DetachRecord&) = delete;

  DetachRecord(DetachRecord&& other) noexcept;

  ~DetachRecord();
};


/*******************************************************************************
  What XmlNode::attach() changed, kept so that XmlNode::undoAttach() can put it
  back without allocating: undoing an update cannot fail.

  theOldTree           : The tree the node came from, kept empty for undo, with
                         the type entries of the moved nodes; freed with the
                         record if the attach is not undone.
  theMoved             : The nodes that moved, the attached node first.
  theBaseUris          : The hidden base-uri attributes that attach() re-resolved,
                         with their old values (null for the next one).
  theRemovedBaseUri    : The old root's hidden base-uri attribute, which attach()
                         took off; destroyed with the record if not undone.
  theRemovedBaseUriPos : Its position among the attributes.
  theOldNsContext      : The attached element's namespace context before an
                         insert made it inherit its new parent's.
********************************************************************************/
class AttachRecord
{
public:
  XmlTree                                                * theOldTree = NULL;
  std::vector<XmlNode*>                                    theMoved;
  std::vector<std::pair<AttributeNode*, store::Item_t> >   theBaseUris;
  AttributeNode                                          * theRemovedBaseUri = NULL;
  csize                                                    theRemovedBaseUriPos = 0;
  rchandle<NsBindingsContext>                              theOldNsContext;

  AttachRecord() = default;

  AttachRecord(const AttachRecord&) = delete;

  AttachRecord& operator=(const AttachRecord&) = delete;

  AttachRecord(AttachRecord&& other) noexcept;

  ~AttachRecord();
};


/******************************************************************************
  The type of XmlNode::theFlags. With several threads, fn:generate-id sets the
  HaveReference flag of a node (under SimpleStore::theReferencesMutex, while
  holding only the store's READ lock) that other threads read the flags of, so
  the word is atomic; relaxed accesses compile to plain loads and stores.
*******************************************************************************/
#ifdef ZORBA_FOR_ONE_THREAD_ONLY

typedef uint32_t NodeFlagWord;

#else

class NodeFlagWord
{
  std::atomic<uint32_t> theValue;

public:
  NodeFlagWord(uint32_t value = 0) : theValue(value) { }

  NodeFlagWord(const NodeFlagWord& other) : theValue(uint32_t(other)) { }

  NodeFlagWord& operator=(const NodeFlagWord& other)
  {
    return *this = uint32_t(other);
  }

  NodeFlagWord& operator=(uint32_t value)
  {
    theValue.store(value, std::memory_order_relaxed);
    return *this;
  }

  operator uint32_t() const { return theValue.load(std::memory_order_relaxed); }

  NodeFlagWord& operator|=(uint32_t bits)
  {
    theValue.fetch_or(bits, std::memory_order_relaxed);
    return *this;
  }

  NodeFlagWord& operator&=(uint32_t bits)
  {
    theValue.fetch_and(bits, std::memory_order_relaxed);
    return *this;
  }
};

#endif


/*******************************************************************************
  Moves nodes from one tree to another with their references: every update
  that changes a node's tree (attach, undoAttach, finishDetach, detachText,
  replaceChildrenWithText, Item::swap) moves each node with move(). Copies and
  releases of references to the nodes may run on other threads meanwhile; a
  0-to-1 of a moved node may not (it needs the store lock, which the update
  holds for writing, or a tree no other thread reaches).

  A NodeMove pins both trees for its lifetime (the caller reaches them
  through counted references or owns them), so that neither is freed while
  it moves nodes; the destructor releases the pins and frees a tree left with
  no references. It allocates nothing.
********************************************************************************/
class NodeMove
{
  XmlTree* const theFrom;
  XmlTree* const theTo;

public:
  NodeMove(XmlTree* from, XmlTree* to) : theFrom(from), theTo(to)
  {
    assert(isAllowed());
    theFrom->pinTree();
    theTo->pinTree();
  }

  NodeMove(const NodeMove&) = delete;
  NodeMove& operator=(const NodeMove&) = delete;

  ~NodeMove()
  {
    theFrom->unpinTree();
    theTo->unpinTree();
  }

  void move(XmlNode* node);

private:
#if !defined(ZORBA_FOR_ONE_THREAD_ONLY) && !defined(NDEBUG)
  // Debug builds: the store lock held for WRITE, or both trees created by
  // the calling thread (the copies of a transform, the trees a PUL makes).
  // Checked as creation, not reachability: a tree this thread created and
  // published to another thread is not caught.
  bool isAllowed() const;
#else
  bool isAllowed() const { return true; }
#endif
};


/******************************************************************************

  Node identification: A node is uniquely and globally identified by a
  composite key consisting of: the id of the containing collection, the id of
  the containing tree, and the label of the node within its containing tree.

 ******************************************************************************/

class XmlNode : public StructuredItem
{
  friend class store::Item;
  friend class AttachRecord;
  friend class DetachRecord;
  friend class XmlTree;
  friend class NodeMove;
  friend class NodeFactory;
  friend class InternalNode;
  friend class DocumentNode;
  friend class ElementNode;
  friend class AttributeNode;
  friend class TextNode;
  friend class PiNode;
  friend class CommentNode;
  friend class ConnectorNode;

  friend class PULImpl;
  friend class CollectionPul;
  friend class UpdDelete;
  friend class UpdInsertSiblings;
  friend class UpdReplaceChild;
  friend class UpdReplaceContent;
  friend class UpdReplaceAttribute;
  friend class UpdReplaceAttrValue;
  friend class UpdReplaceTextValue;

  friend class BasicItemFactory;
  friend class FastXmlLoader;
  friend class DtdXmlLoader;

public:
  enum NodeFlags
  {
    // Encodes the kind of the node (document, element, attribute, etc.)
    NodeKindMask          = 0x7,

    // For element nodes only.
    HaveLocalBindings     = 0x80,

    // For element nodes only.
    HaveBaseUri           = 0x10,

    // For element nodes only. Set if the target element node has a typed value.
    // The only case when an element node does not have a typed value is when 
    // the type of the node is complex with complex content, but with no mixed 
    //content allowed.
    HaveTypedValue        = 0x20,

    // For element nodes only. Set if the target element node has a complex 
    // type with empty content. In this case, the typed value of the node is
    // the empty sequence.
    HaveEmptyTypedValue   = 0x40,

    // For text nodes only. Set if the text node is actually used to store the
    // typed value of its parent element node. In such a case, the remaining
    // children (if any) of the parent node can be comment and/or pi nodes only.
    IsTyped               = 0x80,

    // For text and attribute nodes only. Set if the typed value stored in the
    // node is actually a sequence of atomic items.
    HaveListValue         = 0x100,

    // For element nodes only. Set by validation if xsi:nil is true and the
    // element declaration that governs the node is nillable.
    IsNilled              = 0x200,

    // For attribute nodes only.
    IsBaseUri             = 0x800,

    // For attribute nodes only.
    IsHidden              = 0x1000,

    // For element nodes only.
    IsInSubstGroup        = 0x2000,

    // For element nodes only. The flag is set for a node N if there is another
    // node M in its subtree such that N and M have the same name.
    IsRecursive           = 0x4000,

#ifndef EMBEDED_TYPE
    // For element and attribute nodes only. The flag is set if the node has
    // a type other than untyped (for elements) or untypedAtomic (for attributes)
    HaveType              = 0x8000,
#endif

    // For element nodes only. Set by validation for an element of a
    // user-defined atomic type with empty content: its tree keeps the typed
    // value (see XmlTree::theEmptyContentValues).
    HaveEmptyContentValue = 0x400,

    // For any kind of node. Set if an identifier has been generated for the node
    // (see SimpleStore::getNodeReference() method).
    HaveReference         = 0x10000,

    IsConnectorNode       = 0x20000
  };

protected:
  InternalNode    * theParent;
  NodeFlagWord      theFlags;

  // The number of attributes of an InternalNode (element or document node);
  // 0 for other nodes. Declared here so that it occupies the padding after
  // theFlags instead of 8 more bytes in every InternalNode.
  uint32_t          theNumAttrs;

private:
#ifndef TEXT_ORDPATH
  static long compareInSameTree(const XmlNode* n1, const XmlNode* n2);
#endif

protected:
  XmlNode() : theParent(NULL), theNumAttrs(0) { }

  XmlNode(store::StoreConsts::NodeKind k)
    :
    StructuredItem(),
    theParent(NULL),
    theNumAttrs(0)
  {
    theFlags = (uint32_t)k;
  }

  XmlNode(XmlTree* tree, InternalNode* parent, store::StoreConsts::NodeKind k);

  virtual void getBaseURIInternal(zstring& uri, bool& local) const;

  void attach(InternalNode* parent, csize pos, AttachRecord& record);

  void undoAttach(AttachRecord& record);

  void detachText(XmlTree* tree);

  void prepareDetach(DetachRecord& record);

  void finishDetach(DetachRecord& record);

  void collectMoved(
        const InternalNode* parent,
        std::vector<XmlNode*>& moved,
        std::vector<std::pair<AttributeNode*, store::Item_t> >& baseUris);

  store::Item_t typeToMove() const;

  void computeSubtreeLabels(
      std::deque<NodeLabel>& labels,
      std::vector<std::pair<LabeledNode*, NodeLabel*> >& labelOf) const;

  void setRecursiveForSharedSubtree(InternalNode* parent) const;


  void destroy(bool removeType);

  bool disconnect(csize& pos);

  void connect(InternalNode* node, csize pos);

  virtual void swap(Item* anotherItem);

#ifndef ZORBA_NO_FULL_TEXT
  virtual void tokenize(XmlNodeTokenizerCallback&);
#endif

private:
  void setTreeInternal(const XmlTree* t);

  void setTree(const XmlTree* t);

  void destroyInternal(bool removeType);

public:

  virtual ~XmlNode();

#ifndef ZORBA_FOR_ONE_THREAD_ONLY
  // The node's tree, read while an update on another thread may move the
  // node.
  XmlTree* loadTree() const { return reinterpret_cast<XmlTree*>(loadUnion()); }

  std::atomic<long>& refWord() const { return theRefCount.word(); }

  // See "Reference counts" at XmlTree.
  void addNodeReference() const
  {
    std::atomic<long>& word = refWord();
    long w = word.load(std::memory_order_relaxed);
    for (;;)
    {
      // A 0-to-1 runs under the store lock or the references mutex, never
      // during a move, so the tree and its slots read here are stable.
      if ((w & XmlTree::COUNT_MASK) == 0)
      {
        XmlTree* const tree = loadTree();
        assert(mayAddFirstReference(tree));
        if (tree->slots() != nullptr)
        {
          if (addReferenceOnSlot(tree, w))
            return;
          continue;
        }
      }

      // Relaxed: a thread copies a reference it holds, or makes the 0-to-1 of
      // a node of a tree that something it holds keeps alive.
      long const prev = word.fetch_add(1, std::memory_order_relaxed);
      if ((prev & XmlTree::COUNT_MASK) == 0)
      {
        assert(mayAddFirstReference(loadTree()));
        loadTree()->countOnTree();
      }
      return;
    }
  }

  void removeNodeReference()
  {
    std::atomic<long>& word = refWord();
    long w = word.load(std::memory_order_acquire);
    for (;;)
    {
      assert((w & XmlTree::COUNT_MASK) > 0);
      if ((w & XmlTree::COUNT_MASK) > 1)
      {
        // A compare-and-swap, not a fetch_sub, which could make a 1-to-0
        // without reading the tree first.
        if (word.compare_exchange_weak(w, w - 1, std::memory_order_release,
                                       std::memory_order_acquire))
          return;
        continue;
      }

      // The tree is read before the compare-and-swap, which fails if a move
      // changed the gen since w was loaded; once it succeeds, tree holds this
      // node's contribution until uncount().
      XmlTree* const tree = loadTree();
      if (word.compare_exchange_weak(w, w & XmlTree::GEN_MASK,
                                     std::memory_order_acq_rel,
                                     std::memory_order_acquire))
      {
        if (tree->uncount((w & XmlTree::SLOT_MASK) >> XmlTree::SLOT_SHIFT))
          tree->free();
        return;
      }
    }
  }

#ifndef NDEBUG
  // Debug builds. A 0-to-1 needs the store lock (any mode), or runs inside
  // store::Item::addReferenceUnlessFreed(), whose caller holds the references
  // mutex (unlessFreedDepth(); the mutex itself is not checked), or on a tree
  // that no other thread reaches.
  // That last condition is checked only as "a tree this thread created": a
  // tree published to another thread and then given a first reference on
  // its creator thread without the store lock is not caught.
  static bool mayAddFirstReference(const XmlTree* tree);

  static unsigned& unlessFreedDepth()
  {
    thread_local unsigned tDepth = 0;
    return tDepth;
  }
#endif

private:
  bool addReferenceOnSlot(XmlTree* tree, long& w) const;

public:
#endif

  void free();

  size_t alloc_size() const;

  //
  // Item methods
  //

  store::StoreConsts::NodeKind getNodeKind() const
  {
    return (store::StoreConsts::NodeKind)(theFlags & NodeKindMask);
  }

  const store::Collection* getCollection() const
  {
    assert(!isConnectorNode());
    return getTree()->getCollection();
  }

  virtual void getDocumentURI(zstring& uri) const
  {
    ;
  }

  store::Item* getParent() const
  {
    return reinterpret_cast<store::Item*>(theParent);
  }

  bool equals(const store::Item* other, long tz = 0, const XQPCollator* c = 0) const;

  uint32_t hash(long timezone = 0, const XQPCollator* aCollation = 0) const;

  void getBaseURI(zstring& uri) const;

  bool getLocalBaseURI(zstring& uri) const
  {
    bool local = false;
    getBaseURIInternal(uri, local);
    return local;
  }

  bool getEBV() const;

  store::Item* copy(store::Item* parent, const store::CopyMode& copymode) const;

  virtual bool isId() const 
  {
    assert(!isConnectorNode());
    return false;
  }

  virtual bool isIdRefs() const 
  {
    assert(!isConnectorNode());
    return false;
  }

  bool isValidated() const 
  {
    assert(!isConnectorNode());
    return getTree()->isValidated();
  }

  void markValidated()
  {
    assert(!isConnectorNode());
    assert(theParent == NULL);
    getTree()->markValidated();
  }

  virtual void finalizeNode() { }

  //
  // SimpleStore Methods
  //

  XmlTree* getTree() const { return (XmlTree*)theUnion.treeRCPtr; }

  XmlNode* getRoot() const { return getTree()->getRoot(); }

  ulong getCollectionId() const
  {
    assert(!isConnectorNode());
    return getTree()->getCollectionId(); 
  }

  void setId(XmlTree* tree, const NodeLabelBuilder* builder);

  void setParent(InternalNode* p) { theParent = p; }

#ifdef DATAGUIDE
  GuideNode* getDataGuide() const { return getTree()->getDataGuide(); }
#endif

  inline long compare2(const XmlNode* other) const;

  virtual XmlNode* copyInternal(
      InternalNode* rootParent,
      InternalNode* parent,
      csize pos,
      const XmlNode* rootCopy,
      const store::CopyMode& copyMode) const = 0;

  void setToUntyped();

  void removeType(UpdatePrimitive& upd);

  void restoreType(TypeUndoList& undoList);

  void insertSiblingsBefore(UpdInsertChildren& upd);

  void insertSiblingsAfter(UpdInsertChildren& upd);

  uint32_t getFlags() const { return theFlags; }

  void setFlags(uint32_t flags) { theFlags = flags; }

  bool haveReference() const { return (theFlags & HaveReference) != 0; }

  void setHaveReference() { theFlags |= HaveReference; }

  void resetHaveReference() { theFlags &= ~HaveReference; }

  bool isConnectorNode() const { return (theFlags & IsConnectorNode) != 0; }

  virtual void unregisterReferencesToDeletedSubtree();

#ifndef ZORBA_NO_FULL_TEXT
  FTTokenIterator_t getTokens( 
      TokenizerProvider const&,
      Tokenizer::State&,
      locale::iso639_1::type,
      bool = false ) const;
#endif /* ZORBA_NO_FULL_TEXT */

  //
  // StructuredItem Methods
  //

  virtual void attachToCollection(
      simplestore::Collection* aCollection,
      const TreeId& aTreeId,
      csize aPosition);

  virtual void detachFromCollection();

  virtual std::unique_ptr<CollectionTreeInfo> detachKeepingInfo();

  virtual void reattachToCollection(std::unique_ptr<CollectionTreeInfo> info);

  virtual void setCollectionTreeInfo(CollectionTreeInfo* collectionInfo);

  virtual long getCollectionTreeRefCount() const;

  virtual bool isInSubtree(const StructuredItem* anotherItem) const;
};


/******************************************************************************

*******************************************************************************/
class ConnectorNode : public XmlNode
{
  friend class XmlNode;

protected:
  XmlNode_t  theNode;

protected:
  ConnectorNode(
      XmlTree* tree,
      InternalNode* parent,
      const XmlNode* child);

public:
  size_t alloc_size() const;
  size_t dynamic_size() const;

  XmlNode* getNode() const { return theNode.getp(); }

  store::Item* getNodeName() const { return theNode->getNodeName(); }

  store::Item* getType() const { return theNode->getType(); }

  zstring getStringValue() const { return theNode->getStringValue(); }

  void getStringValue2(zstring& val) const { theNode->getStringValue2(val); }

  void appendStringValue(zstring& buf) const { theNode->appendStringValue(buf); }

  XmlNode* copyInternal(
      InternalNode* rootParent,
      InternalNode* parent,
      csize pos,
      const XmlNode* rootCopy,
      const store::CopyMode& copyMode) const;

  zstring show() const;
  
  virtual void swap(Item* anotherItem);
};


/******************************************************************************

*******************************************************************************/
class LabeledNode : public XmlNode
{
  friend class XmlTree;
  friend class NodeFactory;

  friend class XmlNode;
  friend class InternalNode;
  friend class DocumentNode;
  friend class ElementNode;
  friend class AttributeNode;
  friend class TextNode;
  friend class PiNode;
  friend class CommentNode;

protected:
  NodeLabel         theLabel;

protected:
  LabeledNode() : XmlNode()
  {
  }

  LabeledNode(store::StoreConsts::NodeKind k) : XmlNode(k)
  {
  }

  LabeledNode(
      XmlTree* tree,
      InternalNode* parent,
      bool append,
      csize pos,
      store::StoreConsts::NodeKind nodeKind);

  virtual ~LabeledNode() {}

public:
  size_t alloc_size() const;
  size_t dynamic_size() const;

  const NodeLabel& getLabel() const { return theLabel; }

  NodeLabel& getLabel() { return theLabel; }

  void setLabel(
        InternalNode* parent,
        bool append,
        csize pos,
        store::StoreConsts::NodeKind nodeKind);

  // Looks for a descendant node with the label aLabel and puts it into the
  // aResult variable. aAttribute specifies whether to look for an attribute or
  // not.
  bool
  getDescendantNodeByLabel(
      const NodeLabel& aLabel,
      store::Item_t& aResult,
      bool aAttribute = false) const;

  virtual bool
  isAncestor(const store::Item_t&) const;

  virtual bool
  isFollowingSibling(const store::Item_t&) const;

  virtual bool
  isFollowing(const store::Item_t&) const;

  virtual bool
  isDescendant(const store::Item_t&) const;

  virtual bool
  isPrecedingSibling(const store::Item_t&) const;

  virtual bool
  isPreceding(const store::Item_t&) const;

  virtual bool
  isChild(const store::Item_t&) const;

  virtual bool
  isParent(const store::Item_t&) const;

  virtual store::Item_t
  getLevel() const;

  virtual store::Item_t
  leastCommonAncestor(const store::Item_t&) const;

  virtual void swap(Item* anotherItem);
};


/*******************************************************************************
  Base class for element and document nodes
********************************************************************************/
class InternalNode : public LabeledNode
{
  friend class XmlNode;
  friend class LabeledNode;
  friend class ElementNode;
  friend class AttributeNode;
  friend class TextNode;
  friend class PiNode;
  friend class CommentNode;
  friend class ConnectorNode;
  friend class UpdPut;
  friend class CollectionPul;
  friend class SimpleStore;

public:
  typedef PtrVector<XmlNode> NodeVector;

  typedef NodeVector::iterator iterator;

  typedef NodeVector::const_iterator const_iterator;

  typedef NodeVector::reverse_iterator reverse_iterator;

  typedef NodeVector::const_reverse_iterator const_reverse_iterator;

protected:
  // The attributes (the first theNumAttrs entries) and then the children.
  NodeVector            theNodes;
  NsBindingsContext_t   theNsContext;

  InternalNode() {}

  InternalNode(store::StoreConsts::NodeKind nodeKind)
    :
    LabeledNode(nodeKind)
  {
  }

  InternalNode(
      XmlTree* tree,
      InternalNode* parent,
      bool append,
      csize pos,
      store::StoreConsts::NodeKind nodeKind)
    :
    LabeledNode(tree, parent, append, pos, nodeKind)
  {
  }

public:
  //
  // SimpleStore Methods
  //

  size_t alloc_size() const;

  // To be used by the loader ONLY!
  NodeVector& nodes() { return theNodes; }

  // The key of the attributes and children for a ContentReader.
  const void* nodesKey() const { return &theNodes; }

  // True if the attributes and children are stored in this object.
  bool nodesAreInline() const { return theNodes.isInline(); }

  csize numChildren() const { return theNodes.size() - theNumAttrs; }

  iterator childrenBegin() { return theNodes.begin() + theNumAttrs; }

  const_iterator childrenBegin() const { return theNodes.begin() + theNumAttrs; }

  iterator childrenEnd() { return theNodes.end(); }

  const_iterator childrenEnd() const { return theNodes.end(); }

  reverse_iterator childrenRBegin() { return theNodes.rbegin(); }

  const_reverse_iterator childrenRBegin() const { return theNodes.rbegin(); }

  reverse_iterator childrenREnd() { return theNodes.rend() - theNumAttrs; }

  const_reverse_iterator childrenREnd() const { return theNodes.rend() - theNumAttrs; }

  XmlNode* getChild(csize i) const 
  {
    XmlNode* child = theNodes[theNumAttrs + i];

    if (child->isConnectorNode())
      return static_cast<ConnectorNode*>(child)->getNode();

    return child;
  }

  XmlNode* getChild(const_iterator& ite) const
  {
    if ((*ite)->isConnectorNode())
      return static_cast<ConnectorNode*>(*ite)->getNode();

    return *ite;
  }

  csize numAttrs() const { return theNumAttrs; }

  iterator attrsBegin() { return theNodes.begin(); }

  const_iterator attrsBegin() const { return theNodes.begin(); }

  iterator attrsEnd() { return theNodes.begin() + theNumAttrs; }

  const_iterator attrsEnd() const { return theNodes.begin() + theNumAttrs; }

  AttributeNode* getAttr(csize i) const
  {
    XmlNode* attr = theNodes[i];

    if (attr && attr->isConnectorNode())
    {
      return reinterpret_cast<AttributeNode*>
             (static_cast<ConnectorNode*>(attr)->getNode());
    }
    return reinterpret_cast<AttributeNode*>(attr);
  }

  AttributeNode* getAttr(const_iterator& ite) const
  {
    if ((*ite) && (*ite)->isConnectorNode())
    {
      return reinterpret_cast<AttributeNode*>
             (static_cast<ConnectorNode*>(*ite)->getNode());
    }
    return reinterpret_cast<AttributeNode*>(*ite);
  }

  void deleteChild(UpdDelete& upd);

  void restoreChild(UpdDelete& upd);

  void insertChildren(UpdInsertChildren& upd, csize pos);

  void undoInsertChildren(UpdInsertChildren& upd);

  void replaceChild(UpdReplaceChild& upd);

  void restoreChild(UpdReplaceChild& upd);

  NsBindingsContext* getNsContext() const { return theNsContext.getp(); }

  void finalizeNode();

  virtual void unregisterReferencesToDeletedSubtree();

protected:
  csize findChild(const XmlNode* child) const;

  void insertChild(XmlNode* child, csize pos);

  void removeChild(csize pos);

  csize removeChild(XmlNode* child);

  void undoAttaches(UpdatePrimitive& upd, csize numApplied);

  void removeConnector(csize pos);

  csize findAttr(XmlNode* attr) const;

  void insertAttr(XmlNode* child, csize pos);

  void removeAttr(csize pos);

  csize removeAttr(XmlNode* attr);

  const NodeLabel* getFirstChildLabelAfter(csize pos) const;

  const NodeLabel* getFirstChildLabelBefore(csize pos) const;

  virtual void swap(Item* anotherItem);
};


/*******************************************************************************

********************************************************************************/
class DocumentNode : public InternalNode
{
  friend class NodeFactory;

protected:
  zstring  theBaseUri;
  zstring  theDocUri;

protected:
  DocumentNode(
      XmlTree* tree,
      const zstring& baseUri,
      const zstring& docUri);

  DocumentNode();

public:
  //
  // Item methods
  //

  size_t alloc_size() const;
  size_t dynamic_size() const;

  store::Item* getType() const;

  void getDocumentURI(zstring& uri) const { uri = theDocUri; }

  store::Iterator_t getChildren() const;

  void getTypedValue(store::Item_t& val, store::Iterator_t& iter) const;

  zstring getStringValue() const;

  void getStringValue2(zstring& val) const;

  void appendStringValue(zstring& buf) const;

  store::Item* getNodeName() const { return NULL; }

  bool isRecursive() const { return getTree()->isRecursive(); }

  zstring show() const;

  //
  // SimpleStore Methods
  //

  XmlNode* copyInternal(
        InternalNode* rootParent,
        InternalNode* parent,
        csize pos,
        const XmlNode* rootCopy,
        const store::CopyMode& copyMode) const;

  const zstring& getBaseUri() const { return theBaseUri; }

  void setBaseUri(const zstring& uri) { theBaseUri = uri; }

  void setDocUri(const zstring& uri) { theDocUri = uri; }

  virtual void swap(Item* anotherItem);

protected:
  void getBaseURIInternal(zstring& uri, bool& local) const;
};


/*******************************************************************************

********************************************************************************/
class ElementNode : public InternalNode
{
  friend class XmlNode;
  friend class AttributeNode;
  friend class FastXmlLoader;
  friend class DtdXmlLoader;
  friend class NodeFactory;
  friend class UpdSetElementType;
  friend class UpdReplaceContent;

protected:
  store::Item_t    theName;
#ifdef EMBEDED_TYPE
  store::Item_t    theTypeName;
#endif

protected:

  ElementNode(
        store::Item_t& nodeName,
        csize numBindings,
        csize numAttributes);

  ElementNode(
        XmlTree*                  tree,
        InternalNode*             parent,
        bool                      append,
        csize                     pos,
        store::Item_t&            nodeName,
        store::Item_t&            typeName,
        bool                      haveTypedValue,
        bool                      haveEmptyValue,
        bool                      isInSubstGroup,
        const store::NsBindings*  localBindings,
        zstring&                  baseUri);

  ElementNode() {}

public:
  //
  // Item methods
  //
  void finalizeNode();

  size_t alloc_size() const;

  size_t dynamic_size() const;

  store::Item* getNodeName() const { return theName.getp(); }

  store::Item* getType() const;

  void getTypedValue(store::Item_t& val, store::Iterator_t& iter) const;

  bool haveSimpleContent() const 
  {
    TextNode* node;
    return haveTypedTypedValue(node);
  }

  bool isId() const;

  bool isIdRefs() const;

  zstring getStringValue() const;

  void getStringValue2(zstring& val) const;

  void appendStringValue(zstring& buf) const;

  bool getNilled() const;

  store::Iterator_t getAttributes() const;

  store::Iterator_t getChildren() const;

  void getNamespaceBindings(
      store::NsBindings& bindings,
      store::StoreConsts::NsScoping scope = store::StoreConsts::ALL_BINDINGS) const;

  bool isInSubstitutionGroup() const { return (theFlags & IsInSubstGroup) != 0; }

  zstring show() const;

  //
  // SimpleStore Methods
  //

  bool haveBaseUri() const      { return (theFlags & HaveBaseUri) != 0; }
  void setHaveBaseUri()         { theFlags |= HaveBaseUri; }
  void resetHaveBaseUri()       { theFlags &= ~HaveBaseUri; }

  void setHaveTypedValue()      { theFlags |= HaveTypedValue; }
  void resetHaveTypedValue()    { theFlags &= ~HaveTypedValue; }
  bool haveTypedValue() const   { return (theFlags & HaveTypedValue) != 0; }

  void setHaveEmptyTypedValue()      { theFlags |= HaveEmptyTypedValue; }
  void resetHaveEmptyTypedValue()    { theFlags &= ~HaveEmptyTypedValue; }
  bool haveEmptyTypedValue() const   { return (theFlags & HaveEmptyTypedValue) != 0; }

  bool haveEmptyContentValue() const { return (theFlags & HaveEmptyContentValue) != 0; }

  void setEmptyContentTypedValue(store::Item_t& value);

  bool getEmptyContentTypedValue(store::Item_t& val) const;

  bool haveTypedTypedValue(TextNode*&) const;

  TextNode* getUniqueTextChild() const;

  void setInSubstGroup() { theFlags |= IsInSubstGroup; }

  void resetInSubstGroup() { theFlags &= ~IsInSubstGroup; }

  void setNilled() { theFlags |= IsNilled; }

  void resetNilled() { theFlags &= ~IsNilled; }

#ifndef EMBEDED_TYPE
  void assertInvariants() const;
  bool haveType() const { return (theFlags & HaveType) != 0; }
  void setHaveType() { theFlags |= HaveType; }
  void resetHaveType() { theFlags &= ~HaveType; }
#endif

  bool isRecursive() const { return (theFlags & IsRecursive) != 0; }

  void resetRecursive() { theFlags &= ~IsRecursive; }

  void setRecursive()
  {
    theFlags |= IsRecursive;
    getTree()->setRecursive();
  }

  bool haveLocalBindings() const
  {
    return (theFlags & HaveLocalBindings) != 0;
  }

  void setNsContext(NsBindingsContext* ctx);

  bool findBinding(const zstring& prefix, zstring& nsuri) const;

  const store::NsBindings& getLocalBindings() const;

  void addLocalBinding(const zstring& prefix, const zstring& ns);

  void removeLocalBinding(const zstring& prefix, const zstring& ns);

  bool addBindingForQName(store::Item_t& qname, bool isAttr, bool replacePrefix);

  void addBindingForQName2(const store::Item* qname);

  void addBindingForNSNode(const zstring& prefix, const zstring& ns);

  void checkNamespaceConflict(const store::Item* qname, const QueryLoc* loc) const;

  void uninheritBinding(NsBindingsContext* rootNSCtx, const zstring& prefix);

  void checkUniqueAttr(const store::Item* attrName) const;

  void checkUniqueAttrs() const;

  XmlNode* copyInternal(
      InternalNode* rootParent,
      InternalNode* parent,
      csize pos,
      const XmlNode* rootCopy,
      const store::CopyMode& copymode) const;


  void insertAttributes(UpdInsertAttributes& upd);

  void undoInsertAttributes(UpdInsertAttributes& upd);

  void replaceAttribute(UpdReplaceAttribute& upd);

  void restoreAttribute(UpdReplaceAttribute& upd);

  void replaceContent(UpdReplaceElemContent& upd);

  void replaceChildrenWithText(UpdReplaceElemContent& upd);

  void restoreContent(UpdReplaceElemContent& upd);

  void replaceName(UpdRenameElem& upd);

  void restoreName(UpdRenameElem& upd);

  virtual void swap(Item* anotherItem);

protected:
  void setType(store::Item_t& type);

  void getBaseURIInternal(zstring& uri, bool& local) const;

  void addBaseUriProperty(zstring& absUri, zstring& relUri);

  void adjustBaseUriProperty(
        AttributeNode* attr,
        zstring& absUri,
        zstring& relUri);

  static void resolveBaseUri(
        zstring& absUri,
        zstring& relUri,
        store::Item_t& typedValue);

private:
  //disable default copy constructor
  ElementNode(const ElementNode& src);
};


/*******************************************************************************

********************************************************************************/
class AttributeNode : public LabeledNode
{
  friend class XmlNode;
  friend class ElementNode;
  friend class FastXmlLoader;
  friend class DtdXmlLoader;
  friend class UpdSetAttributeType;
  friend class NodeFactory;

protected:
  store::Item_t   theName;
#ifdef EMBEDED_TYPE
  store::Item_t   theTypeName;
#endif
  store::Item_t   theTypedValue;

protected:
  AttributeNode(store::Item_t&  attrName);

  AttributeNode(
        XmlTree* tree,
        ElementNode* parent,
        bool append,
        csize pos,
        store::Item_t& attrName,
        store::Item_t& typeName,
        store::Item_t& typedValue,
        bool isListValue,
        bool hidden);

  AttributeNode() {}

public:
  //
  // Item methods
  //

  size_t alloc_size() const;
  size_t dynamic_size() const;

  store::Item* getNodeName() const { return theName.getp(); }

  store::Item* getType() const;

  void setTypedValue(store::Item_t& val);

  void getTypedValue(store::Item_t& val, store::Iterator_t& iter) const;

  zstring getStringValue() const;

  void getStringValue2(zstring& val) const;

  void appendStringValue(zstring& buf) const;

  bool isId() const;

  bool isIdRefs() const;

  zstring show() const;

  //
  // SimpleStore Methods
  //

  XmlNode* copyInternal(
        InternalNode* rootParent,
        InternalNode* parent,
        csize pos,
        const XmlNode* rootCopy,
        const store::CopyMode& copymode) const;

  bool haveListValue() const  { return (theFlags & HaveListValue) != 0; }
  void resetHaveListValue()   { theFlags &= ~HaveListValue; }
  void setHaveListValue()     { theFlags |= HaveListValue; }

  bool isHidden() const       { return (theFlags & IsHidden) != 0; }
  void setHidden()            { theFlags |= IsHidden; }

  bool isBaseUri() const      { return (theFlags & IsBaseUri) != 0; }

#ifndef EMBEDED_TYPE
  void assertInvariants() const;
  bool haveType() const       { return (theFlags & HaveType) != 0; }
  void setHaveType()          { theFlags |= HaveType; }
  void resetHaveType()        { theFlags &= ~HaveType; }
#endif

  void replaceValue(UpdReplaceAttrValue& upd);

  void restoreValue(UpdReplaceAttrValue& upd);

  void replaceName(UpdRenameAttr& upd);

  void restoreName(UpdRenameAttr& upd);

  // override here returning false because following-sibling axes is empty
  // for attribute nodes
  virtual bool
  isFollowingSibling(const store::Item_t&) const { return false; }

  // override here returning false because preceding-sibling axes is empty
  // for attribute nodes
  virtual bool
  isPrecedingSibling(const store::Item_t&) const { return false; }

#ifndef ZORBA_NO_FULL_TEXT
  FTTokenIterator_t getTokens( TokenizerProvider const&, Tokenizer::State&,
                               locale::iso639_1::type,
                               bool wildcards = false ) const;
#endif /* ZORBA_NO_FULL_TEXT */

  virtual void swap(Item* anotherItem);

protected:
  void setType(store::Item_t& type);

  ItemVector& getValueVector()
  {
    return *reinterpret_cast<ItemVector*>(theTypedValue.getp());
  }

  const ItemVector& getValueVector() const
  {
    return *reinterpret_cast<ItemVector*>(theTypedValue.getp());
  }
  
  store::Iterator_t getChildren() const;
};


/*******************************************************************************

********************************************************************************/
#ifdef TEXT_ORDPATH
class TextNode : public LabeledNode {
  typedef LabeledNode base_type;
#else
class TextNode : public XmlNode {
  typedef XmlNode base_type;
#endif
  friend class XmlNode;
  friend class InternalNode;
  friend class DocumentDagNode;
  friend class ElementNode;
  friend class BasicItemFactory;
  friend class FastXmlLoader;
  friend class DtdXmlLoader;
  friend class UpdInsertChildren;
  friend class UpdSetElementType;
  friend class NodeFactory;
  friend class CollectionPul;

protected:
  TextNodeContent theContent;

protected:
  TextNode(zstring& content);

  TextNode(
        XmlTree* tree,
        InternalNode* parent,
        bool append,
        csize pos,
        zstring& content);

  TextNode(
        InternalNode*  parent,
        store::Item_t& content,
        bool           isListValue);

  TextNode() {}

public:
  virtual ~TextNode()
  {
    if (isTyped())
    {
      theContent.setValue(NULL);
    }
    else
    {
      theContent.destroyText();
    }
  }

  //
  // Item methods
  //

  size_t alloc_size() const;
  size_t dynamic_size() const;

  store::Item* getType() const;

  void getTypedValue(store::Item_t& val, store::Iterator_t& iter) const;

  zstring getStringValue() const;

  void getStringValue2(zstring& val) const;

  void appendStringValue(zstring& buf) const;

  store::Item* getNodeName() const { return NULL; }

  zstring show() const;

  //
  // SimpleStore Methods
  //

  XmlNode* copyInternal(
        InternalNode* rootParent,
        InternalNode* parent,
        csize pos,
        const XmlNode* rootCopy,
        const store::CopyMode& copymode) const;

#ifndef TEXT_ORDPATH
  void getLabel(NodeLabel& label) const;
#endif

  bool isTyped() const;

  void setTypedValue(store::Item_t& value);

  void revertToTextContent();

  bool haveListValue() const { return (theFlags & HaveListValue) != 0; }

  void resetHaveListValue()  { theFlags &= ~HaveListValue; }

  void setHaveListValue()    { theFlags |= HaveListValue; }

  bool isIdInternal() const;

  bool isIdRefsInternal() const;

  void replaceValue(UpdReplaceTextValue& upd);

  void restoreValue(UpdReplaceTextValue& upd);

#ifndef TEXT_ORDPATH
  virtual bool
  isAncestor(const store::Item_t&) const;

  virtual bool
  isFollowingSibling(const store::Item_t&) const;

  virtual bool
  isFollowing(const store::Item_t&) const;

  virtual bool
  isDescendant(const store::Item_t&) const;

  virtual bool
  isPrecedingSibling(const store::Item_t&) const;

  virtual bool
  isPreceding(const store::Item_t&) const;

  virtual bool
  isChild(const store::Item_t&) const;

  virtual bool
  isParent(const store::Item_t&) const;

  virtual store::Item_t
  getLevel() const;

  virtual store::Item_t
  leastCommonAncestor(const store::Item_t&) const;
#endif
  
  virtual void swap(Item* anotherItem);

protected:
  const zstring& getText() const { return theContent.getText(); }

  void setText(zstring& text) { theContent.setText(text); }

  void destroyText() { theContent.destroyText(); }

  store::Item* getValue() const { return theContent.getValue(); }

  void setValue(store::Item_t& val) { theContent.setValue(val); }

  void setValue(store::Item* val) { theContent.setValue(val); }
  
  store::Iterator_t getChildren() const;
};


/*******************************************************************************

********************************************************************************/
class PiNode : public LabeledNode
{
  friend class XmlNode;
  friend class FastXmlLoader;
  friend class DtdXmlLoader;
  friend class NodeFactory;

protected:
  zstring        theTarget;
  zstring        theContent;

  store::Item_t  theName;

protected:
  PiNode(zstring& target, zstring& content);

  PiNode(
        XmlTree* tree,
        InternalNode* parent,
        bool append,
        csize pos,
        zstring& target,
        zstring& content);

  PiNode() {}

public:
  size_t alloc_size() const;
  size_t dynamic_size() const;

  XmlNode* copyInternal(
        InternalNode* rootParent,
        InternalNode* parent,
        csize pos,
        const XmlNode* rootCopy,
        const store::CopyMode& copymode) const;

  store::Item* getType() const;

  void getTypedValue(store::Item_t& val, store::Iterator_t& iter) const;

  zstring getStringValue() const { return theContent; }

  void getStringValue2(zstring& val) const { val = theContent; }

  void appendStringValue(zstring& buf) const { buf += theContent; }

  store::Item* getNodeName() const { return theName.getp(); }

  const zstring& getTarget() const { return theTarget; }

  zstring show() const;

  void replaceValue(UpdReplacePiValue& upd);

  void restoreValue(UpdReplacePiValue& upd);

  void replaceName(UpdRenamePi& upd);

  void restoreName(UpdRenamePi& upd);
  
  store::Iterator_t getChildren() const;

  virtual void swap(Item* anotherItem);

};


/*******************************************************************************

********************************************************************************/
class CommentNode : public LabeledNode
{
  friend class XmlNode;
  friend class FastXmlLoader;
  friend class DtdXmlLoader;
  friend class NodeFactory;

protected:
  zstring theContent;

protected:
  CommentNode(zstring& content);

  CommentNode(
        XmlTree* tree,
        InternalNode* parent,
        bool append,
        csize pos,
        zstring& content);

  CommentNode() {}

public:
  size_t alloc_size() const;
  size_t dynamic_size() const;

  XmlNode* copyInternal(
        InternalNode* rootParent,
        InternalNode* parent,
        csize pos,
        const XmlNode* rootCopy,
        const store::CopyMode& copymode) const;

  store::Item* getType() const;

  void getTypedValue(store::Item_t& val, store::Iterator_t& iter) const;

  zstring getStringValue() const { return theContent; }

  void getStringValue2(zstring& val) const { val = theContent; }

  void appendStringValue(zstring& buf) const { buf += theContent; }

  store::Item* getNodeName() const { return NULL; }

  zstring show() const;

  void replaceValue(UpdReplaceCommentValue& upd);

  void restoreValue(UpdReplaceCommentValue& upd);
  
  store::Iterator_t getChildren() const;

  virtual void swap(Item* anotherItem);
};


/*******************************************************************************

********************************************************************************/
class NamespaceNode : public XmlNode
{
  friend class XmlNode;
  friend class NodeFactory;

protected:
  zstring  thePrefix;
  zstring  theUri;

protected:
  NamespaceNode(XmlTree* tree, zstring& prefix, zstring& uri);

public:
  XmlNode* copyInternal(
        InternalNode* rootParent,
        InternalNode* parent,
        csize pos,
        const XmlNode* rootCopy,
        const store::CopyMode& copymode) const;

  zstring getNamespacePrefix() const { return thePrefix; }

  zstring getNamespaceUri() const { return theUri; }

  store::Item* getType() const { return NULL; }

  void getTypedValue(store::Item_t& val, store::Iterator_t& iter) const;

  zstring getStringValue() const { return theUri; }

  void getStringValue2(zstring& val) const { val = theUri; }

  void appendStringValue(zstring& buf) const { buf += theUri; }

  store::Item* getNodeName() const;

  store::Iterator_t getChildren() const;

  zstring show() const;
};


#ifdef TEXT_ORDPATH
/*******************************************************************************
  Do a doc-order comparison of "this" nodes and the "other" node. Return -1 if
  this < other, 0, if this == other, or 1 if this > other.
********************************************************************************/
inline long XmlNode::compare2(const XmlNode* other) const
{
  if (this == other)
    return 0;

  ulong col1 = this->getCollectionId();
  ulong col2 = other->getCollectionId();

  if (col1 < col2)
    return -1;

  if (col1 == col2)
  {
    if (col1 == 0)
    {
      TreeId tree1 = this->getTree()->getTreeId();
      TreeId tree2 = other->getTree()->getTreeId();

      if (tree1 < tree2)
        return -1;

      const LabeledNode* ordThis = static_cast<const LabeledNode*>(this);
      const LabeledNode* ordOther = static_cast<const LabeledNode*>(other);

      if (tree1 == tree2 && ordThis->getLabel() < ordOther->getLabel())
        return -1;
    }
    else
    {
      csize pos1 = this->getTree()->getPosition();
      csize pos2 = other->getTree()->getPosition();

      if (pos1 < pos2)
        return -1;

      const LabeledNode* ordThis = static_cast<const LabeledNode*>(this);
      const LabeledNode* ordOther = static_cast<const LabeledNode*>(other);

      if (pos1 == pos2 && ordThis->getLabel() < ordOther->getLabel())
        return -1;
    }
  }

  return 1;
}
#else
/*******************************************************************************
  Do a doc-order comparison of "this" nodes and the "other" node. Return -1 if
  this < other, 0, if this == other, or 1 if this > other.
********************************************************************************/
inline long XmlNode::compare2(const XmlNode* other) const
{
  if (this == other)
    return 0;

  ulong col1 = this->getCollectionId();
  ulong col2 = other->getCollectionId();

  if (col1 < col2)
    return -1;

  if (col1 == col2)
  {
    if (col1 == 0)
    {
      const TreeId& tree1 = this->getTree()->getTreeId();
      const TreeId& tree2 = other->getTree()->getTreeId();

      if (tree1 < tree2)
        return -1;

      if (tree1 == tree2)
        return compareInSameTree(this, other);
    }
    else
    {
      csize pos1 = this->getTree()->getPosition();
      csize pos2 = other->getTree()->getPosition();

      if (pos1 < pos2)
        return -1;

      if (pos1 == pos2)
        return compareInSameTree(this, other);
    }
  }

  return 1;
}
#endif // TEXT_ORDPATH


#ifndef ZORBA_NO_FULL_TEXT
/**
 * An %XmlNodeTokenizerCallback is-a Tokenizer::Callback for tokenizing XML
 * nodes.
 */
class XmlNodeTokenizerCallback : public Tokenizer::Callback
{
public:
  typedef FTTokenStore::container_type container_type;

  XmlNodeTokenizerCallback( FTTokenStore &token_store );
  XmlNodeTokenizerCallback( container_type &tokens );

  // inherited
  void item( Item const&, bool );
  void token( char const *utf8_s, size_type utf8_len, locale::iso639_1::type,
              size_type pos, size_type sent, size_type para, Item const* );
private:
  typedef std::stack<store::Item const*> item_stack_t;
  typedef std::stack<FTTokenStore::size_type> range_begin_stack_t;

  store::Item const* get_item() const { return item_stack_.top(); }
  void push_item( store::Item const *item ) { item_stack_.push( item ); }
  void pop_item() { item_stack_.pop(); }

  FTTokenStore *token_store_;
  container_type &tokens_;
  item_stack_t item_stack_;
  range_begin_stack_t range_stack_;
};
#endif /* ZORBA_NO_FULL_TEXT */


} // namespace store
} // namespace zorba
#endif /* ZORBA_SIMPLE_STORE_NODE_ITEMS */
/*
 * Local variables:
 * mode: c++
 * End:
 */
/* vim:set et sw=2 ts=2: */
