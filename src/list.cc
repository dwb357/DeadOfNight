/*
*  $Author: dwb $
*  $Date: 1997/09/30 01:34:00 $
*  $Revision: 1.6 $
*/

#include "config.h"

#include "list.h"
#include "structs.h"
#include "util_mem.h"
#include "ringlog.h"

/* forward declarations */
static void iter_upd_ptrs(list_iterator* iter, list_element* elem);
static void iter_update(list_iterator* iter, list_element* elem);

void list_init(list_head* list, list_sort_func sorter)
{
    list->first = 0;
    list->last = 0;
    list->sorter = sorter;
    list->iters = 0;
}

void list_kill(list_head* list)
{
    if(!list)
	return;
    
    if(list->first)
	fprintf(stderr, "killing non-empty list\n");

    if(list->iters)
    {
	list_kill(list->iters);
	FREE(list->iters);
    }

    list->first = 0;
    list->last = 0;
    list->iters = 0;
}

    
void list_insert(list_head* list, list_element* element)
{
    list_element*	before;
    
    if(element->list)
    {
	ring_log(0, "element's already in a list");
	return;
    }
    
    if(!list->first || !list->sorter)
    {
	list_prepend(list, element);
	return;
    }

    if(list->sorter(list->last, element) >= 0)
    {
	list_append(list, element);
	return;
    }
    
    for(before = list->first ;
	before && (list->sorter(before, element) >= 0) ;
	before = before->next)
	;

    if(!before)
    {
	list_append(list, element);
	return;
    }

    element->next = before;
    element->prev = before->prev;

    before->prev = element;

    if(element->prev)
	element->prev->next = element;
    else
	list->first = element;

    element->list = list;
}

void list_prepend(list_head* list, list_element* element)
{
    element->prev = 0;
    element->next = list->first;
    if(list->first)
	list->first->prev = element;
    list->first = element;
    if(!list->last)
	list->last = element;

    element->list = list;
}

void list_append(list_head* list, list_element* element)
{
    element->next = 0;
    element->prev = list->last;
    if(list->last)
	list->last->next = element;
    list->last = element;
    if(!list->first)
	list->first = element;

    element->list = list;
}

void list_delete(list_head* list, list_element* element)
{
    list_iterator* iter;
    
    if(element->list != list)
    {
	ring_log(0, "delete from wrong list\n");
	return;
    }

    if(list->iters)
	for(iter = (list_iterator*) list->iters->first ; iter ;
	    iter = (list_iterator*) iter->link.next)
	    iter_update(iter, element);

    if(element->prev)
	element->prev->next = element->next;
    else
	list->first = element->next;

    if(element->next)
	element->next->prev = element->prev;
    else
	list->last = element->prev;

    element->next = 0;
    element->prev = 0;
    element->list = 0;
}

list_element* list_find(list_head* list, list_find_func func, void* extra)
{
    list_element* elem;
    int	compare;
    
    START_ITER(iter, elem, list_element*, list)
    {
	if((compare = func(elem, extra)) == 0)
	    break;
	
	if(compare < 0)
	{
	    elem = 0;
	    break;
	}
    }
    END_ITER(iter);
    
    return elem;
}

void list_push(list_head* list, list_element* element)
{
    list_prepend(list, element);
}

list_element* list_pop(list_head* list)
{
    list_element* elem = list->first;
    
    if(elem)
	list_delete(list, elem);

    return elem;
}

list_iterator* __iter_new(list_head* list, char* file, int line)
{
    list_iterator*	iter;

    iter = (list_iterator*) __debug_calloc(sizeof(list_iterator), 1,
					   file, line);

    iter->file = file;
    iter->line = line;
    
    if(!list->iters)
    {
	CREATE(list->iters, list_head, 1);
	list_init(list->iters, 0);
    }
    
    list_push(list->iters, &iter->link);
    iter->list = list;
    
    return iter;
}

void iter_kill(list_iterator* iter)
{
    list_head*	list = iter->list;
    list_head*	iters = list->iters;
    
    list_delete(iters, &iter->link);
    FREE(iter);

    if(!iters->first)
	FREE(list->iters);
}

list_element* iter_first(list_iterator* iter)
{
    list_element*	elem;

    if((elem = iter->list->first) != 0)
	iter_upd_ptrs(iter, elem);
    
    return elem;
}

list_element* iter_last(list_iterator* iter)
{
    list_element*	elem;

    if((elem = iter->list->last) != 0)
	iter_upd_ptrs(iter, elem);

    return elem;
}

list_element* iter_next(list_iterator* iter)
{
    list_element* elem;

    if((elem = iter->next) != 0)
	iter_upd_ptrs(iter, elem);
    
    return elem;
}

list_element* iter_prev(list_iterator* iter)
{
    list_element* elem;
    
    if((elem = iter->prev) != 0)
	iter_upd_ptrs(iter, elem);
    
    return elem;
}

static void iter_update(list_iterator* iter, list_element* elem)
{
    if(elem == iter->next)
	iter->next = elem->next;
    else if(elem == iter->prev)
	iter->prev = elem->prev;
}

static void iter_upd_ptrs(list_iterator* iter, list_element* elem)
{
    iter->prev = elem->prev;
    iter->next = elem->next;
}
