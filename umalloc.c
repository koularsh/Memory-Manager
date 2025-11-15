#include "umalloc.h"
#include "csbrk.h"
#include <stdio.h>
#include <assert.h>
#include "ansicolors.h"

const char author[] = ANSI_BOLD ANSI_COLOR_RED "Arsh Koul ak54652" ANSI_RESET;

/*
 * The following helpers can be used to interact with the mem_block_header_t
 * struct, they can be adjusted as necessary.
 */

mem_block_header_t *free_heads[BIN_COUNT];


/*
 * select_bin - selects a free list bin to use based on the 
 * block size.
 */
mem_block_header_t* select_bin(size_t size) {
    // Student TODO (REQUIRED)
    if(size<128){
        return free_heads[0];
    }
    else if(size<256){
        return free_heads[1];
    }
    else if(size<512){
        return free_heads[2];
    }
    return free_heads[3];
}

/*
 * block_metadata - returns true if a block is marked as allocated.
 */
bool is_allocated(mem_block_header_t *block) {
    // Student TODO
    if(((block->block_metadata) & 1) == 1){
        return true;
    }
    return false;
}

/*
 * allocate - marks a block as allocated.
 */
void allocate(mem_block_header_t *block) {
    // Student TODO
    block->block_metadata ++;
}


/*
 * deallocate - marks a block as unallocated.
 */
void deallocate(mem_block_header_t *block) {
    // Student TODO
    block->block_metadata --;
}

/*
 * get_size - gets the size of the block.
 */
size_t get_size(mem_block_header_t *block) {
    // Student TODO
    return block->block_metadata >> 4;
}

/*
 * get_next - gets the next block.
 */
mem_block_header_t *get_next(mem_block_header_t *block) {
    // Student TODO
    return block->next;
}

/*
 * set_block_metadata
 * Optional helper method that can be used to initialize the fields for the 
 * memory block struct. 
 */
void set_block_metadata(mem_block_header_t *block, size_t size, bool alloc) {
    // Optional student todo
    block->block_metadata = size << 4;
    if(alloc){
        allocate(block);
    }
}

/*
 * get_payload - gets the payload of the block.
 */
void *get_payload(mem_block_header_t *block) {
    // Student TODO
    return (void*)(block +1);
}

/*
 * get_header - given a payload, returns the block.
 */
mem_block_header_t *get_header(void *payload) {
    // Student TODO
    return ((mem_block_header_t*)payload) -1;
}

/*
 * The following are helper functions that can be implemented to assist in your
 * design, but they are not required. 
 */

/*
 * find - finds a free block that can satisfy the umalloc request.
 */
mem_block_header_t *find(size_t payload_size) {
    // Student TODO
    mem_block_header_t *temp = select_bin(payload_size);
    while(temp != NULL && get_size(temp)<payload_size){
        temp = temp->next;
    }
    //If there is no availble block in this bin, check larger bins
    if(payload_size<512){
        return find(payload_size*2);
    }
    if(temp == NULL){
        temp = extend(16*PAGESIZE);
    }
    return temp;
}

/*
 * extend - extends the heap if more memory is required.
 */
mem_block_header_t *extend(size_t size) {
    // Student TODO
    mem_block_header_t *head = free_heads[3];
    mem_block_header_t* block = csbrk(size);
    set_block_metadata(block, size, false);
    block->block_metadata = block->block_metadata | 2;
    block->next = head;
    free_heads[3] = block;
    return block;
}

/*
 * split - splits a given block in parts, one allocated, one free.
 */
