#include <time.h>

#define Ncook           2       /* cookers */
#define Noven           15      /* ovens */
#define Npacker         2       /* packers */
#define Ndeliver        10      /* deliverers */
#define Torderlow       1       /* min */
#define Torderhigh      3       /* min */
#define Norderlow       1       /* pizzes */
#define Norderhigh      5       /* pizzes */
#define Pplain          0.6     /* 60% */
#define Tpaymentlow     1       /* min */
#define Tpaymenthigh    3       /* min */
#define Pfail           0.1     /* 10% */
#define Cplain          10      /* euros */
#define Cspecial        12      /* euros */
#define Tprep           1       /* min */
#define Tbake           10      /* min */
#define Tpack           1       /* min */
#define Tdellow         5       /* min */
#define Tdelhigh        15      /* min */

#define BILLION  1000000000L;
struct timespec start_order, end_order;
struct timespec start_cooling, end_cooling;

struct order{
    int plain;
    int special;
};

double sum_service = 0;
int count_succeed = 0;
double max_service = -1;
double sum_cooling = 0;
double max_cooling = -1;
int pizzes_plain = 0;
int pizzes_special = 0;
int income = 0;
int wait_connection = 0;
int order_success = 0;
int order_fail = 0;

//available recourses at the start
unsigned int cooks = Ncook;
unsigned int ovens = Noven;
unsigned int packers = Npacker;
unsigned int deliverers = Ndeliver;

pthread_mutex_t mutexCharge;
pthread_mutex_t mutexTime;
pthread_mutex_t mutexCook;
pthread_mutex_t mutexOven;
pthread_mutex_t mutexPack;
pthread_mutex_t mutexDeliver;
pthread_mutex_t mutexPrint;

pthread_cond_t condCook;
pthread_cond_t condOven;
pthread_cond_t condPack;
pthread_cond_t condDeliver;

void* customer(void* arg);
struct order orders(int num_of_pizzes, unsigned int *id, unsigned int *seed);
int charge(int try_connection, unsigned int *id, unsigned int *seed);
void cook(int num_of_pizzes, unsigned int *id);
void oven(int num_of_pizzes, unsigned int *id);
void pack(int num_of_pizzes, unsigned int *id);
double deliver(int num_of_pizzes, unsigned int *id, unsigned int *seed);
int mutex_init(pthread_mutex_t *mutex);
int cond_init(pthread_cond_t *cond);
int mutex_destroy(pthread_mutex_t *mutex);
int cond_destroy(pthread_cond_t *cond);
void mutex_lock(pthread_mutex_t *mutex, unsigned int *id);
void mutex_unlock(pthread_mutex_t *mutex, unsigned int *id);
void wait(pthread_cond_t *cond, pthread_mutex_t *mutex, unsigned int *id);
void signal(pthread_cond_t *cond, unsigned int *id);
void broadcast(pthread_cond_t *cond, unsigned int *id);

