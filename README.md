# Pizza Ordering & Delivery System (POSIX Threads)

This project was developed for the Operating Systems course (4th Semester) at the **Athens University of Economics and Business (AUEB).** It simulates a professional pizzeria's operation using multi-threading and synchronization primitives.
## Project Overview

The goal is to implement a pizza ordering and delivery system using POSIX threads (pthreads). The system manages a high volume of orders serviced by a limited number of resources, requiring robust mutual exclusion and synchronization.

**Order Lifecycle:**

**Ordering & Payment:** Customers connect at random intervals and place orders. Payment is processed with a chance of failure.

**Preparation:** An available cook prepares the pizzas.

**Baking:** Pizzas are placed in ovens (one oven per pizza) and baked in parallel.

**Packing:** Once baked, a packer prepares the order.

**Delivery:** A deliverer transports the order to the customer and then returns to the shop.

## Technical Implementation & Synchronization

The application is built on a multi-threaded architecture where each customer/order is handled by a dedicated thread.
**Resource Management**

To manage shared resources and prevent race conditions, the following were utilized:

**Mutexes:** Used to lock/unlock all stages of preparation and delivery (mutexCook, mutexOven, mutexPack, mutexDeliver), as well as for payment processing (mutexCharge), time calculations (mutexTime), and console output (mutexPrint).

**Condition Variables:** Used for synchronization (condCook, condOven, condPack, condDeliver) to ensure threads block when resources are unavailable.

## Implementation Logic

Each stage (cook, oven, pack, deliver) follows a standard synchronization pattern:

**Lock** the specific stage mutex.

**Wait** in a while loop on the condition variable if resources are zero.

**Decrement** the available resource count.

**Unlock** the mutex and Sleep to simulate the time duration of the task.

**Relock** the mutex after the task is complete.

**Increment** the resource count and Signal the condition variable.

**Unlock** the mutex.

**Note on Deadlocks:** To prevent deadlocks, the mutexPrint is used for all intermediate status updates. However, it is avoided during final statistics printing in the main thread since all worker threads have been joined.

## Statistics & Data

At the end of the simulation, the system outputs:

* Total revenue and the count of successful vs. failed orders.

* Total pizzas sold per type (Plain/Special).

* Average and maximum **service time** (from order appearance to delivery).

* Average and maximum **cooling time** (from the end of baking to delivery).

## Execution Instructions

The project is designed to run in a Linux environment using the gcc compiler.

### Compilation

The -pthread flag is required to link the POSIX threads library:
Bash

gcc -pthread pizzeria.c -o pizzeria

**Running the Program**

The program accepts two arguments: the number of customers and a random seed:
```bash

./pizzeria 100 1000
```

**System Constraints**

The simulation uses the following default constants:
| Resource / Parameter | Value |
| :--- | :--- |
| Cooks | 2 |
| Ovens | 15 |
| Packers | 2 |
| Deliverers | 10 |
| Pizza Cost (Plain / Special) | €10 / €12 |
| Payment Failure Probability | 10% |