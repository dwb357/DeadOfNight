#ifndef __PARSE__
#define __PARSE__

/*
 * Copr. 1993-8 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2003/03/04 20:25:06 $
*  $Revision: 1.15 $
 */

#include <vector>
#include <iostream>

#include "sstring.h"

template <class T>
class hash_tree
{
public:

    typedef int (*hash_func)(char);

    hash_tree(int range_in, hash_func function, int depth_in = 0)
    {
        hash = function;
        depth = depth_in;
        content_node = false;
        empty = true;
        entries.resize(range_in);
        for (unsigned int i = 0; i < entries.size(); ++i)
            entries[i] = 0;
    }

    ~hash_tree()
    {
        for (unsigned int i = 0; i < entries.size(); ++i)
            if (entries[i])
                delete entries[i];
    }
    
    void clear()
    {
        for (unsigned int i = 0; i < entries.size(); ++i)
            if (entries[i])
                delete entries[i];

        content_node = false;
        empty = true;
    }

    bool is_empty() { return empty; }

    // returns true if it overwrote an existing element
    bool add(const sstring_t& label_in, const T& value_in)
    {
        if (empty) // nothing here - so this is simply the right place.
        {
            label = label_in;
            content_node=true;
            value = value_in;
            empty = false;
            return false;
        }
        
        // find out how deep we match current.
        unsigned int i;
        for (i = depth; i < label.size() && i < label_in.size(); ++i)
            if ((*hash)(label.at(i)) != (*hash)(label_in.at(i)))
                break;
                
        if (i == label.size())
        {
            if (i == label_in.size()) // identical match with label;
            {
                label = label_in; // update for sillyness reasons.
                value = value_in;
                if (content_node)
                    return true;

                content_node = true;
                return false;
            }
            
            // easy case - matches upto length of current node.
            int hash_val = (*hash)(label_in.at(i)); // choose branch.
            
            if (!entries[hash_val]) // ensure branch exists 
                entries[hash_val] = new hash_tree(entries.size(), hash, i);
            
            // add to branch.    
            return entries[hash_val]->add(label_in, value_in);
        }
        
        // i < label.size() - we need to split.
        // move the current info to a new branch.
        hash_tree* temp = new hash_tree(entries.size(), hash, i);
        temp->copy_entries(entries);
        temp->set_label(label);
        temp->set_value(value);
        if (content_node)
            temp->set_content();
        
        // clear out this node
        for (unsigned int j = 0; j < entries.size(); ++j)
             entries[j] = NULL;
        content_node = false;
        
        // add the new split branch into this node
        int hash_val = (*hash)(label.at(i));
        entries[hash_val] = temp;
        
        // truncate label to represent new split
        label = label.substr(0, i); 
        
        // label_in matches this new node now or doesnt;
        if (label.size() == label_in.size()) // matches
        {
            label = label_in;
            value = value_in;
            content_node = true;
            return false;
        }
        
        hash_val = (*hash)(label_in.at(i)); // choose branch.
            
        // don't check if branch exists - it can't or life would be bad.
        entries[hash_val] = new hash_tree(entries.size(), hash, i);
            
        // add to branch.    
        return entries[hash_val]->add(label_in, value_in);        
        
    }

    // returns true if found a match
    bool get(const sstring_t& label_in, T& result, bool exact)
    {
        // determine match depth
        unsigned int i;
        for (i = depth; i < label.size() && i < label_in.size(); ++i)
            if ((*hash)(label.at(i)) != (*hash)(label_in.at(i)))
                break;
        
        // matched all the input - lets get gready!
        if (i == label_in.size())
        {
            if (i == label.size() && content_node)
            {
                result = value;
                return true;
            }
            if (exact)
                return false;
            return get_first(result);
        }
        
        // matched all of this node - better find a tastier one.
        if (i == label.size())
        {
            int hash_val = (*hash)(label_in.at(i));
            if (entries[hash_val])
                return entries[hash_val]->get(label_in, result, exact);
            return false;
        }

        // no match - nothing to return here.   
        return false;
    }
    
    // partial matches obviously - no point calling get_all with exact.
    // returns true if there is an exact match.
    // since number of matches quickly checked with results.size()
    bool get_all(const sstring_t& label_in, std::vector<T>& results)
    {
        // determine match depth
        unsigned int i;
        for (i = depth; i < label.size() && i < label_in.size(); ++i)
            if ((*hash)(label.at(i)) != (*hash)(label_in.at(i)))
                break;
        
        // matched all the input - lets get gready!
        if (i == label_in.size())
        {
            get_everything(results);
            return i == label.size() && content_node;
        }
        
        // matched all of this node - better find a tastier one.
        if (i == label.size())
        {
            int hash_val = (*hash)(label_in.at(i));
            if (entries[hash_val])
                return entries[hash_val]->get_all(label_in, results);
        }
        // no match - so certainly no exact one.   
        return false;
    }

    void dump_tree(int indent = 0)
    {
        for (int id=0; id < indent; id++)
            std::cerr << " ";
        std::cerr << label << (content_node ? "*" : "") << std::endl;
        for (unsigned int i = 0; i < entries.size(); ++i)
            if (entries[i])
                entries[i]->dump_tree(indent+2);        
    }
    
protected:
    void copy_entries(const std::vector<hash_tree*>& entries_in)
    {
        // assume ranges are equal - better well hope they are :)
        for (unsigned int i = 0; i < entries.size(); ++i)
             entries[i] = entries_in[i];
        empty = false;
    }

    void set_label(const sstring_t& label_in)
    {
        label = label_in;
    }

    void set_value(const T& value_in)
    {
        value = value_in;
    }
        
    void set_content()
    {
        content_node=true;
    }

private:

    // sorted by hashorder - assuming end_of_string hash's as -infinity
    void get_everything(std::vector<T>& results)
    {
        if (content_node)
            results.push_back(value);
        for (unsigned int i = 0; i < entries.size(); ++i)
            if (entries[i])
                entries[i]->get_everything(results);
    }

    bool get_first(T& result)
    {
        if (content_node) {
            result = value;
            return true;
        }
        
        // find first entry
        unsigned int i;
        for (i = 0; i < entries.size(); ++i)
            if (entries[i])
                break;
        
        if (i < entries.size())
            return entries[i]->get_first(result);
        
        // should never be reached
        return false;
    }
    
private:
    int depth;
    hash_func hash;
    sstring_t label;
    bool content_node;
    bool empty;
    T value;
    std::vector<hash_tree*> entries;    
    
};

class parse_table;

class parse_entry {
public:
    int			same_len;
    const char*		key;
    void*		data;
    parse_table* 	next;
};

typedef int (*parse_hash_func)(char data);

class parse_table {
public:
    int			range;
    parse_entry*	entries;
    parse_hash_func	hash;
};

parse_table*		MakeParseTable(int range, parse_hash_func hash);
void			KillParseTable(parse_table* table);
void			AddParseEntry(parse_table* table,
                     const char* key,
                     void* data);
void*			FindParseEntry(parse_table* table,
                       const char* key,
                       int exact);

#endif
