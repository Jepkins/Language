#ifndef MYVEC_H
#define MYVEC_H

#include <cstddef>
#include "voidvec.h"

template <typename T>
class myvec_t {
public:
    bool   ctor();
    void   dtor();
    int    pushback(T value);
    T      popback();
    int    getrange(size_t idx, T* dst, size_t n_of_elms = 1) const;
    int    pushrange(const T* src, size_t n_of_elms);
    T*     see (size_t idx) const;
    T      at  (size_t idx) const;
    size_t size() const;
    int    shrink_to_fit();
    int    reserve(size_t new_cap);
    int    resize (size_t new_size);
private:
    voidvec_t m_vvec;
};

template <typename T>
bool myvec_t<T>::ctor()
{
    return m_vvec.ctor(sizeof(T));
}
template <typename T>
void myvec_t<T>::dtor()
{
    m_vvec.dtor();
}

template <typename T>
int myvec_t<T>::pushback(T value)
{
    return m_vvec.pushback(&value);
}

template <typename T>
T myvec_t<T>::popback()
{
    T ret;
    m_vvec.popback(&ret);
    return ret;
}

template <typename T>
int myvec_t<T>::getrange(size_t idx, T* dst, size_t n_of_elms) const
{
    return m_vvec(getrange(idx, dst, n_of_elms));
}

template <typename T>
int myvec_t<T>::pushrange(const T* src, size_t n_of_elms)
{
    return m_vvec.pushback(src, n_of_elms);
}

template <typename T>
T* myvec_t<T>::see(size_t idx) const
{
    return (T*)m_vvec.see(idx);
}

template <typename T>
T myvec_t<T>::at(size_t idx) const
{
    return *(T*)m_vvec.see(idx);
}

template <typename T>
size_t myvec_t<T>::size() const
{
    return m_vvec.size();
}

template <typename T>
int myvec_t<T>::shrink_to_fit()
{
    return m_vvec.shrink_to_fit();
}

template <typename T>
int myvec_t<T>::resize(size_t new_size)
{
    return m_vvec.resize(new_size);
}

template <typename T>
int myvec_t<T>::reserve(size_t new_cap)
{
    return m_vvec.reserve(new_cap);
}

#endif // MYVEC_H
