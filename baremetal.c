#include <stdio.h>
#include <stddef.h>   // for size_t
#include <stdint.h>   // for uintptr_t

#define RAM_SIZE (100 * 1024)  // 100 KB total simulated RAM

/*
 * Block structure for our memory manager.
 * Each block will have a header that stores:
 * - size of the data area
 * - free flag
 * - pointer to the next block in memory
 */
typedef struct Block {
    size_t size;           // size of usable memory in this block
    int free;              // 1 = free, 0 = allocated
    struct Block *next;    // next block in the list
} Block;

/* Simulated RAM for bare-metal allocation */
static unsigned char memory[RAM_SIZE];

/* Pointer to the first block in memory */
static Block *freeList = NULL;

/* 
 * Initialize memory.
 * This creates a single free block that spans the entire RAM (minus header size).
 */
void init_memory() {
    freeList = (Block *)memory;
    freeList->size = RAM_SIZE - sizeof(Block);
    freeList->free = 1;
    freeList->next = NULL;
}

/*
 * Split a block into two parts if it's larger than needed.
 * This prevents wasting too much space in large blocks.
 */
void split_block(Block *block, size_t size) {
    Block *newBlock = (Block *)((unsigned char *)block + sizeof(Block) + size);
    newBlock->size = block->size - size - sizeof(Block);
    newBlock->free = 1;
    newBlock->next = block->next;

    block->size = size;
    block->next = newBlock;
}

/*
 * Allocate a memory block of given size.
 * Returns a pointer to the usable memory (after the header),
 * or NULL if no suitable block is found.
 */
void *allocate(size_t size) {
    if (size == 0 || size > RAM_SIZE - sizeof(Block)) {
        return NULL; // invalid size request
    }

    Block *curr = freeList;
    while (curr) {
        if (curr->free && curr->size >= size) {
            // If block is big enough, split it
            if (curr->size > size + sizeof(Block)) {
                split_block(curr, size);
            }
            curr->free = 0;
            return (unsigned char *)curr + sizeof(Block);
        }
        curr = curr->next;
    }
    return NULL; // no free block found
}

/*
 * Merge adjacent free blocks to reduce fragmentation.
 */
void merge_blocks() {
    Block *curr = freeList;
    while (curr && curr->next) {
        if (curr->free && curr->next->free) {
            curr->size += sizeof(Block) + curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
}

/*
 * Deallocate a block given its pointer.
 * The pointer must be one returned by allocate().
 */
void deallocate(void *ptr) {
    if (!ptr) return; // ignore NULL pointers

    Block *blockPtr = (Block *)((unsigned char *)ptr - sizeof(Block));
    blockPtr->free = 1;
    merge_blocks();
}

/*
 * Debug helper: prints the current memory block status.
 */
void print_memory_status() {
    Block *curr = freeList;
    printf("\n--- Memory Status ---\n");
    while (curr) {
        printf("Block at %p | size: %zu | free: %d\n", (void *)curr, curr->size, curr->free);
        curr = curr->next;
    }
    printf("---------------------\n");
}

/*
 * Test cases as per problem statement.
 */
int main() {
    init_memory();

    int *mem[100];

    // Sample allocations
    mem[0] = allocate(128);
    mem[1] = allocate(1024);
    mem[2] = allocate(4096);

    print_memory_status();

    // Deallocate mem[1]
    deallocate(mem[1]);
    print_memory_status();

    // Allocate again into freed space
    mem[1] = allocate(512);
    print_memory_status();

    return 0;
}

