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

#include "api/xqueryimpl.h"

#include <vector>
#include <sstream>
#include <algorithm>
#include "zorbatypes/schema_types.h"

#include <zorba/audit_scoped.h>
#include <zorba/diagnostic_handler.h>
#include <zorba/diagnostic_list.h>
#include <zorba/error.h>
#include <zorba/internal/unique_ptr.h>
#include <zorba/module_info.h>
#include <zorba/properties.h>
#include <zorba/sax2.h>


#include "diagnostics/xquery_diagnostics.h"
#include "zorbatypes/URI.h"
#include "zorbatypes/zstring.h"
#include "zorbautils/lock.h"

#include "system/globalenv.h"

#include "api/staticcontextimpl.h"
#include "api/dynamiccontextimpl.h"
#include "api/item_iter_query_result.h"
#include "api/unmarshaller.h"
#include "api/serialization/serializer.h"
#include "api/serialization/serializable.h"
#include "api/zorbaimpl.h"
#include "api/serializerimpl.h"
#include "api/auditimpl.h"
#include "api/staticcollectionmanagerimpl.h"
#include "api/item_iter_vector.h"

#include "context/static_context.h"
#include "context/dynamic_context.h"

#include "types/root_typemanager.h"

#include "compiler/api/compiler_api.h"
#include "compiler/api/compilercb.h"

#include "runtime/base/plan_iterator.h"
#include "runtime/api/plan_wrapper.h"
#include "runtime/visitors/iterprinter.h"
#include "runtime/visitors/printer_visitor_api.h"
#include "runtime/util/flowctl_exception.h"

#include "store/api/temp_seq.h"
#include "store/api/item.h"
#include "store/api/store.h"
#include "store/api/item_factory.h"

#include "zorbaserialization/bin_archiver.h"
#include "zorbaserialization/class_serializer.h"
#include "zorbaserialization/serialize_zorba_types.h"

#ifdef ZORBA_WITH_DEBUGGER
#include "debugger/debugger_server.h"
#include "debugger/debugger_commons.h"
#endif

namespace zorba
{


// After the query was closed, its default diagnostic handler is gone: the
// error goes to the caller.
#define QUERY_CATCH                                                 \
  catch (ZorbaException const& e)                                   \
  {                                                                 \
    if (theDiagnosticHandler == NULL)                               \
      throw;                                                        \
    ZorbaImpl::notifyError(theDiagnosticHandler, e);                \
  }                                                                 \
  catch (FlowCtlException&)                                         \
  {                                                                 \
    if (theDiagnosticHandler == NULL)                               \
      throw;                                                        \
    ZorbaImpl::notifyError(theDiagnosticHandler, "User interrupt"); \
  }                                                                 \
  catch (std::exception const& e)                                   \
  {                                                                 \
    if (theDiagnosticHandler == NULL)                               \
      throw;                                                        \
    ZorbaImpl::notifyError(theDiagnosticHandler, e.what());         \
  }                                                                 \
  catch (...)                                                       \
  {                                                                 \
    if (theDiagnosticHandler == NULL)                               \
      throw;                                                        \
    ZorbaImpl::notifyError(theDiagnosticHandler);                   \
  }                                                                 \
                                                                    \
  notifyAllWarnings();


SERIALIZABLE_CLASS_VERSIONS_2(XQueryImpl::PlanProxy, TYPE_PLAN_PROXY)

SERIALIZABLE_CLASS_VERSIONS(XQueryImpl)

XQueryImpl::XQueryImpl(::zorba::serialization::Archiver& ar)
  :
  ::zorba::serialization::SerializeBaseClass(),
  theCollMgr(0)
{
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::PlanProxy::serialize(::zorba::serialization::Archiver& ar)
{
  ar & theRootIter;
}


/*******************************************************************************

********************************************************************************/
XQueryImpl::PlanProxy::PlanProxy(PlanIter_t& root)
  :
  theRootIter(root.getp())
{
}


/*******************************************************************************

********************************************************************************/
XQueryImpl::XQueryImpl()
  :
  theStaticContext(0),
  theStaticContextWrapper(0),
  theDynamicContext(0),
  theDynamicContextWrapper(0),
  theResultIterator(NULL),
  theExecuting(false),
  theIsClosed(false),
  theUserDiagnosticHandler(false),
  theSAX2Handler(0),
  theDocLoadingUserTime(0.0),
  theDocLoadingTime(0.0),
#ifdef ZORBA_WITH_DEBUGGER
  theIsDebugMode(false),
#endif
  theCollMgr(0)
{
  // TODO ideally, we will have to move the error handler into the error manager
  //      however, this is not possible yet because not all components of the system
  //      have a control block available.
  //      That is also the reason why we need static function in the error manager
  //      those should also go away and errors should be fired from the error manager
  //      into the error handler
  // If an allocation fails, what was made before is freed: the destructor does
  // not run for a constructor that throws.
  theDiagnosticHandler = NULL;
  theXQueryDiagnostics = NULL;
  theCompilerCB = NULL;
  try
  {
    theDiagnosticHandler = new DiagnosticHandler();
    theXQueryDiagnostics = new XQueryDiagnostics();

    theCompilerCB = new CompilerCB(theXQueryDiagnostics);

    theResources = new QueryResources();
    theCompilerCB->theResources = theResources.getp();

    theDynamicContext = new dynamic_context();
  }
  catch (...)
  {
    theResources = NULL;
    delete theCompilerCB;
    delete theXQueryDiagnostics;
    delete theDiagnosticHandler;
    throw;
  }
}


/*******************************************************************************

********************************************************************************/
XQueryImpl::~XQueryImpl()
{
  // A closed query may outlive the engine, and close() takes the store lock.
  if (!theIsClosed)
    close();
}


/*******************************************************************************
  Always called while holding theMutex
********************************************************************************/
void XQueryImpl::serialize(::zorba::serialization::Archiver& ar)
{
  // static stuff
  ar & theFileName;

  if (!ar.is_serializing_out())
  {
    delete theCompilerCB;
    theCompilerCB = NULL;
  }

  ar & theCompilerCB;

  ar & thePlanProxy;

  ar & theStaticContext;

  if (!ar.is_serializing_out())
  {
    theDynamicContextWrapper = NULL;
    theStaticContextWrapper = NULL;

    theResultIterator = NULL;

    theExecuting = false;
    theIsClosed = false;

    theCompilerCB->theXQueryDiagnostics = theXQueryDiagnostics;

    if (!theResources)
      theResources = new QueryResources();
    theCompilerCB->theResources = theResources.getp();
  }

#ifdef ZORBA_WITH_DEBUGGER
  ar & theIsDebugMode;
#endif
}


/*******************************************************************************
  Set the filename
********************************************************************************/
void XQueryImpl::setFileName(const String& aFileName)
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  theFileName = Unmarshaller::getInternalString(aFileName);
}


/*******************************************************************************
  Get the filename
********************************************************************************/
String XQueryImpl::getFileName()
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  return Unmarshaller::newString(theFileName);
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::setTimeout(long aTimeout /* = -1 */)
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  // Read by PlanState::initLimits when the query is executed: a value >= 0
  // replaces the security policy timeout (0 = none), -1 restores it.
  theCompilerCB->theHaveTimeout = aTimeout >= 0;
  theCompilerCB->theTimeout = aTimeout >= 0 ? static_cast<uint32_t>(aTimeout) : 0;
}


