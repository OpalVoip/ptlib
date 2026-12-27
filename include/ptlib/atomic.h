/*
 * critsec.h
 *
 * Critical section mutex class.
 *
 * Portable Windows Library
 *
 * Copyright (C) 2004 Post Increment
 *
 * The contents of this file are subject to the Mozilla Public License
 * Version 1.0 (the "License"); you may not use this file except in
 * compliance with the License. You may obtain a copy of the License at
 * http://www.mozilla.org/MPL/
 *
 * Software distributed under the License is distributed on an "AS IS"
 * basis, WITHOUT WARRANTY OF ANY KIND, either express or implied. See
 * the License for the specific language governing rights and limitations
 * under the License.
 *
 * The Original Code is Portable Windows Library.
 *
 * The Initial Developer of the Original Code is Post Increment
 *
 * Contributor(s): ______________________________________.
 */

#ifndef PTLIB_ATOMIC_H
#define PTLIB_ATOMIC_H

#include <atomic>

using std::atomic;
#define PAtomicEnum std::atomic

#if !defined(P_CXX_STANDARD)
  #if __cplusplus >= 202302L
    #define P_CXX_STANDARD 23
  #elif __cplusplus >= 202002L
    #define P_CXX_STANDARD 20
  #elif __cplusplus >= 201703L
    #define P_CXX_STANDARD 17
  #else
    #define P_CXX_STANDARD 14
  #endif
#endif

// The shared_ptr specialisation below exists only when this library was
// built before C++20. A translation unit on the other side of that line
// would see a different std::atomic<std::shared_ptr<T>>.
#if (P_CXX_STANDARD >= 20 && __cplusplus < 202002L) || (P_CXX_STANDARD < 20 && __cplusplus >= 202002L)
  #error Compile this file as the C++ standard PTLib was built with (P_CXX_STANDARD).
#endif

#if P_CXX_STANDARD < 20

#include <memory>

namespace std {
  // It is a mystery to me that it took until C++20 to have this class!
  template <typename T> struct atomic<std::shared_ptr<T>>
  {
    atomic() noexcept = default;
    atomic(std::nullptr_t) noexcept { }
    atomic(const atomic & ptr) = delete;
    void operator=(const atomic & ptr) = delete;
    __inline void operator=(const std::shared_ptr<T> & ptr) { std::atomic_store(&m_ptr, ptr); }
    __inline void store(const std::shared_ptr<T> & ptr) { std::atomic_store(&m_ptr, ptr); }
    __inline std::shared_ptr<T> load() const { return std::atomic_load(&m_ptr); }
    __inline operator std::shared_ptr<T>() const { return std::atomic_load(&m_ptr); }
    __inline std::shared_ptr<T> exchange(const std::shared_ptr<T> & ptr) { return std::atomic_exchange(&m_ptr, ptr); }
    __inline bool compare_exchange_strong(std::shared_ptr<T> & expected, std::shared_ptr<T> desired) { return atomic_compare_exchange_strong(&m_ptr, &expected, desired); }
    __inline bool compare_exchange_weak(std::shared_ptr<T> & expected, std::shared_ptr<T> desired) { return atomic_compare_exchange_weak(&m_ptr, &expected, desired); }
  private:
    std::shared_ptr<T> m_ptr;
  };
}

#endif // P_CXX_STANDARD < 20


// For backward compatibility
class PAtomicInteger : public atomic<long>
{
  public:
    typedef long IntegerType;
    explicit PAtomicInteger(IntegerType value = 0) : atomic<IntegerType>(value) { }
    __inline PAtomicInteger & operator=(IntegerType value) { atomic<IntegerType>::operator=(value); return *this; }
    void SetValue(IntegerType value) { atomic<IntegerType>::operator=(value); }
    __inline bool IsZero() const { return static_cast<IntegerType>(*this) == 0; }
};

// For backward compatibility
class PAtomicBoolean : public atomic<bool>
{
  public:
    typedef long IntegerType;
    explicit PAtomicBoolean(bool value = false) : atomic<bool>(value) { }
    __inline PAtomicBoolean & operator=(bool value) { atomic<bool>::operator=(value); return *this; }
    bool TestAndSet(bool value) { return exchange(value); }
};


#endif // PTLIB_ATOMIC_H


// End Of File ///////////////////////////////////////////////////////////////
