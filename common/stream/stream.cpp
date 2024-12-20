#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "macro_helper.h"
#include "stream.h"

#define CHECK_INIT  \
    if (!m_init)    \
    {               \
        ERRMSG("Trying to use uninited!");  \
        return 0;                           \
    }

#define PUT_LT m_buff.pushback('\0'); m_buff.resize(m_buff.size() - 1);

void stream_t::ctor()
{
    if (m_init)
    {
        dtor();
    }
    m_buff.ctor();
    do_autoshift = true;
    m_cur = 0;
    m_init = true;
}

void stream_t::dtor()
{
    m_buff.dtor();
    m_init = false;
}

bool stream_t::eof() const
{
    CHECK_INIT
    return m_cur >= m_buff.size();
}

size_t stream_t::len() const
{
    CHECK_INIT
    return m_buff.size();
}

size_t stream_t::cur() const
{
    CHECK_INIT
    return m_cur;
}

char* stream_t::see_cur() const
{
    CHECK_INIT
    return m_buff.see(m_cur);
}

char* stream_t::see(size_t idx) const
{
    CHECK_INIT
    return m_buff.see(idx);
}

size_t stream_t::seek (seek_pos_t pos, int shift)
{
    CHECK_INIT

    size_t new_cur = 0;

    switch (pos)
    {
    case SET_SEEK:
        break;

    case CUR_SEEK:
        new_cur = m_cur;
        break;

    case END_SEEK:
        new_cur = m_buff.size();
        break;
    }
    new_cur = new_cur + (size_t)shift;

    if (new_cur > m_buff.size())
    {
        new_cur = m_buff.size();
    }

    m_cur = new_cur;
    return new_cur;
}

size_t stream_t::in_c (char c)
{
    CHECK_INIT

    m_buff.pushback(c);

    PUT_LT

    return m_buff.size();
}

size_t stream_t::in_str (const char* src, size_t maxlen)
{
    CHECK_INIT

    if (src == nullptr)
    {
        ERRMSG("src == nulptr!");
        return 0;
    }

    size_t len = strnlen(src, maxlen);
    m_buff.pushrange(src, len);

    PUT_LT

    return len;
}

size_t stream_t::in_file (FILE* fp)
{
    CHECK_INIT

    if (fp == nullptr)
    {
        ERRMSG("fp == nulptr!");
        return 0;
    }

    long init_pos = ftell(fp);

    fseek(fp, 0, SEEK_END);
    size_t len = (size_t)ftell(fp);
    fseek(fp, init_pos, SEEK_SET);

    size_t old_size = m_buff.size();
    m_buff.resize(old_size + len);

    fread(m_buff.see(old_size), sizeof(char), len, fp);

    PUT_LT

    return len;
}

int stream_t::out_c ()
{
    CHECK_INIT

    if (m_cur >= m_buff.size())
    {
        return EOF;
    }

    char c = m_buff.at(m_cur);

    if (do_autoshift)
    {
        m_cur++;
    }

    return c;
}

size_t stream_t::out_str (char* dst, size_t maxlen)
{
    CHECK_INIT

    if (dst == nullptr)
    {
        ERRMSG("dst == nullptr");
    }

    char* pos = m_buff.see(m_cur);
    size_t len = strnlen(pos, maxlen);
    memcpy(dst, pos, len);

    if (do_autoshift)
    {
        m_cur += len;
    }

    return len;
}

size_t stream_t::out_file (FILE* fp)
{
    CHECK_INIT

    if (fp == nullptr)
    {
        ERRMSG("fp == nulptr!");
        return 0;
    }

    size_t len = m_buff.size() - m_cur;

    fwrite(m_buff.see(m_cur), sizeof(char), len, fp);

    if (do_autoshift)
    {
        m_cur += len;
    }

    return len;
}

int stream_t::ovw_c (char c)
{
    CHECK_INIT

    if (m_cur >= m_buff.size())
    {
        m_buff.pushback(c);
        m_cur++;

        PUT_LT

        return EOF;
    }

    int old_c = m_buff.at(m_cur);

    *m_buff.see(m_cur) = c;

    if (do_autoshift)
    {
        m_cur++;
    }

    return old_c;
}

size_t stream_t::ovw_str (const char* src, size_t maxlen)
{
    CHECK_INIT

    if (src == nullptr)
    {
        ERRMSG("src == nullptr");
    }

    size_t len = strnlen(src, maxlen);

    if (m_cur + len > m_buff.size())
    {
        m_buff.resize(m_cur + len);
    }

    char* pos = m_buff.see(m_cur);
    memcpy(pos, src, len);

    PUT_LT

    if (do_autoshift)
    {
        m_cur += len;
    }

    return len;
}

size_t stream_t::ovw_file (FILE* fp)
{
    CHECK_INIT

    if (fp == nullptr)
    {
        ERRMSG("fp == nulptr!");
        return 0;
    }

    long init_pos = ftell(fp);
    fseek(fp, 0, SEEK_END);
    size_t len = (size_t)ftell(fp);
    fseek(fp, init_pos, SEEK_SET);

    if (m_cur + len > m_buff.size())
    {
        m_buff.resize(m_cur + len);
    }

    fread(m_buff.see(m_cur), sizeof(char), len, fp);

    PUT_LT

    return len;
}

int stream_t::scan(const char* format, ...) const
{
    CHECK_INIT

    va_list args;
    va_start(args, format);

    int ret = vsscanf(m_buff.see(m_cur), format, args);

    va_end(args);

    return ret;
}

size_t stream_t::skip_space()
{
    size_t old = m_cur;
    size_t size = m_buff.size();
    while (m_cur < size && isspace(m_buff.at(m_cur)))
    {
        m_cur++;
    }
    return m_cur - old;
}
