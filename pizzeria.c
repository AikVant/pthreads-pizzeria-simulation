#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include "pizzeria.h"


int main(int argc, char* argv[]) {
	
	typedef struct pass_argument{
	int index;
	unsigned int seed;
	} pass_arg;

    if (argc != 3) {
		printf("ERROR: Provide two arguments.\n");
		return -1;
	}
    unsigned int Ncust = atoi(argv[1]);
    unsigned int seed = atoi(argv[2]);

    //initialize array for threads
    pthread_t *customers = malloc(sizeof(pthread_t) * Ncust);
    if (customers == NULL) {
        printf("Error, memory not allocated.\n");
        return -1;
	}
    //initialize array for index
    int *index = malloc(sizeof(int) * Ncust);
    if (index == NULL) {
        printf("Error, memory not allocated.\n");
        return -1;
	}
	
    //initialize mutex
    mutex_init(&mutexCharge);
    mutex_init(&mutexTime);
	mutex_init(&mutexCook);
	mutex_init(&mutexOven);
	mutex_init(&mutexPack);
	mutex_init(&mutexDeliver);
    mutex_init(&mutexPrint);
	
    //initialize condition variables
	cond_init(&condCook);
	cond_init(&condOven);
	cond_init(&condPack);
	cond_init(&condDeliver);
	
    //pthread create
    for (int i = 0; i < Ncust; i ++){
    	index[i] = i + 1;
    	pass_arg *arg = malloc(sizeof(pass_arg));
    	arg->index = index[i];
        arg->seed = seed + arg->index;

        if (pthread_create(&customers[i], NULL, &customer, arg) != 0){
            perror("Error at creating thread");
        }
    }

    for (int i = 0; i < Ncust; i ++){
        if (pthread_join(customers[i], NULL) != 0){
            perror("Error at joining thread");
        }
    }
    printf("---------------------------------\n");
    printf("----------FINAL RESULTS----------\n");
    printf("---------------------------------\n");
    // print first bullet
    printf("* Total income: %d euros\n", income);
	printf("* Total number of successful orders: %d\n", order_success);
	printf("* Total number of failed orders: %d\n", order_fail);
	printf("* Total number of plain pizzas sold: %d\n", pizzes_plain);
	printf("* Total number of special pizzas sold: %d\n", pizzes_special);
	
	//print second bullet
	printf("* The average customer service time is %0.lf minutes.\n", sum_service/count_succeed);
	printf("* The max customer service time is %0.lf minutes.\n", max_service);	
	
	//print third bullet
	printf("* The average order cooling time is %0.lf minutes.\n", sum_cooling/count_succeed);
	printf("* The max order cooling time is %0.lf minutes.\n", max_cooling);

    //free mutex
    mutex_destroy(&mutexCharge);
    mutex_destroy(&mutexTime);
    mutex_destroy(&mutexCook);
    mutex_destroy(&mutexOven);
    mutex_destroy(&mutexPack);
    mutex_destroy(&mutexDeliver);
    mutex_destroy(&mutexPrint);
	
    //free condition variables
    cond_destroy(&condCook);
    cond_destroy(&condOven);
    cond_destroy(&condPack);
    cond_destroy(&condDeliver);
	
    //free alloc space
    free(customers);
    free(index);

    return 0;
}

