#include "ffta.h"

/* Complete [0x0808F414, 0x0808F638): 548 bytes, 265 instructions, including
 * the literal pool at 0x0808F5F0.
 * Walks a node tree depth first (child, then next, then parent), draws every
 * node whose shape changed or that is flagged, gathers the bounds of its
 * parts, and links the visited nodes into the list at *head.
 * f0b557464e464546e0b48bb0071c8a4600200a9001225242099700210891002f
 * 00d1f7e0ae235b00f818016800290bd0914209d0b024640038190068904200d1
 * dfe03a1c0f1ceae7b0256d0078190068904200d1d5e0aa267600b819ac225200
 * b9180268086882420fd139882120084001280ad10a9b18040014012800dda7e0
 * 02200840002800d0a2e0aa246400e419a146ac256d00781900682060002800d1
 * 96e00020002405a9088016266e44b0463080a821490078180068002805d092f7
 * 63fc05a9424692f735fc0622b85e0823f95e0a243a5f05ab00255b5f46460025
 * 745f00944e46346801943c1c2e3402943c7d03947c7d04948ff7b4fb38880321
 * 084338800621785e0822b95e0a23fa5e06ac6d461a35009507ab0193231c8df7
 * f1f92e4e494608680022a15e05aa0023d25e891800242a5f454600242b5fd218
 * 3b7d7c7d00943d1c403501953468b2f077fe3a1c3e321070a0267600b919a868
 * 8860e868c860386c0860686848601035012080460a9909048946137898451dda
 * bc19a168a868814200dba060bb1919682868814200db1860bb19d968e8688142
 * 00dcd860bb1959686868814200dc586001208044103511788845e2db3888084a
 * 111c08403880802040024844000c0a9053461868002805d11f6008e020403908
 * dfff0000089cb4256d00601907600897b0267600b8190068002802d03a1c071c
 * 0de70998874205d03a1cb22149005018076804e70bb038bc9846a146aa46f0bc
 * 01bc0047
 */

/* The callee behind data_08394020 (IWRAM 0x03006414, ROM copy 0x08A38FC8) fills
 * each part as x at +8, x + width at +C, y at +0, y + height at +4
 * (0x08A390A8..0x08A390BE). */
typedef struct {
    s32 top;
    s32 bottom;
    s32 left;
    s32 right;
} Bounds0808F414;

typedef struct Node0808F414 {
    u16 flags;
    u8 unknown_02[4];
    s16 x;
    s16 y;
    s16 z;
    u8 unknown_0c[8];
    u8 option_14;
    u8 option_15;
    u8 unknown_16[0x18];
    u8 results[0x10];
    u8 part_count;
    u8 unknown_3f;
    Bounds0808F414 parts[16];
    /* One record.  The ROM forms its address, node + 0x140, before it adds a
     * member's offset (0x0808F570-0x0808F574, 0x0808F594-0x0808F596). */
    Bounds0808F414 bounds[1];
    const u32 *source;
    void *shape;
    void *pending_shape;
    struct Node0808F414 *child;
    struct Node0808F414 *next;
    struct Node0808F414 *parent;
    struct Node0808F414 *link;
} Node0808F414;

/* Stores the smaller (larger) of a and b in result.  The loop below passes the
 * bound itself as both result and a.  The ROM keeps the bound on a strict
 * compare (blt at 0x0808F59C and 0x0808F5A8, bgt at 0x0808F5B4 and 0x0808F5C0)
 * and stores only the part's value; the arm that stores the bound back leaves
 * no store.  Its trace is the base node + 0x140, which the ROM computes again
 * after each of the first three compares (0x0808F5A0, 0x0808F5AC,
 * 0x0808F5B8). */
#define SET_MIN(result, a, b) ((a) < (b) ? ((result) = (a)) : ((result) = (b)))
#define SET_MAX(result, a, b) ((a) > (b) ? ((result) = (a)) : ((result) = (b)))

extern const void *func_08021D9C(const u32 *value);
extern void func_08021D48(const void *context, s16 *x, s16 *y);
/* The five halfwords are passed sign-extended (0x0808F4E0-0x0808F4F4), so this
 * caller saw signed parameters; src/0801EC78.c has u16. */
extern void func_0801EC78(s16 first, s16 second, s16 third, s16 fourth, s16 fifth,
                          void *list, u8 *results, u8 first_option, u8 second_option);
extern void func_0801C918(s16 x, s16 y, s16 z, s16 *screen_x, s16 *screen_y,
                          s16 *depth);
extern s32 (*data_08394020)(void *shape, s32 x, s32 y, u8 first_option,
                           u8 second_option, Bounds0808F414 *parts);

void func_0808F414(Node0808F414 *node, Node0808F414 **head)
{
    Node0808F414 *last;
    Node0808F414 *prev;
    Node0808F414 *root;
    s16 count;

    count = 0;
    prev = (Node0808F414 *)-1;
    root = node;
    last = 0;

    while (node != 0) {
        if (node->child != 0 && node->child != prev && node->next != prev) {
            prev = node;
            node = node->child;
            continue;
        }
        if (node->next != prev) {
            if (node->shape != node->pending_shape || (node->flags & 0x21) != 1
                || (count <= 1 && !(node->flags & 2))) {
                node->shape = node->pending_shape;
                if (node->shape != 0) {
                    s16 offset_x = 0, offset_y = 0;
                    s16 screen_x, screen_y, depth;
                    s32 i;
                    Bounds0808F414 *part;

                    if (node->source != 0)
                        func_08021D48(func_08021D9C(node->source), &offset_x, &offset_y);
                    func_0801EC78(node->x, node->y, node->z, offset_x, offset_y,
                                  node->shape, node->results, node->option_14,
                                  node->option_15);
                    node->flags |= 3;
                    func_0801C918(node->x, node->y, node->z, &screen_x, &screen_y, &depth);
                    node->part_count = data_08394020(node->shape, screen_x + offset_x,
                                                     screen_y + offset_y, node->option_14,
                                                     node->option_15, node->parts);
                    part = node->parts;
                    node->bounds->left = part->left;
                    node->bounds->right = part->right;
                    node->bounds->top = part->top;
                    node->bounds->bottom = part->bottom;
                    part++;
                    for (i = 1; i < node->part_count; i++, part++) {
                        SET_MIN(node->bounds->left, node->bounds->left, part->left);
                        SET_MIN(node->bounds->top, node->bounds->top, part->top);
                        SET_MAX(node->bounds->right, node->bounds->right, part->right);
                        SET_MAX(node->bounds->bottom, node->bounds->bottom, part->bottom);
                    }
                    node->flags &= ~0x20;
                    count++;
                }
            }

            if (*head == 0)
                *head = node;
            else
                last->link = node;
            last = node;
            if (node->next != 0) {
                prev = node;
                node = node->next;
                continue;
            }
        }
        if (node == root)
            break;
        prev = node;
        node = node->parent;
    }
}
