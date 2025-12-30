#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include "fixed_pool.h"

#define THREAD_NUM 4
#define COUNT 1000000
#define BLOCK_SIZE 16

CentralPool *g_central_pool;

void *test_pool(void *arg)
{
	mp_init_thread_cache(g_central_pool, 1000);

	for(int i=0;i<COUNT;i++)
	{
		void *p = mp_alloc();
		if(p == NULL)
		{
			printf("内存池已空\n");
			break;
		}
		*(int *)p = i;
		mp_free(p);
	}
	return NULL;
}

void *test_malloc(void *arg)
{
	for(int i=0;i<COUNT;i++)
	{
		void *p = malloc(BLOCK_SIZE);
		if(p == NULL)
		{
			break;
		}
		*(int *)p = i;
		free(p);
	}
	return NULL;
}

int main()
{
	pthread_t t[THREAD_NUM];
	double time_pool,time_sys;
	clock_t start,end;

	printf("线程数：%d   单线程次数：%d   块大小：%d\n",THREAD_NUM,COUNT,BLOCK_SIZE);

	g_central_pool = mp_create_central(BLOCK_SIZE,THREAD_NUM * COUNT + 10000);
	if (!g_central_pool) 
	{
        perror("Create Central Pool Failed");
        return 1;
    }

	start = clock();

	for(int i=0;i<THREAD_NUM;i++) pthread_create(&t[i],NULL,test_pool,NULL);
	for(int i=0;i<THREAD_NUM;i++) pthread_join(t[i],NULL);

	end = clock();

	time_pool = (double)(end - start) / CLOCKS_PER_SEC;
	printf("内存池耗时%f秒\n",time_pool);

	mp_destroy(g_central_pool);//销毁内存池

	start = clock();
	
	for(int i=0;i<THREAD_NUM;i++) pthread_create(&t[i],NULL,test_malloc,NULL);
	for(int i=0;i<THREAD_NUM;i++) pthread_join(t[i],NULL);

	end = clock();

	time_sys = (double)(end - start) / CLOCKS_PER_SEC;
	printf("malloc耗时%f秒\n",time_sys);

	return 0;
}
