#ifndef MYSTACK_H
#define MYSTACK_H

#include <stdio.h>
#include <cstddef>
#include "voidvec.h"

template <typename T>
class mystack_t {
public:
    bool   ctor();
    void   dtor();
    int    push(T value);
    T      pop();
    T      top()  const;
    size_t size() const;
    int    shrink_to_fit();
private:
    voidvec_t m_vvec;
};

template <typename T>
bool mystack_t<T>::ctor()
{
    return m_vvec.ctor(sizeof(T));
}
template <typename T>
void mystack_t<T>::dtor()
{
    m_vvec.dtor();
}

template <typename T>
int mystack_t<T>::push(T value)
{
    return m_vvec.pushback(&value);
}

template <typename T>
T mystack_t<T>::pop()
{
    if(m_vvec.size() == 0)
    {
        fprintf(stderr, "%s: Underflow!!!\n", __func__);
        return {};
    }
    T ret{};
    m_vvec.popback(&ret);
    return ret;
}

template <typename T>
T mystack_t<T>::top() const
{
    if(m_vvec.size() == 0)
    {
        fprintf(stderr, "%s: Empty!!!\n", __func__);
        return {};
    }
    return *(T*)m_vvec.see(m_vvec.size()-1);
}

template <typename T>
size_t mystack_t<T>::size() const
{
    return m_vvec.size();
}

template <typename T>
int mystack_t<T>::shrink_to_fit()
{
    return m_vvec.shrink_to_fit();
}

#endif // MYSTACK_H