/*******************************************************************************

********************************************************************************/
double XQueryImpl::getDocLoadingUserTime() const
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  return theDocLoadingUserTime;
}


double XQueryImpl::getDocLoadingTime() const
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  return theDocLoadingTime;
}


#ifdef ZORBA_WITH_DEBUGGER
/*******************************************************************************

********************************************************************************/
void XQueryImpl::setDebugMode( bool aDebugMode )
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  //check if the query is not compiled already
  checkNotCompiled();
  theIsDebugMode = aDebugMode;
}


bool XQueryImpl::isDebugMode() const
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  return theIsDebugMode;
}
#endif


/*******************************************************************************
  Make the given user-provided error handler the error handler of this query
********************************************************************************/
void XQueryImpl::registerDiagnosticHandler(DiagnosticHandler* aDiagnosticHandler)
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkNotExecuting();

    assert(theDiagnosticHandler);
    if ( ! theUserDiagnosticHandler )
    {
      delete theDiagnosticHandler;
    }

    theDiagnosticHandler = aDiagnosticHandler;
    theUserDiagnosticHandler = true;

    if (theCollMgr)
    {
      theCollMgr->registerDiagnosticHandler(theDiagnosticHandler);
    }
  }
  QUERY_CATCH
}


/*******************************************************************************
  Returns NULL if no user DiagnosticHandler is registered
********************************************************************************/
DiagnosticHandler* XQueryImpl::getRegisteredDiagnosticHandler()
{
  DiagnosticHandler* result = NULL;

  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();

    if (theUserDiagnosticHandler)
      result = theDiagnosticHandler;
  }
  QUERY_CATCH
  return result;
}


/*******************************************************************************
  Returns NULL if no user DiagnosticHandler is registered
********************************************************************************/
DiagnosticHandler* XQueryImpl::getRegisteredDiagnosticHandlerNoSync()
{
  DiagnosticHandler* result = NULL;

  try
  {
    checkNotClosed();

    if (theUserDiagnosticHandler)
      result = theDiagnosticHandler;
  }
  QUERY_CATCH
  return result;
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::resetDiagnosticHandler()
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkNotExecuting();

    assert (theDiagnosticHandler);

    if ( ! theUserDiagnosticHandler )
      return;

    theDiagnosticHandler = new DiagnosticHandler();
    theUserDiagnosticHandler = false;
  }
  QUERY_CATCH
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::compile(const String& aQuery)
{
  Zorba_CompilerHints_t lHints;
  return compile(aQuery, lHints);
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::compile(const String& aQuery, const Zorba_CompilerHints_t& aHints)
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(), Lock::READ);)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkNotCompiled();

    std::istringstream lQueryStream(aQuery.c_str());

    // 0 is reserved as an invalid var id, and 1 is taken by the context item
    // in the main module.
    ulong nextVarId = dynamic_context::MAX_IDVARS_RESERVED;

    doCompile(lQueryStream, aHints, true, nextVarId);
  }
  QUERY_CATCH
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::compile(
    std::istream& aQuery,
    const Zorba_CompilerHints_t& aHints)
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(), Lock::READ);)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkNotCompiled();

    // 0 is reserved as an invalid var id, and 1 is taken by the context item
    // in the main module.
    ulong nextVarId = dynamic_context::MAX_IDVARS_RESERVED;

    doCompile(aQuery, aHints, true, nextVarId);
  }
  QUERY_CATCH
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::compile(
    const String& aQuery,
    const StaticContext_t& aStaticContext,
    const Zorba_CompilerHints_t& aHints)
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(), Lock::READ);)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkNotCompiled();

    theStaticContext = Unmarshaller::getInternalStaticContext(aStaticContext);
    // Note: unless this is a load-prolog query, the doCompile method invoked
    // below will create a child sctx and set theStaticContext to that child.

    // If the static context, or an ancestor of it, results from loadProlog,
    // we need all the contexts that were created when compiling the
    // load-prolog query, and its init expr.
    StaticContextImpl* externalSctx =
    static_cast<StaticContextImpl*>(aStaticContext.get());

    ulong nextVarId = usePrologOf(externalSctx);

    std::istringstream lQueryStream(aQuery.c_str());

    /*
    std::cout << "Query    : " << std::hex << (ulong)this << std::endl
              << "ccb      : " << (ulong)theCompilerCB << std::endl
              << "em       : " << (ulong)theCompilerCB->theEM << std::endl
              << "app SCTX : " << (ulong)externalSctx << std::endl
              << "app sctx : " << (ulong)externalSctx->theCtx.getp() << std::endl;
    */

    doCompile(lQueryStream, aHints, true, nextVarId);
  }
  QUERY_CATCH
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::compile(
    std::istream& aQuery,
    const StaticContext_t& aStaticContext,
    const Zorba_CompilerHints_t& aHints)
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(), Lock::READ);)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkNotCompiled();

    theStaticContext = Unmarshaller::getInternalStaticContext(aStaticContext);

    // If the static context, or an ancestor of it, results from loadProlog,
    // we need all the contexts that were created when compiling the
    // load-prolog query, and its init expr.
    StaticContextImpl* externalSctx =
    static_cast<StaticContextImpl*>(aStaticContext.get());

    ulong nextVarId = usePrologOf(externalSctx);

    doCompile(aQuery, aHints, true, nextVarId);
  }
  QUERY_CATCH
}


