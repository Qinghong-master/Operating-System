#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

#define PRODUCER_NUM 5   //生产者数
#define CONSUMER_NUM 2   //消费者数

int data[5];             
int size=0;
int num=1;
int produc_id=0;

pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t  full=PTHREAD_COND_INITIALIZER;
pthread_cond_t  empty=PTHREAD_COND_INITIALIZER;

void print()
{
   int i;
   printf("\tline %2d:\t",num++);
   for(i=0; i<size; i++)
     printf("%d   ",data[i]);
   printf("\n");
}

void* producer(void *p) 
{
   char c;
   int i;

   long thd_pro_id=(long)pthread_self();
    
   for(c='A'; c<='C'; c++)         // 每个生产者最多生产3件商品 
   {   
     pthread_mutex_lock(&mutex);
     while(size==5) pthread_cond_wait(&full,&mutex);
     produc_id++;
     printf("Producer %ld PUSH %d\n",thd_pro_id,produc_id);
     data[size]=produc_id;
     usleep(100);
     size++;
     print();
     pthread_cond_broadcast(&empty);
     pthread_mutex_unlock(&mutex);
     usleep(2000);
   }  
}

void* consumer(void *p) 
{
  int i;
  long thd_con_id=(long)pthread_self();
  
  for(i=0; i<10; i++)           // 每个消费者最多取10件商品
  {       
    pthread_mutex_lock(&mutex);
    while(size==0)
      pthread_cond_wait(&empty,&mutex);
    printf("Consumer %ld POP %d\n",thd_con_id,data[size-1]);
    size--;
    print();
    pthread_cond_broadcast(&full);
    pthread_mutex_unlock(&mutex);
    usleep(4000);
  }
}

int main() 
{
   pthread_t Thrd_Prod[PRODUCER_NUM];	
   pthread_t Thrd_Cons[CONSUMER_NUM];

   int i;
   for(i=0;i<PRODUCER_NUM;i++)
     pthread_create(&Thrd_Prod[i],0,producer,0);
   
   for(i=0;i<CONSUMER_NUM;i++)
     pthread_create(&Thrd_Cons[i],0,consumer,0);
  
   for(i=0;i<PRODUCER_NUM;i++)
     pthread_join(Thrd_Prod[i],0);
   for(i=0;i<CONSUMER_NUM;i++)
     pthread_join(Thrd_Cons[i],0);
     
   pthread_mutex_destroy(&mutex);  
   pthread_cond_destroy(&full);		   
   pthread_cond_destroy(&empty);		
	
   return 0;
}