void* customer(void* arg){
	typedef struct pass_argument{
		int index;
		unsigned int seed;
	} pass_arg;
	
	double exec_time;
	
    pass_arg argument = *(pass_arg*)arg;
    unsigned int id = argument.index;
    unsigned int seed = argument.seed;
    
	//the first customer doesn't wait
    sleep(wait_connection);

    //customer's connection - order - payment
    
	//time when the execution of an order starts
    if(clock_gettime(CLOCK_REALTIME, &start_order) == -1) {
      perror("clock gettime");
      exit(EXIT_FAILURE);
    }
	
    //number of pizzas a customer orders
    int num_of_pizzes = (rand_r(&seed) % Norderhigh) + Norderlow;
    struct order pizzes = orders(num_of_pizzes, &id, &seed);
    
    mutex_lock(&mutexPrint, &id); //lock print
    printf("* Order %3d: %d pizzes have been ordered. (%d plain, %d special)\n", id, num_of_pizzes, pizzes.plain, pizzes.special);
    mutex_unlock(&mutexPrint, &id); // nlock print

    //credit card charge
    int card_charge = (rand_r(&seed) % Tpaymenthigh) + Tpaymentlow;
    int succeed = charge(card_charge, &id, &seed); //return values 0 for failing charge or 1 for succeeding charge
    if (succeed){
        int charge = pizzes.plain * Cplain + pizzes.special *Cspecial; //charge to the specific card
		pthread_mutex_lock(&mutexCharge);
		income += charge;
		pizzes_plain += pizzes.plain;
		pizzes_special += pizzes.special;
		pthread_mutex_unlock(&mutexCharge);
		order_success++;
     	
		mutex_lock(&mutexPrint, &id); //lock print
        printf("* Order %3d: Connection succeeded. Charge: %d euros.\n", id, charge);
        mutex_unlock(&mutexPrint, &id); //unlock print
        
    }else{
        //print
        mutex_lock(&mutexPrint, &id); //lock print
        printf("* Order %3d: Connection failed.\n", id);
        mutex_unlock(&mutexPrint, &id); //unlock print
        
		order_fail++;
		free(arg);
        pthread_exit(&id);
    }
   
   //every customer other than the first, wait for a random amount of time between 
   //Torderlow and Torderhigh
    wait_connection = (rand_r(&seed) % Torderhigh) + Torderlow;
    
    //cooking
    cook(num_of_pizzes, &id);
	
	//baking
    oven(num_of_pizzes, &id);
    
	//time when the cooling of an order starts
    if(clock_gettime( CLOCK_REALTIME, &start_cooling) == -1) {
      perror("clock gettime");
      exit(EXIT_FAILURE);
    }
    
    //packing
    pack(num_of_pizzes, &id);

	//delivering
	double cool_time = deliver(num_of_pizzes, &id, &seed);
	
	//total execution time of an order, from the moment the customer appears, until 
	//the deliverer arrives at the respective destination
    exec_time = (end_cooling.tv_sec - start_order.tv_sec) + (end_cooling.tv_nsec - start_order.tv_nsec) / BILLION;
    
   //computes the average execution and cooling time of all the orders
    if (succeed){
    	pthread_mutex_lock(&mutexTime);
    	sum_service += exec_time;
    	sum_cooling += cool_time;
    	count_succeed += 1;
    	if (exec_time > max_service)
    		max_service = exec_time;
    	if (cool_time > max_cooling)
    		max_cooling = cool_time;
    	pthread_mutex_unlock(&mutexTime);
    }
        
    //free memomory allocation for struct pass_arg
    free(arg);
    return NULL;
}

//decides which of the pizzas a customer orders will be plain and which will be special
struct order orders(int num_of_pizzes, unsigned int *id, unsigned int *seed){
    struct order pizzes;
    pizzes.plain = 0;
    pizzes.special = 0;
    
    double prob;
    for (int i = 0; i < num_of_pizzes; i++){
        prob = (double) rand_r(&(*seed)) / RAND_MAX; //generate a random number between 0 and 1
        if (prob <= Pplain){
            pizzes.plain++;
        }else{
            pizzes.special++;
        }
    }
    return pizzes;
}

//decides if the payment of the order will be successful 
int charge(int try_connection, unsigned int *id, unsigned int *seed){
    double prob;
    int res = 1; //boolean variable
    
    for (int i = 0; i < try_connection; i++){
        prob = (double) rand_r(&(*seed)) / RAND_MAX; //generate a random number between 0 and 1
        if (prob <= Pfail)
            res = 0; 	
    }
    return res;
}

void cook(int num_of_pizzes, unsigned int *id){
		
	mutex_lock(&mutexCook, (unsigned int*)id); //lock cook
	while (cooks == 0) {
		printf("* No cooks available, order %d blocked\n", *id);
		wait(&condCook, &mutexCook, (unsigned int*)id); //wait cook
	}
	printf("* Order %3d: is being prepared\n", *id);
	cooks--;
	mutex_unlock(&mutexCook, (unsigned int*)id); //unlock cook
	sleep(Tprep*num_of_pizzes);
	
	mutex_lock(&mutexPrint, (unsigned int*)id); //lock print
	printf("* Order %3d: has been prepared\n", *id);
	mutex_unlock(&mutexPrint, (unsigned int*)id); //unlock print
   
	mutex_lock(&mutexCook, (unsigned int*)id); //lock cook
	cooks++;
	signal(&condCook, (unsigned int*)id); //signal cook
	mutex_unlock(&mutexCook, (unsigned int*)id); //unlock cook
}

void oven(int num_of_pizzes, unsigned int *id) {
	
	mutex_lock(&mutexOven,(unsigned int*)id); //lock oven
	while (num_of_pizzes > ovens) {
		printf("* Not enough ovens, order %d blocked\n", *id);
		wait(&condOven, &mutexOven, (unsigned int*)id); //wait oven
	}
    printf("* Order %3d: is being baked\n", *id);
    ovens -= num_of_pizzes;
    mutex_unlock(&mutexOven, (unsigned int*)id); //unlock oven
	
    sleep(Tbake);
    
    mutex_lock(&mutexPrint, (unsigned int*)id); //lock print
	printf("* Order %3d: has been baked\n", *id);
	mutex_unlock(&mutexPrint, (unsigned int*)id); //unlock print
	
    mutex_lock(&mutexOven, (unsigned int*)id); //lock oven
	ovens += num_of_pizzes;
	//broadcast is required because an order may ask for more than one pizza, and each pizza needs its own oven
	broadcast(&condOven, (unsigned int*)id); //broadcast oven
	mutex_unlock(&mutexOven, (unsigned int *)id); //unlock oven  
}