/*******************************************************************************
  Makes the query being compiled against aSctx see the prolog loaded into
  aSctx, or else into the nearest ancestor of it that has one (if any): the
  sctxs created when compiling that prolog, and the expr that initializes its
  variables. Returns the id above which the query numbers its variables.
********************************************************************************/
ulong XQueryImpl::usePrologOf(StaticContextImpl const* aSctx)
{
  LoadedProlog const* lProlog = aSctx->theProlog->nearest();
  if (!lProlog)
    return dynamic_context::MAX_IDVARS_RESERVED;

  theCompilerCB->theSctxMap = lProlog->theCompilerCB->theSctxMap;
  theCompilerCB->thePrologInitExpr = lProlog->theInitExpr;
  return lProlog->theMaxVarId;
}


/*******************************************************************************
  Always called while holding the store lock in READ and theMutex.

  Compilation (compile() and loadProlog()) holds the store lock in READ: it
  runs expressions (constant folding), and the queries that URL resolvers run
  for its imports while holding the Xerces mutex then take the store lock
  recursively, so they never wait for it while holding that mutex.
********************************************************************************/
void XQueryImpl::doCompile(
    std::istream& aQuery,
    const Zorba_CompilerHints_t& aHints,
    bool fork_sctx,
    ulong& nextDynamicVarId)
{
  if ( ! theStaticContext )
  {
    // no context given => use the default one (i.e. a child of the root static context)
    theStaticContext = GENV.getRootStaticContext().create_child_context();

    theStaticContext->set_typemanager(new TypeManagerImpl(&GENV_TYPESYSTEM));
  }
  else if (fork_sctx)
  {
    // Compile in a child we own. The given context may be shared by queries
    // on other threads, so it is not changed: a query whose context has no
    // type manager of its own gets one in its child.
    theStaticContext->set_shared();
    bool const lOwnTypeManager =
      theStaticContext->get_local_typemanager() == NULL;
    theStaticContext = theStaticContext->create_child_context();
    if (lOwnTypeManager)
      theStaticContext->set_typemanager(new TypeManagerImpl(&GENV_TYPESYSTEM));
  }
  else if (theStaticContext->get_local_typemanager() == NULL)
  {
    // A load-prolog query compiles in the context it sets up.
    theStaticContext->set_typemanager(new TypeManagerImpl(&GENV_TYPESYSTEM));
  }

  //std::cout << "sctx     : " << theStaticContext << std::endl << std::endl;

  zstring url;
  URI::encode_file_URI(theFileName, url);

  theStaticContext->set_entity_retrieval_uri(url);

  theCompilerCB->theRootSctx = theStaticContext;
  int sctxid = (int)theCompilerCB->theSctxMap.size() + 1;
  (theCompilerCB->theSctxMap)[sctxid] = theStaticContext;

  // Set the compiler config.
  // If lib_module is set to true the query will be considered a library module
  theCompilerCB->theConfig.lib_module = aHints.lib_module;
  theCompilerCB->theConfig.for_serialization_only = aHints.for_serialization_only;

  CompilerCB::config::opt_level_t optLevel;
  if (aHints.opt_level == ZORBA_OPT_LEVEL_O0)
    optLevel = CompilerCB::config::O0;
  else if (aHints.opt_level == ZORBA_OPT_LEVEL_O2)
    optLevel = CompilerCB::config::O2;
  else
    optLevel = CompilerCB::config::O1;
  theCompilerCB->theConfig.opt_level = optLevel;

  XQueryCompiler lCompiler(theCompilerCB);

#ifdef ZORBA_WITH_DEBUGGER
  // if the debug mode is set, we force the gflwor, we set the query input stream
  if (theIsDebugMode)
  {
    theCompilerCB->theConfig.force_gflwor = true;
    theCompilerCB->theDebuggerCommons = new DebuggerCommons(theCompilerCB->theRootSctx);
    theCompilerCB->theConfig.opt_level = CompilerCB::config::O0;
  }
#endif

  PlanIter_t planRoot = lCompiler.compile(aQuery, theFileName, nextDynamicVarId);

  thePlanProxy = new PlanProxy(planRoot);
}


