#include <allocator.h>
#include <types.h>

//================================================================

static size_t pages_reserved = 0;
static size_t pages_allocated = 0;
extern uint8_t __heap_base[];

//================================================================

void allocator_reset()
{
	pages_allocated = 0;
}

void* allocator_allocate(size_t size)
{
	size_t pages_requested = (size + PAGE_SIZE) / PAGE_SIZE;
	size_t total_pages_needed = pages_allocated + pages_requested;
	
	if (total_pages_needed > pages_reserved)
	{
		__builtin_wasm_memory_grow(0, total_pages_needed);
		pages_reserved = total_pages_needed;
	}

	void* address = ((uint8_t*) __heap_base) + (pages_allocated * PAGE_SIZE);
	pages_allocated += pages_requested;
	
	return address;
}

//================================================================