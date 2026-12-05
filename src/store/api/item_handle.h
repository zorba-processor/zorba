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
#ifndef ZORBA_STORE_ITEM_HANDLE_H
#define ZORBA_STORE_ITEM_HANDLE_H

#include <string>
#include <type_traits>

namespace zorba 
{

namespace store
{


/*******************************************************************************
  Template class for smart pointers-to-T objects. T must be Item or a subclass
  of Item.
********************************************************************************/
template<class T> class ItemHandle
{
protected:
  T  * p;

public:
  ItemHandle() : p(0)
  {
  }

  ItemHandle(T* ptr) : p(ptr)
  {
    if (p)
      p->addReference();
  }

  ItemHandle(const ItemHandle& rhs) : p(rhs.getp())
  {
    if (p)
      p->addReference();
  }

  // A move hands the reference over: no count changes (an atomic
  // read-modify-write each in a multithreaded build). rhs is left null.
  ItemHandle(ItemHandle&& rhs) noexcept : p(rhs.p)
  {
    rhs.p = NULL;
  }

  ~ItemHandle()
  {
    if (p)
      p->removeReference();

    p = NULL; // do not remove
  }

  bool isNull () const { return p == NULL; }
  bool operator!() const { return !p; }

  void setNull() { p = NULL; }

  T* getp() const { return p; }
  T* get() const { return p; }          // synonym to match unique_ptr

  operator T* () { return getp(); }

  operator const T* () const { return getp(); }

  T* operator->() const { return p; } 

  T& operator*() const { return *p; } 

	bool operator==(const ItemHandle& h) const  { return p == h.p; }

	bool operator==(const T* pp) const { return p == pp; } 

	bool operator!=(const ItemHandle& h) const  { return p != h.p; }

	bool operator!=(const T* pp) const { return p != pp; }

  bool operator<(const ItemHandle& h) const { return p < h.p; }


  template <class otherT> ItemHandle<otherT> cast() const 
  {
    return ItemHandle<otherT> (static_cast<otherT *>(p));
  }

  template <class otherT> ItemHandle<otherT> dyn_cast() const
  {
    return ItemHandle<otherT> (dynamic_cast<otherT *>(p));
  }

  // Implicit conversions only upcast (Derived -> Base); a downcast must name
  // cast<D>() or dyn_cast<D>().
  template <class otherT,
            class = typename std::enable_if<
                std::is_convertible<T*, otherT*>::value>::type>
  operator ItemHandle<otherT> ()
  {
    return cast<otherT>();
  }

  template <class otherT,
            class = typename std::enable_if<
                std::is_convertible<T*, otherT*>::value>::type>
  operator const ItemHandle<otherT> () const
  {
    return cast<otherT>();
  }

  ItemHandle& operator=(const T* rhs) 
  {
		if (p != rhs)
    {
      T* tmp = p;

			p = const_cast<T*>(rhs);

      if (p)
        p->addReference();

			if (tmp) 
        tmp->removeReference();    
		}

		return *this;
  }

  template <class otherT,
            class = typename std::enable_if<
                std::is_convertible<const otherT*, const T*>::value>::type>
  ItemHandle& operator=(const otherT* rhs)
  {
		if (p != rhs)
    {
      T* tmp = p;

			p = static_cast<T*>(const_cast<otherT*>(rhs));

      if (p)
        p->addReference();

			if (tmp)
        tmp->removeReference();
		}
		return *this;
  }

  ItemHandle& operator=(const ItemHandle& rhs)
  {
    return assign(rhs);
  }

  ItemHandle& operator=(ItemHandle&& rhs) noexcept
  {
    return transfer(rhs);
  }

  template <class otherT,
            class = typename std::enable_if<
                std::is_convertible<otherT*, T*>::value>::type>
  ItemHandle& operator=(const ItemHandle<otherT>& rhs)
  {
    return assign(rhs);
	}

  template <class otherT,
            class = typename std::enable_if<
                std::is_convertible<otherT*, T*>::value>::type>
  ItemHandle& transfer(ItemHandle<otherT>& rhs)
  {
		if (p != rhs.getp())
    {
			if (p)
        p->removeReference();

			p = static_cast<T*>(rhs.getp());

			rhs.setNull();
		}
		return *this;
  }

  ItemHandle& transfer(ItemHandle& rhs)
  {
		if (p != rhs.p)
    {
			if (p)
        p->removeReference();

			p = rhs.p;

			rhs.p = NULL;
		}
		return *this;
  }

  // A transfer with a downcast; rhs must point to a T (or be null) and is
  // left null, also when it points to the item this handle holds.
  template <class otherT>
  ItemHandle& transferCast(ItemHandle<otherT>& rhs)
  {
    T* q = static_cast<T*>(rhs.release());

    if (p)
      p->removeReference();

    p = q;
    return *this;
  }

  T* release()
  {
    T* tmp = p;
    p = NULL;
    return tmp;
  }

public:
	std::string debug() const
  {
    return "ItemHandle[refcount=" + std::to_string(p->getRefCount()) + ']';
  }

protected:
  template <class otherT> ItemHandle& assign(const ItemHandle<otherT>& rhs)
  {
		if (p != rhs.getp())
    {
			if (p)
        p->removeReference();

			p = static_cast<T*>(rhs.getp());

      if (p)
        p->addReference();
		}

		return *this;
  }
};

} // namespace store

} // namespace zorba

#endif

/*
 * Local variables:
 * mode: c++
 * End:
 */
/* vim:set et sw=2 ts=2: */