/*******************************************************************************
  This method is not part of the XQuery public API. Instead it is invoked from
  the StaticContextImpl::loadProlog() method, which is also the one that creates
  "this" XQuery obj.
********************************************************************************/
void XQueryImpl::loadProlog(
    const String& aQuery,
    const StaticContext_t& aStaticContext,
    const Zorba_CompilerHints_t& aHints)
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(), Lock::READ);)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkNotCompiled();

    theStaticContext = Unmarshaller::getInternalStaticContext(aStaticContext);

    zstring lQuery = Unmarshaller::getInternalString(aQuery);
    lQuery += "()";
    std::istringstream lQueryStream(lQuery.c_str());

    theCompilerCB->setLoadPrologQuery();

    StaticContextImpl* sctx = static_cast<StaticContextImpl*>(aStaticContext.get());

    // The prolog extends the one an ancestor of sctx loaded, if any.
    ulong nextVarId = usePrologOf(sctx);

    doCompile(lQueryStream, aHints, false, nextVarId);

    sctx->theProlog->theMaxVarId = nextVarId;
  }
  QUERY_CATCH
}


/*******************************************************************************
  Parse a query.
********************************************************************************/
void XQueryImpl::parse(std::istream& aQuery)
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkNotCompiled();

    if ( ! theStaticContext )
    {
      // no context given => use the default one (i.e. a child of the root sctx)
      theStaticContext = GENV.getRootStaticContext().create_child_context();
    }
    else
    {
      // otherwise create a child and we have ownership over that one
      theStaticContext = theStaticContext->create_child_context();
    }

    zstring url;
    URI::encode_file_URI(theFileName, url);

    theStaticContext->set_entity_retrieval_uri(url);

    theCompilerCB->theRootSctx = theStaticContext;

    XQueryCompiler lCompiler(theCompilerCB);
    lCompiler.parseOnly(aQuery, theFileName);
  }
  QUERY_CATCH
}

/*******************************************************************************
  A clone query shares its error handler and plan iterator tree with the original
  query. The static and dynamic context of a clone query is a child of a static
  and dynamic context of the orginal query.
********************************************************************************/
XQuery_t XQueryImpl::clone() const
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(), Lock::READ);)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();

    sealDeclaredFunctions();

    XQuery_t lXQuery(new XQueryImpl());

    XQueryImpl* clone = static_cast<XQueryImpl*>(lXQuery.get());

    clone->theFileName = theFileName;

    if (theUserDiagnosticHandler)
      clone->registerDiagnosticHandler(theDiagnosticHandler);

    clone->theStaticContext = theStaticContext->create_child_context();
    clone->theCompilerCB->theRootSctx = clone->theStaticContext;
    clone->theCompilerCB->theSctxMap = theCompilerCB->theSctxMap;

    int sctxid = (int)clone->theCompilerCB->theSctxMap.size() + 1;
    (clone->theCompilerCB->theSctxMap)[sctxid] = clone->theStaticContext;

    clone->thePlanProxy = thePlanProxy;

    // The shared plan points into the compiler state of the query that
    // compiled it (user_function objs, exprs, static contexts).
    clone->theOriginResources = (theOriginResources ? theOriginResources
                                                     : theResources);

    /*
    std::cout << "Clone Query : " << std::hex << (ulong)clone << std::endl
              << "Clone ccb   : " << (ulong)clone->theCompilerCB << std::endl
              << "Clone sctx  : " << (ulong)clone->theStaticContext.getp() << std::endl
              << "Clone em    : " << (ulong)clone->theCompilerCB->theEM << std::endl
              << std::endl << std::endl;
    */
    return lXQuery;
  }
  QUERY_CATCH
  return XQuery_t();
}


/*******************************************************************************

 ******************************************************************************/

void XQueryImpl::dispose( PlanWrapper_t const &plan ) {
  theExecuting = false;
  if (plan->isOpen())
  {
    if ( Properties::instance().getProfileFormat() != PROFILE_FORMAT_NONE )
      plan->profile();
    plan->close();
  }
}

