#ifndef VOIDVEC_H
#define VOIDVEC_H

#include <cstddef>

static const size_t VOIDVEC_DEFAULT_CAP = 16;

class voidvec_t {
public:
    bool   ctor(size_t elm_width, size_t base_capacity = VOIDVEC_DEFAULT_CAP);
    void   dtor();
    int    pushback (const void* value, size_t n_of_elms = 1);
    int    popback  (void* dst, size_t n_of_elms = 1);
    int    getrange (size_t idx, void* dst, size_t n_of_elms = 1) const;
    void*  see (size_t idx) const;
    size_t size () const;
    int    shrink_to_fit ();
    int    reserve(size_t new_cap);
    int    resize (size_t new_size);
private:
    int pushback_reserve (size_t n_of_elms);
    size_t m_size;
    size_t m_base_capacity;
    size_t m_capacity;
    size_t m_elm_width;
    void*  m_data;
};



#endif // VOIDVEC_H
