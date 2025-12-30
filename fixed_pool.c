#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fixed_pool.h"

#define MIN_BLOCK_SIZE  sizeof(void *)

static __thread ThreadCache g_tcache = {0};

CentralPool *mp_create_central(size_t block_size,size_t total_blocks)
{
	if(block_size < MIN_BLOCK_SIZE)
	{
		block_size = MIN_BLOCK_SIZE;
	}

	CentralPool *pool = (CentralPool *)malloc(sizeof(CentralPool));
	if(!pool)
	{
		return NULL;
	}

	size_t total_size = block_size * total_blocks;
	pool->memory_start = malloc(total_size);
	if(!pool->memory_start)
	{
		free(pool);
		return NULL;
	}

	pool->block_size = block_size;
	pool->total_blocks = total_blocks;

	char *ptr = (char *)pool->memory_start;
	for(size_t i=0;i<total_blocks-1;i++)
	{
		void *curr = ptr + i * block_size;
		void *next = ptr + (i + 1) * block_size;

		*(void **)curr = next;
	}

	void *last = ptr + (total_blocks - 1) * block_size;
	*(void **)last = NULL;

	pool->free_list = pool->memory_start;

	if(pthread_mutex_init(&pool->mutex,NULL) != 0)
	{
		free(pool->memory_start);
		free(pool);
		return NULL;
	}

	return pool;
}

void mp_init_thread_cache(CentralPool *central,int limit)
{
	g_tcache.central = central;
	g_tcache.cache_count = 0;
	g_tcache.cache_limit = limit;
	g_tcache.free_list = NULL;
}

static int fetch_from_central(int n)
{
	CentralPool *pool = g_tcache.central;

	pthread_mutex_lock(&pool->mutex);
	
	//如果中央仓库也是空的，那就不能分配给线程本地
	if(pool->free_list == NULL)
	{
		pthread_mutex_unlock(&pool->mutex);
		return 0;
	}

	void *first = pool->free_list;
	void *curr = first;
	int fetch_count = 1;
	
	while(fetch_count < n && *(void **)curr != NULL)
	{
		curr = *(void **)curr;
		fetch_count++;
	}

	pool->free_list = *(void **)curr;

	*(void **)curr = NULL;

	pthread_mutex_unlock(&pool->mutex);
			
	g_tcache.free_list = first;
	g_tcache.cache_count += fetch_count;

	return fetch_count;
}

void *mp_alloc()
{
	if(g_tcache.free_list == NULL)
	{
		fetch_from_central(g_tcache.cache_limit / 2);
		
		if(g_tcache.free_list == NULL)
		{
			return NULL;
		}
	}

	void *block = g_tcache.free_list;

	g_tcache.free_list = *(void **)block;

	g_tcache.cache_count--;

	return block;
}

static void return_to_central(void *start,void *end,int n)
{
	CentralPool *pool = g_tcache.central;
	pthread_mutex_lock(&pool->mutex);

	*(void **)end = pool->free_list;

	pool->free_list = start;

	pthread_mutex_unlock(&pool->mutex);
}

void mp_free(void *ptr)
{
	if(ptr == NULL) return;

	*(void **)ptr = g_tcache.free_list;
	g_tcache.free_list = ptr;
	g_tcache.cache_count++;

	if(g_tcache.cache_count > g_tcache.cache_limit)
	{
		int move_count = g_tcache.cache_limit / 2;

		void *start = g_tcache.free_list;
		void *curr = start;

		for(int i=0;i<move_count-1;i++)
		{
			curr = *(void **)curr;
		}

		void *new_local_head = *(void **)curr;

		return_to_central(start,curr,move_count);

		g_tcache.free_list = new_local_head;
		g_tcache.cache_count -= move_count;
	}
}

void mp_destroy(CentralPool *pool)
{
	pthread_mutex_destroy(&pool->mutex);
	free(pool->memory_start);
	free(pool);
}