/*******************************************************************************

********************************************************************************/
StaticCollectionManager*
XQueryImpl::getStaticCollectionManager() const
{
  checkNotClosed();
  checkCompiled();

  if (!theCollMgr)
  {
    std::vector<StaticCollectionManagerImpl*> lMgrs;

    Zorba* lZorba = Zorba::getInstance(0);
    ItemFactory* lFactory = lZorba->getItemFactory();

    for (CompilerCB::SctxMap::iterator lIter = theCompilerCB->theSctxMap.begin();
        lIter != theCompilerCB->theSctxMap.end();
         ++lIter)
    {
      // this object is only need to construct the StaticCollectionManagerImpl
      // but it's not used after the construction anymore
      std::unique_ptr<StaticContextImpl> lCtx =
          std::make_unique<StaticContextImpl>(lIter->second.getp(), theDiagnosticHandler);

      lMgrs.push_back(new StaticCollectionManagerImpl(lCtx.get(),
                                                      lFactory,
                                                      theDiagnosticHandler));
    }
    // transfer ownership over all managers to the set
    theCollMgr = new StaticCollectionManagerSetImpl(lMgrs);
  }
  return theCollMgr;
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::getExternalVariables(Iterator_t& aVarsIter) const
{
  try
  {
    checkNotClosed();
    checkCompiled();

    std::vector<VarInfo*> vars;

    CompilerCB::SctxMap::const_iterator ite = theCompilerCB->theSctxMap.begin();
    CompilerCB::SctxMap::const_iterator end = theCompilerCB->theSctxMap.end();

    for(; ite != end; ++ite)
    {
      ite->second.getp()->getVariables(vars, false, false, true);
    }

    // The variable maps are hashed by item pointer; report the variables in
    // declaration order so the result is the same on every run.
    std::stable_sort(vars.begin(), vars.end(),
                     [](VarInfo const* a, VarInfo const* b)
                     { return a->getSeq() < b->getSeq(); });
    
    std::vector<VarInfo*>::const_iterator varIte = vars.begin();
    std::vector<VarInfo*>::const_iterator varEnd = vars.end();
    std::vector<store::Item_t> extVars;
   
    for(; varIte != varEnd; ++varIte)
    {
      zstring varName = (*varIte)->getName()->getStringValue();

      if (varName == static_context::DOT_VAR_NAME ||
          varName == static_context::DOT_POS_VAR_NAME ||
          varName == static_context::DOT_SIZE_VAR_NAME)
        continue;

      extVars.push_back((*varIte)->getName());
    } 

   Iterator_t vIter = new VectorIterator(extVars, theDiagnosticHandler);

   aVarsIter = vIter;

  }
  QUERY_CATCH
}

/*******************************************************************************

********************************************************************************/
bool XQueryImpl::isBoundVariable(
    const String& aNamespace,
    const String& aLocalname) const
{
  try
  {
    checkNotClosed();
    checkCompiled();

    zstring& nameSpace = Unmarshaller::getInternalString(aNamespace);
    zstring& localName = Unmarshaller::getInternalString(aLocalname);

    store::Item_t qname;
    GENV_ITEMFACTORY->createQName(qname, nameSpace, zstring(), localName);
    
    VarInfo* var = NULL;

    CompilerCB::SctxMap& lMap = theCompilerCB->theSctxMap;
    CompilerCB::SctxMap::const_iterator ite = lMap.begin();
    CompilerCB::SctxMap::const_iterator end = lMap.end();

    for (; ite != end; ++ite)
    {
      var = ite->second->lookup_var(qname);
      
      if (var)
        break;
    }
    
    if (!var)
    {
      throw XQUERY_EXCEPTION(zerr::ZAPI0011_VARIABLE_NOT_DECLARED,
      ERROR_PARAMS(BUILD_STRING('{',
                                qname->getNamespace(),
                                '}',
                                qname->getLocalName())));
    }

    if (var->hasInitializer())
      return true;
    
    ulong varId = var->getId();

    if (theDynamicContext->is_set_variable(varId))
      return true;

    return false;
  }
  QUERY_CATCH
  return true;
}


/*******************************************************************************
  Give to the caller read-only access to the static context of the query
********************************************************************************/
const StaticContext* XQueryImpl::getStaticContext() const
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(), Lock::READ);)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();

    if (!theStaticContextWrapper)
    {
      sealDeclaredFunctions();
      theStaticContextWrapper = new StaticContextImpl(theStaticContext.getp(),
                                                      theDiagnosticHandler);
    }

    return theStaticContextWrapper;
  }
  QUERY_CATCH
  return 0;
}


/*******************************************************************************
  The application can compile queries against the static context of this query,
  or of a clone, that call any function the query declares, on several
  threads: they are all sealed (XQueryCompiler::sealDeclared()), under the
  store lock as a compilation. Always called while holding the store lock and
  theMutex.
********************************************************************************/
void XQueryImpl::sealDeclaredFunctions() const
{
  XQueryCompiler compiler(theCompilerCB);
  compiler.sealDeclared();
}


/*******************************************************************************
  Return true, iff the root expr of the query is an updating expr.
********************************************************************************/
bool XQueryImpl::isUpdating() const
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();

    return theCompilerCB->isUpdating();
  }
  QUERY_CATCH
  return false;
}


/*******************************************************************************
 Return true, if the root expr of the query is a sequential expr.
********************************************************************************/
bool XQueryImpl::isSequential() const
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();

    return theCompilerCB->isSequential();
  }
  QUERY_CATCH
  return false;
}


/*******************************************************************************
  Serialize the execution plan into the given output stream.
********************************************************************************/
bool XQueryImpl::saveExecutionPlan(std::ostream& os)
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();

    zorba::serialization::BinArchiver bin_ar(&os);

    serialize(bin_ar);
    bin_ar.serialize_out();

    return true;
  }
  catch (ZorbaException const& e)
  {
    if (theDiagnosticHandler == NULL)
      throw;
    ZorbaImpl::notifyError(theDiagnosticHandler, e);
  }
  catch (FlowCtlException const&)
  {
    if (theDiagnosticHandler == NULL)
      throw;
    ZorbaImpl::notifyError(theDiagnosticHandler, "User interrupt");
  }
  catch (std::exception const& e)
  {
    if (theDiagnosticHandler == NULL)
      throw;
    ZorbaImpl::notifyError(theDiagnosticHandler, e.what());
  }
  catch (...)
  {
    if (theDiagnosticHandler == NULL)
      throw;
    ZorbaImpl::notifyError(theDiagnosticHandler);
  }

  return false;
}


/*******************************************************************************

********************************************************************************/
bool XQueryImpl::loadExecutionPlan(std::istream& is, SerializationCallback* aCallback)
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkNotCompiled();

    try
    {
      // try the binary format first
      zorba::serialization::BinArchiver bin_ar(&is);
      bin_ar.setUserCallback(aCallback);
      serialize(bin_ar);
      bin_ar.finalize_input_serialization();
      return true;
    }
    catch(ZorbaException const &ex)
    {
      if ( ex.diagnostic() != zerr::ZCSE0011_INPUT_ARCHIVE_NOT_ZORBA_ARCHIVE )
        throw;
      //else go try xml archive reader
    }

#if 0
    is.seekg(0);

    zorba::serialization::XmlArchiver xmlar(&is);
    xmlar.setUserCallback(aCallback);
    serialize(xmlar);
    xmlar.finalize_input_serialization();
    return true;
