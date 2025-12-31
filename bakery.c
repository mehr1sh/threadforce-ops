#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

// bakery capacity constraints from problem statement
#define MAX_CUSTOMERS_TOTAL 25
#define SOFA_CAPACITY 4
#define NUM_CHEFS 4
#define OVEN_CAPACITY 4
#define MAX_INPUT_CUSTOMERS 50

typedef enum {
    WAITING_TO_ENTER,
    ENTERED,
    ON_SOFA,
    REQUESTED_CAKE,
    CAKE_READY,
    PAID,
    LEFT
} customer_state_t;

typedef struct {
    int id;
    int arrival_time;
    customer_state_t state;
    int assigned_chef;
    pthread_t thread;
} customer_t;

typedef struct {
    int id;
    pthread_t thread;
} chef_t;

static pthread_mutex_t bakery_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t space_available = PTHREAD_COND_INITIALIZER;
static pthread_cond_t sofa_available = PTHREAD_COND_INITIALIZER;
static pthread_cond_t work_available = PTHREAD_COND_INITIALIZER;
static pthread_cond_t cake_done = PTHREAD_COND_INITIALIZER;
static pthread_cond_t payment_done = PTHREAD_COND_INITIALIZER;

static int customers_inside = 0;
static int customers_on_sofa = 0;
static int ovens_in_use = 0;
static int time_started = 0;
static int earliest_arrival = 0;
static int bakery_open = 1;

static customer_t customers[MAX_INPUT_CUSTOMERS];
static chef_t chefs[NUM_CHEFS];
static int total_customers = 0;

// simple fifo queue for ids
typedef struct node {
    int customer_id;
    struct node *next;
} node_t;

typedef struct {
    node_t *head;
    node_t *tail;
    int size;
} queue_t;

static queue_t standing_queue = {NULL, NULL, 0};
static queue_t sofa_queue = {NULL, NULL, 0};
static queue_t bake_queue = {NULL, NULL, 0};
static queue_t pay_queue = {NULL, NULL, 0};

static void queue_push(queue_t *q, int customer_id) {
    node_t *n = malloc(sizeof(node_t));
    n->customer_id = customer_id;
    n->next = NULL;
    if (q->tail) {
        q->tail->next = n;
        q->tail = n;
    } else {
        q->head = q->tail = n;
    }
    q->size++;
}

static int queue_pop(queue_t *q) {
    if (!q->head) return -1;
    int id = q->head->customer_id;
    node_t *tmp = q->head;
    q->head = q->head->next;
    if (!q->head) q->tail = NULL;
    free(tmp);
    q->size--;
    return id;
}

static int queue_contains(queue_t *q, int customer_id) {
    node_t *n = q->head;
    while (n) {
        if (n->customer_id == customer_id) return 1;
        n = n->next;
    }
    return 0;
}

static int get_current_time() {
    return earliest_arrival + (int)(time(NULL) - time_started);
}

static void sleep_duration(int seconds) {
    struct timespec ts = {seconds, 0};
    nanosleep(&ts, NULL);
}

static int find_customer_by_id(int customer_id) {
    for (int i = 0; i < total_customers; i++) {
        if (customers[i].id == customer_id) return i;
    }
    return -1;
}

/* ############## LLM Generated Code Begins ############## */
// customer thread implements the customer lifecycle
static void *customer_thread(void *arg) {
    customer_t *customer = (customer_t *)arg;
    int customer_id = customer->id;
    int idx = find_customer_by_id(customer_id);

    // wait until arrival time
    int delay = customer->arrival_time - earliest_arrival;
    if (delay > 0) sleep_duration(delay);

    // step 1 enter bakery
    pthread_mutex_lock(&bakery_mutex);
    while (customers_inside >= MAX_CUSTOMERS_TOTAL) {
        pthread_cond_wait(&space_available, &bakery_mutex);
    }
    customers_inside++;
    customers[idx].state = ENTERED;
    printf("%d Customer %d enters\n", get_current_time(), customer_id);
    fflush(stdout);
    pthread_mutex_unlock(&bakery_mutex);
    sleep_duration(1);

    // step 2 sit on sofa
    pthread_mutex_lock(&bakery_mutex);
    if (customers_on_sofa < SOFA_CAPACITY) {
        customers_on_sofa++;
        customers[idx].state = ON_SOFA;
        queue_push(&sofa_queue, customer_id);
        printf("%d Customer %d sits\n", get_current_time(), customer_id);
        fflush(stdout);
    } else {
        queue_push(&standing_queue, customer_id);
        while (!queue_contains(&sofa_queue, customer_id)) {
            pthread_cond_wait(&sofa_available, &bakery_mutex);
        }
        customers[idx].state = ON_SOFA;
        printf("%d Customer %d sits\n", get_current_time(), customer_id);
        fflush(stdout);
    }
    pthread_mutex_unlock(&bakery_mutex);
    sleep_duration(1);

    // step 3 request cake
    pthread_mutex_lock(&bakery_mutex);
    customers[idx].state = REQUESTED_CAKE;
    queue_push(&bake_queue, customer_id);
    printf("%d Customer %d requests cake\n", get_current_time(), customer_id);
    fflush(stdout);
    pthread_cond_broadcast(&work_available);
    pthread_mutex_unlock(&bakery_mutex);
    sleep_duration(1);

    // step 4 wait for cake ready
    pthread_mutex_lock(&bakery_mutex);
    while (customers[idx].state != CAKE_READY) {
        pthread_cond_wait(&cake_done, &bakery_mutex);
    }
    pthread_mutex_unlock(&bakery_mutex);

    // step 5 pay
    pthread_mutex_lock(&bakery_mutex);
    customers[idx].state = PAID;
    queue_push(&pay_queue, customer_id);
    printf("%d Customer %d pays\n", get_current_time(), customer_id);
    fflush(stdout);
    pthread_cond_broadcast(&work_available);
    pthread_mutex_unlock(&bakery_mutex);
    sleep_duration(1);

    // step 6 wait for payment to be processed
    pthread_mutex_lock(&bakery_mutex);
    while (queue_contains(&pay_queue, customer_id)) {
        pthread_cond_wait(&payment_done, &bakery_mutex);
    }
    
    // step 7 leave bakery
    customers[idx].state = LEFT;
    customers_on_sofa--;
    customers_inside--;
    printf("%d Customer %d leaves\n", get_current_time(), customer_id);
    fflush(stdout);

    // move waiting customer from standing to sofa if available
    if (standing_queue.size > 0 && customers_on_sofa < SOFA_CAPACITY) {
        int waiting_customer = queue_pop(&standing_queue);
        queue_push(&sofa_queue, waiting_customer);
        customers_on_sofa++;
        pthread_cond_broadcast(&sofa_available);
    }

    pthread_cond_broadcast(&space_available);
    pthread_mutex_unlock(&bakery_mutex);

    return NULL;
}
/* ############## LLM Generated Code Ends ################ */

