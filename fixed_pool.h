#ifndef __FIXED_POOL_H
#define __FIXED_POOL_H

#include <stddef.h>
#include <pthread.h>

typedef struct{
	void *memory_start;//整个大内存块的起始地址
	void *free_list;//始终指向第一个可用的空闲地址

	size_t block_size;//每个块的大小
	size_t total_blocks;//总共块数

	pthread_mutex_t mutex;//保护中央链表的互斥锁
}CentralPool;

typedef struct{
	CentralPool *central; //归属的中央仓库
	void *free_list; //本地空闲表头

	int cache_count; //本地存储块数
	int cache_limit; //本地最大缓存数量
}ThreadCache;

CentralPool *mp_create_central(size_t block_size,size_t total_blocks);
void mp_init_thread_cache(CentralPool *central,int limit);
void *mp_alloc();
void mp_free(void *ptr);
void mp_destroy(CentralPool *pool);

#endif
