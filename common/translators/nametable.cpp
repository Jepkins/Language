#include <string.h>
#include "macro_helper.h"
#include "trans.h"

void nametable_t::ctor()
{
    if (m_init)
        dtor();

    m_arr.ctor();
    m_prev_scope_sizes.ctor();
    m_scope = 0;
    m_glob_cnt = 0;
    m_init = true;
}

void nametable_t::dtor()
{
    m_arr.dtor();
    m_prev_scope_sizes.dtor();
    m_init = false;
}

nametable_entry_t* nametable_t::see(size_t idx) const
{
    if (idx >= m_arr.size())
    {
        ERRMSG("idx out of boundaries!");
        return nullptr;
    }

    return m_arr.see(idx);
}

size_t nametable_t::size() const
{
    return m_arr.size();
}

size_t nametable_t::last_size() const
{
    return m_prev_scope_sizes.top();
}

size_t nametable_t::find_by_name(const char* name, size_t name_len) const
{
    if (!name)
    {
        ERRMSG("name == nullptr!");
        return NOT_FOUND;
    }

    size_t size = m_arr.size();

    for (size_t i = 0; i < size; i++)
    {
        nametable_entry_t* entry = m_arr.see(i);
        if (name_len == entry->len && strncmp(name, entry->name, name_len) == 0)
        {
            return i;
        }
    }

    return NOT_FOUND;
}

add_status_t nametable_t::add(const char* name, size_t len, id_type_t type, node_t* decl_node)
{
    if (!name || name[0] == '\0')
    {
        ERRMSG("bad name!");
        return INVALID_NAME;
    }

    if (find_by_name(name, len) != NOT_FOUND)
    {
        return ALREADY_PRESENT;
    }

    m_arr.pushback({type, name, len, decl_node});

    if (m_scope == 0)
        m_glob_cnt++;

    return ADDED;
}

void nametable_t::enter_scope()
{
    m_prev_scope_sizes.push(m_arr.size());
    m_scope++;
}

void nametable_t::exit_scope()
{
    if (m_scope == 0)
    {
        ERRMSG("Trying to exit global scope!");
        return;
    }

    size_t prev = m_prev_scope_sizes.pop();
    m_arr.resize(prev);
    m_scope--;
}

size_t nametable_t::glob_cnt() const
{
    return m_glob_cnt;
}