#endif
  }
  QUERY_CATCH
  return false;
}


/*******************************************************************************
  Note: this method is allowed to be called while the query is executing.
  This is required to invoke external function that need access to the dynamic
  context.
********************************************************************************/
DynamicContext* XQueryImpl::getDynamicContext() const
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();

    if (!theDynamicContextWrapper)
      theDynamicContextWrapper = new DynamicContextImpl(this);

    return theDynamicContextWrapper;
  }
  QUERY_CATCH
  return 0;
}


/*******************************************************************************
  Set the SAX handler
********************************************************************************/
void XQueryImpl::registerSAXHandler(SAX2_ContentHandler * aSAXHandler)
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  theSAX2Handler = aSAXHandler;
}


/*******************************************************************************
  Execute the query with the given SAX handler
********************************************************************************/
void XQueryImpl::executeSAX(SAX2_ContentHandler * aSAXHandler)
{
  registerSAXHandler(aSAXHandler);
  executeSAX();
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::executeSAX()
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(),
                               executionLockModeBeforeLocking());)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();
    checkNotExecuting();

    if (theCompilerCB->isUpdating())
    {
      throw ZORBA_EXCEPTION( zerr::ZAPI0007_CANNOT_SERIALIZE_PUL );
    }

    theExecuting = true;

    serializer lSerializer(theXQueryDiagnostics);
    Zorba_SerializerOptions_t opt;
    SerializerImpl::setSerializationParameters(lSerializer, opt);

    PlanWrapper_t lPlan = generateWrapper();

    try
    {
      lPlan->open();

      if (theSAX2Handler != NULL)
      {
        lSerializer.serialize(lPlan.getp(), std::cerr, theSAX2Handler);
        std::cerr << std::endl;
      }
      else
      {
        store::Item_t item;
        while (lPlan->next(item)){};
      }
    }
    catch (...)
    {
      dispose( lPlan );
      throw;
    }

    dispose( lPlan );

    theDocLoadingUserTime = theDynamicContext->theDocLoadingUserTime;
    theDocLoadingTime = theDynamicContext->theDocLoadingTime;
  }
  QUERY_CATCH
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::execute(
    std::ostream& os,
    const Zorba_SerializerOptions_t* opt)
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(),
                               executionLockModeBeforeLocking());)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();
    checkNotExecuting();

    theExecuting = true;

    PlanWrapper_t lPlan = generateWrapper();

    try
    {
      lPlan->open();

      serialize(os, lPlan, opt);
    }
    catch (...)
    {
      dispose( lPlan );
      throw;
    }

    dispose( lPlan );

    theDocLoadingUserTime = theDynamicContext->theDocLoadingUserTime;
    theDocLoadingTime = theDynamicContext->theDocLoadingTime;
  }
  QUERY_CATCH
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::execute(
    std::ostream& aOutStream,
    itemHandler aCallbackFunction,
    void* aCallbackData,
    const Zorba_SerializerOptions_t* aSerOptions /*= NULL*/)
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(),
                               executionLockModeBeforeLocking());)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();
    checkNotExecuting();

    theExecuting = true;

    PlanWrapper_t lPlan = generateWrapper();

    try
    {
      lPlan->open();

      serialize(aOutStream, lPlan, aCallbackFunction, aCallbackData, aSerOptions);
    }
    catch (...)
    {
      dispose( lPlan );
      throw;
    }

    dispose( lPlan );

    theDocLoadingUserTime = theDynamicContext->theDocLoadingUserTime;
    theDocLoadingTime = theDynamicContext->theDocLoadingTime;
  }
  QUERY_CATCH
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::execute()
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(), Lock::WRITE);)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();
    checkNotExecuting();

    if (!theCompilerCB->isUpdating())
      throw ZORBA_EXCEPTION( zerr::ZAPI0008_NOT_AN_UPDATE_XQUERY );

    theExecuting = true;

    PlanWrapper_t lPlan = generateWrapper();

    try
    {
      // call next once in order to apply updates
      lPlan->open();

      store::Item_t lItem;
      bool more = lPlan->next(lItem);
      assert(more == false);
      (void)more; // to avoid compiler warning in release mode
    }
    catch (...)
    {
      dispose( lPlan );
      throw;
    }

    dispose( lPlan );

    theDocLoadingUserTime = theDynamicContext->theDocLoadingUserTime;
    theDocLoadingTime = theDynamicContext->theDocLoadingTime;
  }
  QUERY_CATCH
}


/*******************************************************************************

********************************************************************************/
Iterator_t XQueryImpl::iterator()
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();
    checkNotExecuting();

    if (theResultIterator)
      throw ZORBA_EXCEPTION(zerr::ZAPI0039_XQUERY_HAS_ITERATOR_ALREADY);

    PlanWrapper_t lPlan = generateWrapper();

    theResultIterator = new ResultIteratorImpl(this, lPlan);
    return Iterator_t(theResultIterator);
  }
  QUERY_CATCH
  return Iterator_t();
}


/*******************************************************************************
  Called only from ~ResultIteratorImpl()
********************************************************************************/
void XQueryImpl::removeResultIterator(const ResultIteratorImpl* iter)
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  assert(theResultIterator == iter);

  try
  {
    theResultIterator = NULL;
    theExecuting = false;
  }
  QUERY_CATCH
}


/*******************************************************************************
  Always called while holding theMutex
********************************************************************************/
void XQueryImpl::serialize(
    std::ostream& os,
    PlanWrapper_t& aWrapper,
    const Zorba_SerializerOptions_t* opt)
{
  serializer lSerializer(theXQueryDiagnostics);

  if (opt != NULL)
  {
    const Zorba_SerializerOptions_t lOptions = *opt;
    SerializerImpl::setSerializationParameters(lSerializer, lOptions);
  }

  lSerializer.serialize(aWrapper.getp(), os);
}