/* ############## LLM Generated Code Begins ############## */
// chef thread handles baking and payment processing
static void *chef_thread(void *arg) {
    chef_t *chef = (chef_t *)arg;
    int chef_id = chef->id;

    while (bakery_open) {
        pthread_mutex_lock(&bakery_mutex);

        // priority 1 process payments first
        if (pay_queue.size > 0) {
            int customer_id = queue_pop(&pay_queue);
            printf("%d Chef %d accepts payment for Customer %d\n",
                   get_current_time(), chef_id, customer_id);
            fflush(stdout);
            pthread_cond_broadcast(&payment_done);
            pthread_mutex_unlock(&bakery_mutex);
            sleep_duration(2);
            continue;
        }

        // priority 2 bake cakes if oven available
        if (bake_queue.size > 0 && ovens_in_use < OVEN_CAPACITY) {
            int customer_id = queue_pop(&bake_queue);
            int idx = find_customer_by_id(customer_id);
            ovens_in_use++;
            customers[idx].assigned_chef = chef_id;
            printf("%d Chef %d bakes for Customer %d\n",
                   get_current_time(), chef_id, customer_id);
            fflush(stdout);
            pthread_mutex_unlock(&bakery_mutex);
            sleep_duration(2);
            pthread_mutex_lock(&bakery_mutex);
            ovens_in_use--;
            customers[idx].state = CAKE_READY;
            pthread_cond_broadcast(&cake_done);
            pthread_mutex_unlock(&bakery_mutex);
            continue;
        }

        // wait for work or shutdown
        if (bakery_open) {
            pthread_cond_wait(&work_available, &bakery_mutex);
        }
        pthread_mutex_unlock(&bakery_mutex);
        if (!bakery_open) break;
    }

    return NULL;
}
/* ############## LLM Generated Code Ends ################ */

int main() {
    char line[256];
    int timestamp, customer_id;
    int min_time = 999999;

    // read input until eof marker - handle both Customer and customer
    while (fgets(line, sizeof(line), stdin)) {
        if (strncmp(line, "<EOF>", 5) == 0) break;
        
        // try both uppercase and lowercase customer
        if (sscanf(line, "%d Customer %d", &timestamp, &customer_id) == 2 ||
            sscanf(line, "%d customer %d", &timestamp, &customer_id) == 2) {
            if (total_customers < MAX_INPUT_CUSTOMERS) {
                customers[total_customers].id = customer_id;
                customers[total_customers].arrival_time = timestamp;
                customers[total_customers].state = WAITING_TO_ENTER;
                customers[total_customers].assigned_chef = -1;
                if (timestamp < min_time) min_time = timestamp;
                total_customers++;
            }
        }
    }

    if (total_customers == 0) return 0;

    earliest_arrival = min_time;
    time_started = time(NULL);

    // create chef threads
    for (int i = 0; i < NUM_CHEFS; i++) {
        chefs[i].id = i + 1;
        pthread_create(&chefs[i].thread, NULL, chef_thread, &chefs[i]);
    }

    // create customer threads
    for (int i = 0; i < total_customers; i++) {
        pthread_create(&customers[i].thread, NULL, customer_thread, &customers[i]);
    }

    // wait for all customers to finish
    for (int i = 0; i < total_customers; i++) {
        pthread_join(customers[i].thread, NULL);
    }

    // shutdown chef threads
    pthread_mutex_lock(&bakery_mutex);
    bakery_open = 0;
    pthread_cond_broadcast(&work_available);
    pthread_mutex_unlock(&bakery_mutex);

    for (int i = 0; i < NUM_CHEFS; i++) {
        pthread_join(chefs[i].thread, NULL);
    }

    return 0;
}