void pack(int num_of_pizzes, unsigned int *id) {
	
    mutex_lock(&mutexPack, (unsigned int*)id); //lock pack
    while (packers == 0) {
        printf("* Not enough packers, order %d blocked\n", *id);
        wait(&condPack, &mutexPack, (unsigned int*)id); //wait pack
    }
    printf("* Order %3d: is being packed\n", *id);
	packers--;
	mutex_unlock(&mutexPack, (unsigned int*)id); //unlock pack
	
	sleep(Tpack*num_of_pizzes);

	mutex_lock(&mutexPrint, (unsigned int*)id); //lock print
	printf("* Order %3d: has been packed\n", *id);
	mutex_unlock(&mutexPrint, (unsigned int*)id); //unlock print
    
    mutex_lock(&mutexPack, (unsigned int*)id); //lock pack
	packers++;
	signal(&condPack, (unsigned int*)id); //signal pack
	mutex_unlock(&mutexPack, (unsigned int*)id); //unlock pack
}

double deliver(int num_of_pizzes, unsigned int *id, unsigned int *seed) {
	double cool_time;
	
	mutex_lock(&mutexDeliver, (unsigned int*)id); //lock deliver
    while (deliverers == 0) {
        printf("* Not enough deliverers, order %d blocked\n", *id);
        wait(&condDeliver, &mutexDeliver, (unsigned int*)id); //wait deliver
    }
	printf("* Order %3d: is being delivered\n", *id);
	deliverers--;
	mutex_unlock(&mutexDeliver, (unsigned int*)id); //unlock deliver
	
    int res = rand_r(&(*seed)) % Tdelhigh + Tdellow;
	sleep(res);
	
	mutex_lock(&mutexPrint, (unsigned int*)id); //lock print
	printf("* Order %3d: has been delivered\n", *id);
	mutex_unlock(&mutexPrint, (unsigned int*)id); //unlock print
	
	//time when the cooling and the execution of an order end
	if(clock_gettime( CLOCK_REALTIME, &end_cooling) == -1) {
      perror("clock gettime");
      exit(EXIT_FAILURE);
    }
    
	//total cooling time of an order, from the moment the order is baked (function oven), until 
	//the deliverer arrives at the respective destination
    cool_time = (end_cooling.tv_sec - start_cooling.tv_sec) + (end_cooling.tv_nsec - start_cooling.tv_nsec) / BILLION;
	
	//deliverer coming back
	sleep(res);
    mutex_lock(&mutexDeliver, (unsigned int*)id); //lock deliver
	deliverers++;
	signal(&condDeliver, (unsigned int*)id); //signal deliver
	mutex_unlock(&mutexDeliver, (unsigned int*)id); //unlock deliver
	
    return cool_time;
}

//mutex functions that also check if an error occurs
int mutex_init(pthread_mutex_t *mutex){
	int rc = pthread_mutex_init(mutex, NULL);
	if (rc != 0) {
		printf("Error: pthread_mutex_init returned %d\n", rc);
		return -1;
	}
	return 0;
}
int cond_init(pthread_cond_t *cond){
	int rc = pthread_cond_init(cond, NULL);
	if (rc != 0) {
		printf("Error: pthread_cond_init returned %d\n", rc);
		return -1;
	}
	return 0;
}
int mutex_destroy(pthread_mutex_t *mutex){
	int rc = pthread_mutex_destroy(mutex);
	if (rc != 0) {
		printf("Error: pthread_mutex_destroy returned %d\n", rc);
		return -1;
	}
	return 0;
}
int cond_destroy(pthread_cond_t *cond){
	int rc = pthread_cond_destroy(cond);
	if (rc != 0) {
		printf("Error: pthread_cond_destroy returned %d\n", rc);
		return -1;
    }
    return 0;
}
void mutex_lock(pthread_mutex_t *mutex, unsigned int *id){
	int rc = pthread_mutex_lock(mutex);
	if (rc != 0){
		printf("Error: pthread_mutex_lock returned %d\n", rc);
		pthread_exit(id);
	}
}
void mutex_unlock(pthread_mutex_t *mutex, unsigned int *id){
	int rc = pthread_mutex_unlock(mutex);
	if (rc != 0){
		printf("Error: pthread_mutex_lock returned %d\n", rc);
		pthread_exit(id);
	}
}
void wait(pthread_cond_t *cond, pthread_mutex_t *mutex, unsigned int *id){
	int rc = pthread_cond_wait(cond, mutex);
	if (rc != 0) {
		printf("Error: pthread_cond_wait returned %d\n", rc);
		pthread_exit(id);
    }
	
}
void signal(pthread_cond_t *cond, unsigned int *id){
	int rc = pthread_cond_signal(cond);
	if (rc != 0) {
		printf("Error: pthread_cond_signal returned %d\n", rc);
		pthread_exit(id);
    }
}
void broadcast(pthread_cond_t *cond, unsigned int *id){
	int rc = pthread_cond_broadcast(cond);
	if (rc != 0) {
		printf("Error: pthread_cond_broadcast returned %d\n", rc);
		pthread_exit(id);
	}
}