mem_block_header_t *split(mem_block_header_t *block, size_t new_block_size) {
    // Student TODO
    size_t new_size = ALIGN(new_block_size);
    mem_block_header_t * new_block = block + (get_size(block) - new_size)/16;
    set_block_metadata(new_block, new_size, true);
    //Mark the new block as last in heap if the orginal was
    if((block->block_metadata & 2) == 2){
        block->block_metadata -=2;
        new_block->block_metadata = new_block->block_metadata | 2;
    }
    mem_block_header_t *old = select_bin(get_size(block));
    block->block_metadata = (get_size(block) - new_size) << 4;
    int size = get_size(block);
    //If the block is smaller than the range of the bin it is in, move it
    if(select_bin(size) != old){
        //Remove it from its current bin
        if(old!=block){
            while(old->next != block){
                old = old->next;
            }
            old->next = old->next->next;
        }
        else{
            if(old == free_heads[0]){
                free_heads[0] = old->next;
            }
            else if(old == free_heads[1]){
                free_heads[1] = old->next;
            }
            else if(old == free_heads[2]){
                free_heads[2] = old->next;
            }
            else{
                free_heads[3] = old->next;
            }
        }

        //Add it to the correct bin
        mem_block_header_t *temp = select_bin(size);
        block->next = temp;
        if(size<128){
            free_heads[0] = block;
        }
        else if(size<256){
            free_heads[1] = block;
        }
        else if(size<512){
            free_heads[2] = block;
        }
        else{
            free_heads[3] = block;
        }
    }
    return new_block;
}

/*
 * coalesce - coalesces a free memory block with neighbors.
 */
mem_block_header_t *coalesce(mem_block_header_t *block) {
    // Student TODO
    mem_block_header_t *next_block = (mem_block_header_t*)(block + get_size(block)/16);
    //If it is not the last block in the heap and it is free
    if((block->block_metadata & 2) != 2 && !is_allocated(next_block)){
        block->block_metadata = (get_size(block) + get_size(next_block)) << 4;
        if((next_block->block_metadata & 2) == 2){
            block->block_metadata = block->block_metadata | 2;
        }
        mem_block_header_t *temp = select_bin(get_size(next_block));
        if(temp!=next_block){
            while(temp->next != next_block){
                temp = temp->next;
            }
            temp->next = temp->next->next;
        }
        else{
            if(temp == free_heads[0]){
                free_heads[0] = temp->next;
            }
            else if(temp == free_heads[1]){
                free_heads[1] = temp->next;
            }
            else if(temp == free_heads[2]){
                free_heads[2] = temp->next;
            }
            else{
                free_heads[3] = temp->next;
            }
        }
        coalesce(block);
    }
    return block;
}


/*
 * uinit - Used initialize metadata required to manage the heap
 * along with allocating initial memory.
 */
int uinit() {
    // Student TODO
    mem_block_header_t* block = csbrk(4*PAGESIZE);
    set_block_metadata(block, 4*PAGESIZE, false);
    block->block_metadata = block->block_metadata | 2;
    free_heads[3] = block;
    return 0;
}

/*
 * umalloc -  allocates size bytes and returns a pointer to the allocated memory.
 */
void *umalloc(size_t size)
{
    // STUDENT TODO
    mem_block_header_t *block = find(size+16);
    //If the block found is more than 16 bytes bigger than the size requested, split it
    if(get_size(block) - (size+16) > 16){
        block = split(block, size+16);
    }
    //Otherwise allocate the whole thing
    else{
        allocate(block);
        mem_block_header_t *temp = select_bin(size+16);
        if(temp!=block){
            while(temp->next != block){
                temp = temp->next;
            }
            temp->next = temp->next->next;
        }
        else{
            if(temp == free_heads[0]){
                free_heads[0] = temp->next;
            }
            else if(temp == free_heads[1]){
                free_heads[1] = temp->next;
            }
            else if(temp == free_heads[2]){
                free_heads[2] = temp->next;
            }
            else{
                free_heads[3] = temp->next;
            }
        }

    }
	return get_payload(block);
}

/**
 * @param ptr the pointer to the memory to be freed,
 * must have been called by a previous malloc call
 * @brief frees the memory space pointed to by ptr.
 */
void ufree(void *ptr)
{
    // STUDENT TODO
    mem_block_header_t *block = get_header(ptr);
    if(is_allocated(block)){
        int size = get_size(block);
        deallocate(block);
        block = coalesce(block);
        size = get_size(block);
        mem_block_header_t *temp = select_bin(size);
        block->next = temp;
        if(size<128){
            free_heads[0] = block;
        }
        else if(size<256){
            free_heads[1] = block;
        }
        else if(size<512){
            free_heads[2] = block;
        }
        else{
            free_heads[3] = block;
        }

    }

}
