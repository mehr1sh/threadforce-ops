# ThreadForce Ops: Office Bakery Multithreading Simulator

Multithreaded C program simulating a concurrent office bakery with customer and chef threads managing shared resources, synchronization primitives, and real-time event logging.

## Quick Summary

ThreadForce Ops models a small office bakery with 4 ovens, 4 chefs, a 4-seat sofa, standing room for overflow customers, and a single cash register. Customers enter, sit on a sofa or stand, request cakes, and pay. Chefs bake cakes and accept payments with proper synchronization. The program reads timestamped customer arrivals and outputs all events with precise timing.

## Core Features

Customer Thread Management: Each customer follows a sequence - enter the shop, sit on sofa (or stand), request cake, pay, and leave

Chef Thread Management: Four chef threads prioritize accepting payments over baking cakes while waiting for customers

Sofa Capacity Management: Only 4 seats available; additional customers stand with FIFO ordering

Shop Capacity Enforcement: Maximum 25 customers in shop at any time; new arrivals rejected if full

FIFO Ordering: Customers queue by arrival time; seated customers and standing customers have separate FIFO ordering

Concurrent Baking: Up to 4 customers can get cakes simultaneously from 4 available chefs

Single Cash Register: One customer pays at a time; payment takes 2 seconds per customer

Event Logging: All actions logged with timestamp and details for verification against expected output

Proper Synchronization: Mutex locks prevent race conditions on shared data structures; condition variables coordinate customer-chef interactions

## Prerequisites

- Linux/Unix system
- gcc compiler with pthread library support
- POSIX threads (pthreads)
- Standard C library

Compilation requires:
```
gcc -pthread bakery.c -o bakery
```

## Setup and Build

Clone or download the repository:
```
git clone https://github.com/yourusername/threadforce-ops.git
cd threadforce-ops
```

Compile the program:
```
make
```

The Makefile will compile bakery.c with pthread flags and create executable named bakery

## Running ThreadForce Ops

Execute the program:
```
./bakery < input.txt
```

Or provide input interactively:
```
./bakery
```

Then enter customer arrivals in format:
```
<timestamp> Customer <id>
```

Example input:
```
10 Customer 1
11 Customer 2
12 Customer 3
<EOF>
```

## Input Format

Each customer arrival must follow:
```
<timestamp> Customer <id>
```

Where:
- timestamp: Integer representing arrival time in seconds
- id: Customer identifier (integer, can be multi-digit like 254367)

Terminate input with `<EOF>` on a new line

Multiple customers can arrive at the same timestamp

## Output Format

Each event produces:
```
<timestamp> <Customer/Chef> <id> <action>
```

Where:
- timestamp: Current simulation time when action completes
- Type: Either "Customer" or "Chef"
- id: Person identifier
- action: Description of what they did

Customer Actions:
- enters - Successfully entered the shop
- sits - Sat down on sofa
- requests cake - Asked a chef for cake
- pays - Paid at the cash register
- leaves - Exited the shop

Chef Actions:
- bakes for Customer <cid> - Started/completed baking cake
- accepts payment for Customer <cid> - Started/completed accepting payment

## Program Logic and Constraints

### Capacity and Entry Rules

Shop holds maximum 25 customers total

Sofa has exactly 4 seats

When sofa is full, customers stand in a standing queue

If shop is full (25 customers), new arrivals cannot enter

### Customer Workflow

1. Enter shop (1 second action)
2. Sit on sofa if available OR join standing queue (1 second action)
3. Request cake from any available chef (instantaneous)
4. Chef bakes cake for 2 seconds concurrently
5. Customer pays at register (1 second action)
6. Chef accepts payment for 2 seconds concurrently
7. Customer leaves shop

### Chef Workflow

1. Prioritize accepting payments over baking cakes
2. When free, accept payment from waiting customer (2 seconds)
3. When no payments waiting, bake cake for next customer (2 seconds)
4. Learn new recipes while completely idle (not printed)
5. Any of 4 chefs can serve any customer

### Synchronization Requirements

Mutex protecting:
- Shop capacity counter
- Sofa seat allocation
- Standing customer queue
- Cake order queue
- Payment queue
- Cash register

Condition Variables for:
- Sofa seat available
- Standing customer seated
- Chef ready to bake
- Payment required
- Cash register free

### Timing

Customer actions take 1 second (enter, sit, pay)

Chef actions take 2 seconds (bake, accept payment)

Timestamps are integer seconds

Concurrent actions happen simultaneously without waiting

## Example Walkthrough

Input:
```
10 Customer 1
11 Customer 2
12 Customer 3
<EOF>
```

Expected sequence:
```
10 Customer 1 enters
11 Customer 2 enters
11 Customer 1 sits
12 Customer 2 sits
12 Customer 1 requests cake
12 Customer 3 enters
13 Chef 2 bakes for Customer 1
13 Customer 3 sits
13 Customer 2 requests cake
14 Chef 1 bakes for Customer 2
...
```

Key points:
- Customer 1 enters at time 10, sits at time 11 (enter takes 1 second)
- Multiple customers can sit at same time if sofa has space
- Chef assignment happens when customer requests cake
- Payment happens after customer initiates (1 second action)
- Chef accepts payment (2 second action) after customer pays

## Code Structure

bakery.c: Main program containing:
- Customer thread function handling entry, sitting, cake request, payment, exit
- Chef thread function handling baking and payment acceptance
- Shared data structures for shop state, queues, and synchronization
- Mutex locks and condition variables for thread coordination
- Event logging with timestamps
- Input parsing for customer arrivals
- Main thread creating customer and chef threads

Makefile: Build configuration
- Compiles bakery.c with pthread support
- Links against pthread library
- Creates executable named bakery

## Important Synchronization Notes

Mutex Protection: All access to shared data must be protected with mutexes

Condition Variables: Use wait/signal patterns for customer-chef coordination

No Busy Waiting: Never use polling loops; only use proper synchronization primitives

Atomicity: Each action (enter, sit, bake, pay) is atomic - cannot be interrupted

FIFO Order: Within seated customers and standing customers separately, maintain arrival order

Payment Before Exit: Chef must complete acceptPayment before customer leaves

## Testing Approach

Test with single customer to verify basic flow

Test with multiple customers to verify concurrent operation

Test sofa overflow to verify standing queue

Test shop capacity (25 customers) enforcement

Test chef prioritization (payment before baking)

Test payment synchronization (chef accepts after customer pays)

Verify timestamps match expected intervals

Validate FIFO ordering with large customer arrival batches

## Common Implementation Challenges

Deadlock prevention: Ensure consistent lock ordering

Condition variable spurious wakeups: Always recheck condition in while loop

Race conditions on shop capacity: Atomic check-and-update of counter

FIFO maintenance: Separate queues for seated and standing customers

Payment coordination: Customer pays (1 sec), then chef accepts (2 sec)

Concurrent baking: Track which chef is baking for which customer

## Expected Program Behavior

Should handle up to 25 concurrent customers

Should process 4 concurrent cake bakings (one per chef)

Should serialize payment at single register

Should maintain FIFO seating and standing order

Should complete input immediately upon EOF

Should terminate after all events processed

Should show precise timestamps matching 1/2 second action durations

