#include "ffta.h"

typedef struct ListNode {
    u8 unknown_00[8];
    struct ListNode *next;
} ListNode;

typedef struct {
    u8 unknown_00[4];
    ListNode *head;
} List;

/* s32: its caller src/080213DC.c tests the count signed (cmp r0, #0; bgt at
 * 0x080213F4). */
s32 func_080C7B08(List *list)
{
    ListNode *node = list->head;
    s32 count = 0;

    while (node) {
        node = node->next;
        count++;
    }
    return count;
}
