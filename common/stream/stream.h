#ifndef STREAM_H
#define STREAM_H

#include <stdio.h>
#include <stdlib.h>
#include "myvec.h"

enum seek_pos_t {
    SET_SEEK,
    CUR_SEEK,
    END_SEEK
};

class stream_t {
public:
    void ctor();
    void dtor();
    bool   eof() const;
    size_t len() const;
    size_t cur() const;
    char*  see_cur()       const;
    char*  see(size_t idx) const;
    size_t seek(seek_pos_t pos, int shift = 0);

    size_t in_c    (char c);
    size_t in_str  (const char* src, size_t maxlen = -1lu); // Reads up to '\0' by default
    size_t in_file (FILE* fp); // fread analog, add contents to the back of the buffer

    int    out_c();
    size_t out_str  (char* dst, size_t maxlen = -1lu); // Writes up to '\0' by default
    size_t out_file (FILE* fp); // fwrite analog, writes from current position

    int    ovw_c    (char c); // overwrite
    size_t ovw_str  (const char* src, size_t maxlen = -1lu); // Reads up to '\0' by default
    size_t ovw_file (FILE* fp);

    int scan (const char* format, ...) const; // FUCK: make autoshift
    // FUCK: make print

    size_t skip_space();

    bool do_autoshift; // true by default

private:
    myvec_t<char> m_buff;
    size_t m_cur;
    bool m_init;
};

#endif // STREAM_H