/*******************************************************************************
  Always called while holding theMutex
********************************************************************************/
void XQueryImpl::serialize(
    std::ostream& os,
    PlanWrapper_t& aWrapper,
    itemHandler aHandler,
    void* aHandlerData,
    const Zorba_SerializerOptions_t* opt /*= NULL*/)
{
  serializer lSerializer(theXQueryDiagnostics);

  if (opt != NULL)
  {
    const Zorba_SerializerOptions_t lOptions = *opt;
    SerializerImpl::setSerializationParameters(lSerializer, lOptions);
  }

  lSerializer.serialize(aWrapper.getp(),
                        os, aHandler, aHandlerData);
}


/*******************************************************************************
  Always called while holding theMutex
********************************************************************************/
PlanWrapper_t XQueryImpl::generateWrapper()
{
  theDynamicContext->reset_current_date_time();

  PlanWrapper_t lPlan = new PlanWrapper(
      static_cast<PlanIterator*>(thePlanProxy->theRootIter.getp()),
      theCompilerCB,
      theDynamicContext,
      this);

  return lPlan;
}


/*******************************************************************************
  The store lock mode of an execution: updating and sequential queries change
  the store while they run, so they exclude every other query for their whole
  run.
********************************************************************************/
Lock::Mode XQueryImpl::executionLockMode() const
{
  return theCompilerCB->isUpdating() || theCompilerCB->isSequential() ?
         Lock::WRITE : Lock::READ;
}


/*******************************************************************************
  The store lock mode of an execution, read before it takes the store lock,
  which is taken before theMutex (an open result iterator holds the store lock
  while the application calls the query). Unless the query is compiled the mode
  is not known: WRITE, in case a compilation on another thread completes before
  the execution takes theMutex (if the query is closed, the execution raises
  the error).
********************************************************************************/
Lock::Mode XQueryImpl::executionLockModeBeforeLocking() const
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  return thePlanProxy ? executionLockMode() : Lock::WRITE;
}


#ifdef ZORBA_WITH_DEBUGGER
/*******************************************************************************

********************************************************************************/
void XQueryImpl::debug(const std::string& aHost, unsigned short aPort)
{
  Zorba_SerializerOptions lSerOptions;
  lSerOptions.omit_xml_declaration = ZORBA_OMIT_XML_DECLARATION_YES;
  debug(std::cout, lSerOptions, aHost, aPort);
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::debug(
  std::ostream& aOutStream,
  Zorba_SerializerOptions& aSerOptions,
  const std::string& aHost,
  unsigned short aPort)
{
  debug(aOutStream, 0, 0, aSerOptions, aHost, aPort);
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::debug(
    std::ostream& aOutStream,
    itemHandler aCallbackFunction,
    void* aCallbackData,
    Zorba_SerializerOptions& aSerOptions,
    const std::string& aHost,
    unsigned short aPort)
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(),
                               executionLockModeBeforeLocking());)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    //check if the query is compiled and not closed
    checkCompiled();
    checkNotClosed();
    checkNotExecuting();

    //check if the debug mode is enabled
    checkIsDebugMode();

    theExecuting = true;

    DebuggerServer aDebuggerServer(this,
                                   aSerOptions,
                                   aOutStream,
                                   aCallbackFunction,
                                   aCallbackData,
                                   aHost,
                                   aPort);
    if (!aDebuggerServer.run())
    {
      aDebuggerServer.throwError();
    }

    theExecuting = false;
  }
  QUERY_CATCH
}
#endif


/*******************************************************************************
  May be called explicitly by the application or from ~XQueryImpl().
********************************************************************************/
void XQueryImpl::close()
{
  SYNC_CODE(AutoLock storeLock(GENV_STORE.getGlobalLock(), Lock::READ);)
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    if (theIsClosed)
    {
      return;
    }

    if (theResultIterator != NULL)
    {
      theResultIterator->closeInternal();
      theResultIterator = NULL;
    }

    theExecuting = false;

    if (thePlanProxy)
    {
      thePlanProxy = NULL;
    }

    // see registerDiagnosticHandler
    if (!theUserDiagnosticHandler)
    {
      delete theDiagnosticHandler;
      theDiagnosticHandler = NULL;
    }

    delete theDynamicContextWrapper;
    theDynamicContextWrapper = NULL;

    delete theStaticContextWrapper;
    theStaticContextWrapper = NULL;

    // Destroys the compile-time and runtime state now, or, if function items
    // created by this query are still referenced, when the last of them goes
    // away (see QueryResources). theCompilerCB may be NULL if an error
    // occured while serializing "this" in.
    if (theResources)
    {
      theResources->dispose(theCompilerCB,
                            theStaticContext,
                            theDynamicContext,
                            theXQueryDiagnostics,
                            true,
                            NULL,
                            NULL);
      theResources = NULL;
    }
    else
    {
      delete theDynamicContext;
#ifdef ZORBA_WITH_DEBUGGER
      if (theCompilerCB)
        delete theCompilerCB->theDebuggerCommons;
#endif
      theStaticContext = NULL;
      delete theCompilerCB;
      delete theXQueryDiagnostics;
    }

    theDynamicContext = NULL;
    theCompilerCB = NULL;
    theXQueryDiagnostics = NULL;

    QueryResources::release(theOriginResources);

    delete theCollMgr;
    theCollMgr = NULL;

    theIsClosed = true;
  }
  QUERY_CATCH
}


