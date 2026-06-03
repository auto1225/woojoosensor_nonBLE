/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


                     Q U E U E    C O D E

GENERAL DESCRIPTION
	a queue to put and get some items.
  
EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2023 by CS INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/* <EJECT> */
/*===========================================================================
                        EDIT HISTORY FOR MODULE

when           who     what, where, why
--------       ---     ----------------------------------------------------------

===========================================================================*/

/* <EJECT> */
/*===========================================================================

                     INCLUDE FILES FOR MODULE

===========================================================================*/
#include "user_queue.h"
#include <stddef.h>

/*===========================================================================
FUNCTION q_init
 
DESCRIPTION
    
DEPENDENCIES  
 
SIDE EFFECTS
  
===========================================================================*/
q_type* q_init(
	q_type  *q_ptr  // Ptr to queue to be initialized. 
)
{
	q_ptr->link.next_ptr = (q_link_type *)(&q_ptr->link);  // Points to q link. 

	q_ptr->link.prev_ptr = (q_link_type *)(&q_ptr->link);  // Points to q link. 

	q_ptr->cnt = 0;  // Mark queue as empty. 

	return ( q_ptr );  // Simply return a pointer to the queue. 
} /* END q_init */


/*===========================================================================
FUNCTION q_link
 
DESCRIPTION
    
DEPENDENCIES  
 
SIDE EFFECTS
  
===========================================================================*/
q_link_type* q_link(
	void         *item_ptr,  // Ptr to item or variable containing link. 
	q_link_type  *link_ptr   // Ptr to link field within variable. 
)
{
	link_ptr->next_ptr = NULL;       // No next link. 
	return ( link_ptr );
} /* END q_link */

/*===========================================================================
FUNCTION q_put
 
DESCRIPTION
    
DEPENDENCIES  
 
SIDE EFFECTS
  
===========================================================================*/
void q_put(
	q_type       *q_ptr,    // Ptr to queue. 
	q_link_type  *link_ptr  //Ptr to item link to use for queueing. 
)
{
	link_ptr->next_ptr = (q_link_type *)&q_ptr->link;  // Update item link fields. 
	q_ptr->link.prev_ptr->next_ptr = link_ptr;  // Update queue fields. 
	q_ptr->link.prev_ptr = link_ptr;
	q_ptr->cnt++;  // Tally up a new item on queue. 

} /* END q_put */

/*===========================================================================
FUNCTION q_get
 
DESCRIPTION
    
DEPENDENCIES  
 
SIDE EFFECTS
  
===========================================================================*/
void* q_get(
	q_type  *q_ptr  // Ptr to queue. 
)
{
	q_link_type  *link_ptr;  // For returning value. 
	q_link_type  *ret_ptr=NULL;  // For returning value. 

	link_ptr = q_ptr->link.next_ptr;  // Get ptr to 1st queue item. 

	if ( q_ptr->cnt > 0 )  // Is queue non-empty?
	{
		q_ptr->link.next_ptr = link_ptr->next_ptr;  // Update queue ptr.

		if (link_ptr->next_ptr == (q_link_type *)q_ptr)
		{
			q_ptr->link.prev_ptr = (q_link_type *)(&q_ptr->link);
		}

		q_ptr->cnt--;  // Drop count of queued items. 

		link_ptr->next_ptr = NULL;  // Mark item as no longer in a queue. 
		ret_ptr = link_ptr;
	}

	return (void *)ret_ptr;
} /* END q_get */

/*===========================================================================
FUNCTION q_cnt
 
DESCRIPTION
    
DEPENDENCIES  
 
SIDE EFFECTS
  
===========================================================================*/
int q_cnt(
	q_type  *q_ptr  // Ptr to queue. 
)
{
	return ( q_ptr->cnt );
} /* END q_cnt */

/*===========================================================================
FUNCTION q_next
 
DESCRIPTION
    
DEPENDENCIES  
 
SIDE EFFECTS
  
===========================================================================*/
void* q_next(
	q_type  *q_ptr,           // Ptr to queue. 
	q_link_type  *q_link_ptr  // Ptr to current link. 
)
{
	if ( (void *) q_link_ptr->next_ptr != (void *) q_ptr )
	{
		return (q_link_ptr->next_ptr );
	}
	else
	{
		return ( NULL );
	}

} /* END q_next */

/*===========================================================================
FUNCTION q_check
 
DESCRIPTION
    
DEPENDENCIES  
 
SIDE EFFECTS
  
===========================================================================*/
void* q_check(
	q_type  *q_ptr// Ptr to queue. 
)
{
	q_link_type  *link_ptr;  // For returning value. 
	q_link_type  *ret_ptr=NULL;  // For returning value. 

	link_ptr = q_ptr->link.next_ptr;  // Get ptr to 1st queue item.

	if (q_ptr->cnt >0)
		ret_ptr = link_ptr;

	return  (void *)ret_ptr ;  // Return ptr to head item. 
} /* END q_get */

/*===========================================================================
FUNCTION q_delete
 
DESCRIPTION
    
DEPENDENCIES  
 
SIDE EFFECTS
  
===========================================================================*/
void q_delete(
	q_type       *q_ptr,          // Ptr to the Queue 
	q_link_type  *q_delete_ptr   // Ptr to link of item to delete 
)
{
	q_link_type *link_ptr;
	q_type *real_q_ptr;

	real_q_ptr = q_ptr;

	for ( link_ptr=(q_link_type *) real_q_ptr;
		link_ptr->next_ptr != q_delete_ptr;
		link_ptr=link_ptr->next_ptr)
	{ }

	link_ptr->next_ptr = q_delete_ptr->next_ptr;

	if (link_ptr->next_ptr == (q_link_type *) real_q_ptr)
	{
		real_q_ptr->link.prev_ptr = link_ptr;
	}

	q_ptr->cnt--;  // One less item on queue. 
	q_delete_ptr->next_ptr = NULL;

	return;
} /* END q_delete */


/*===========================================================================
FUNCTION q_linear_search
 
DESCRIPTION
    
DEPENDENCIES  
 
SIDE EFFECTS
  
===========================================================================*/
void* q_linear_search(
	q_type             *q_ptr,
	q_compare_func_type compare_func,
	void               *compare_val
)
{
	q_generic_item_type *item_ptr = NULL;

	item_ptr = (q_generic_item_type*)q_check( q_ptr );

	while( item_ptr != NULL )
	{
		if( compare_func( item_ptr, compare_val ) != 0 )
		{
			return item_ptr;
		}
		item_ptr = (q_generic_item_type*)q_next( q_ptr, &item_ptr->link );
	} 
	/* END while traversing the queue */

	return NULL;
} /* END q_linear_search */