#ifdef ZORBA_WITH_DEBUGGER
/*******************************************************************************
  Always called while holding theMutex
********************************************************************************/
void XQueryImpl::checkIsDebugMode() const
{
  if (!theIsDebugMode)
  {
    throw ZORBA_EXCEPTION( zerr::ZAPI0009_XQUERY_NOT_COMPILED_IN_DEBUG_MODE );
  }
}
#endif


/*******************************************************************************
  check whether the query is open, and if not, fire an error.
  Always called while holding theMutex
********************************************************************************/
void XQueryImpl::checkNotClosed() const
{
  if (theIsClosed)
    throw ZORBA_EXCEPTION( zerr::ZAPI0006_XQUERY_ALREADY_CLOSED );
}


/*******************************************************************************
  Check whether the query has been compiled successfully; if not, fire an error.
  Always called while holding theMutex
********************************************************************************/
void XQueryImpl::checkCompiled() const
{
  if ( ! thePlanProxy )
    throw ZORBA_EXCEPTION( zerr::ZAPI0003_XQUERY_NOT_COMPILED );
}


/*******************************************************************************
  Check whether the query has not been compiled, and if not, fire an error.
  Always called while holding theMutex
********************************************************************************/
void XQueryImpl::checkNotCompiled() const
{
  if ( thePlanProxy )
    throw ZORBA_EXCEPTION( zerr::ZAPI0004_XQUERY_ALREADY_COMPILED );
}


/*******************************************************************************
  Always called while holding theMutex
********************************************************************************/
void XQueryImpl::checkNotExecuting() const
{
  if ( theExecuting )
    throw ZORBA_EXCEPTION( zerr::ZAPI0005_XQUERY_ALREADY_EXECUTING );
}


/*******************************************************************************

********************************************************************************/
void XQueryImpl::printPlan(std::ostream& aStream, bool aDotFormat) const
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();

    std::unique_ptr<IterPrinter> lPrinter;
    if (aDotFormat)
      lPrinter = std::make_unique<DOTIterPrinter>(aStream);
    else
      lPrinter = std::make_unique<XMLIterPrinter>(aStream);
    print_iter_plan(*(lPrinter.get()),
        static_cast<PlanIterator*>(thePlanProxy->theRootIter.getp()));
  }
  QUERY_CATCH
}

/*******************************************************************************

********************************************************************************/
void XQueryImpl::notifyAllWarnings() const
{
  if (theDiagnosticHandler == NULL || theXQueryDiagnostics == NULL)
    return;

  XQueryDiagnostics::warnings_type warnings = theXQueryDiagnostics->warnings();
  for (unsigned int i = 0; i<warnings.size(); i++)
  {
    if ( theStaticContext->isWarningAnError(
          warnings[i]->diagnostic().qname().ns(),
          warnings[i]->diagnostic().qname().localname()) )
    {
      ZorbaImpl::notifyError(theDiagnosticHandler, *warnings[i]);
    }
    else if ( ! theStaticContext->isWarningDisabled(
                  warnings[i]->diagnostic().qname().ns(),
                  warnings[i]->diagnostic().qname().localname()))
    {
      ZorbaImpl::notifyWarning(theDiagnosticHandler, *warnings[i]);
    }
  }

  // Warnings should be notified only once
  theXQueryDiagnostics->clear_warnings();
}

/*******************************************************************************
  Parse a query.
********************************************************************************/
void XQueryImpl::parse(std::istream& aQuery, ModuleInfo_t& aResult)
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkNotCompiled();

    if ( ! theStaticContext )
    {
      // no context given => use the default one (i.e. a child of the root sctx)
      theStaticContext = GENV.getRootStaticContext().create_child_context();
    }
    else
    {
      // otherwise create a child and we have ownership over that one
      theStaticContext = theStaticContext->create_child_context();
    }

    zstring url;
    URI::encode_file_URI(theFileName, url);

    theStaticContext->set_entity_retrieval_uri(url);

    theCompilerCB->theRootSctx = theStaticContext;

    XQueryCompiler lCompiler(theCompilerCB);
    aResult = lCompiler.parseInfo(aQuery, theFileName);
  }
  QUERY_CATCH
}

/*******************************************************************************
 Prints a query plan.
********************************************************************************/
void XQueryImpl::printPlan(std::ostream& aStream, Zorba_plan_format_t format) const
{
  SYNC_CODE(AutoMutex lock(&theMutex);)

  try
  {
    checkNotClosed();
    checkCompiled();

    std::unique_ptr<IterPrinter> lPrinter;
    switch (format)
    {
      case PLAN_FORMAT_NONE:
        return;
      case PLAN_FORMAT_XML:
        lPrinter = std::make_unique<XMLIterPrinter>(aStream);
        break;
      case PLAN_FORMAT_JSON:
        lPrinter = std::make_unique<JSONIterPrinter>(aStream);
        break;
      case PLAN_FORMAT_DOT:
        lPrinter = std::make_unique<DOTIterPrinter>(aStream);
        break;
    }
    print_iter_plan(*(lPrinter.get()),
        static_cast<PlanIterator*>(thePlanProxy->theRootIter.getp()));
  }
  QUERY_CATCH
}

/*******************************************************************************

********************************************************************************/
std::ostream& operator<<(std::ostream& os, const XQuery_t& aQuery)
{
  aQuery->execute(os);
  return os;
}


/*******************************************************************************

********************************************************************************/
std::ostream& operator<<(std::ostream& os, XQuery* aQuery)
{
  XQueryImpl* lQuery = dynamic_cast<XQueryImpl*>(aQuery);
  ZORBA_ASSERT (lQuery != NULL);
  lQuery->execute(os);
  return os;
}


} // namespace zorba
/* vim:set et sw=2 ts=2: */
