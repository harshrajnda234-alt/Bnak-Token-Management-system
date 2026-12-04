# Bank Token Management System

A menu-driven C++ console project for a **Data Structures & Algorithms** course. It manages a
bank's customer line with a **hand-written queue built on a singly linked list** — the STL
`<queue>` is deliberately *not* used.

## The idea

A bank gives every arriving customer a numbered token. Customers are served strictly in the order
their tokens were issued: **first in, first out (FIFO)**. A queue is the data structure that follows
this rule exactly, so the waiting line is modelled as a linked-list queue.

```
frontPtr                                     rearPtr
   |                                            |
   v                                            v
 [ T1 ] --> [ T2 ] --> [ T3 ] --> [ T4 ] --> NULL
 (served next)                        (newest arrival)
```

`enqueue` adds at the **rear**, `dequeue` removes from the **front**. Because both ends are stored
as pointers, neither operation walks the list.

## Files

| File | Purpose |
| --- | --- |
| `main.cpp` | The whole program: queue, token system and menu. |
| `run.bat` | Windows convenience launcher: builds `bank.exe` if missing, then runs it. |

## Build and run

Any C++11 (or later) compiler works:

```bash
g++ -std=c++11 main.cpp -o bank
./bank            # Windows: bank.exe
```

On Windows you can also just double-click `run.bat`.

## Menu

```
1. Generate a new token          (name + service type -> enqueue)
2. Serve next customer           (dequeue the front customer)
3. Display all waiting customers (token, name, service, arrival time)
4. Display pending count and the next token to be served
5. Search a token's position in the queue
6. Exit
```

Service types: Deposit, Withdrawal, Account Opening, Loan Enquiry.

## What the program tracks

- **Total tokens issued** (auto-incrementing from `T1`)
- **Customers served**
- **Customers pending** (current queue size)
- The **next token** to be served (`peek`)

## Edge cases handled

- Serving when the queue is empty shows a message instead of crashing.
- Non-numeric menu input (`abc`) is rejected and re-asked — `std::cin` is never left in a failed
  state, which is the classic cause of endless menu loops.
- Numbers outside the menu range (`9`, `0`, `-1`) are rejected.
- Invalid service types (anything outside 1–4) are rejected and re-asked.
- Empty customer names are rejected.
- Searching a token that was never issued, or one already served, gives a clear message.
- Closing the input stream (`Ctrl+Z` / `Ctrl+D`) exits the program gracefully.
- The queue's destructor frees every node; copying is disabled so nodes can never be deleted twice.

## Time complexity

| Operation | Complexity | Why |
| --- | --- | --- |
| `enqueue` | **O(1)** | `rearPtr` points at the last node; no traversal |
| `dequeue` | **O(1)** | `frontPtr` points at the first node; no traversal |
| `peek` | O(1) | direct read of the front node |
| `isEmpty` | O(1) | checks `frontPtr == NULL` |
| `size` | O(1) | `itemCount` is maintained on every change |
| Display all / search position | **O(n)** | the list is walked once |

Space complexity is **O(n)** — one node per waiting customer. Unlike an array-based queue there is
no fixed capacity and no shifting of elements.

## Sample session (excerpt)

```
Enter your choice (1-6): 2

--- Serve Next Customer ---
  There is no customer waiting in the queue right now.

Enter your choice (1-6): hello
  ! "hello" is not a valid number. Try again.

--- Generate New Token ---
Customer name: Ananya Sharma
Choose service (1-4): 1
  Token issued : T1
  Customer     : Ananya Sharma
  Service      : Deposit
  Arrived at   : 11:01:51
  Position     : 1 of 1 in the queue

--- Waiting Customers (front of the line first) ---
Token  Name                  Service           Arrived
--------------------------------------------------------
T1     Ananya Sharma         Deposit           11:01:51
T2     Rahul Verma           Withdrawal         11:01:51
T3     Priya Nair            Loan Enquiry       11:01:51
--------------------------------------------------------
  Total waiting: 3

--- Token Counter Status ---
  Total tokens issued  : 3
  Customers served     : 0
  Customers pending    : 3
  Next token to serve  : T1 (Ananya Sharma - Deposit)

--- Serve Next Customer ---
  Now serving  : T1
  Customer     : Ananya Sharma
  Service      : Deposit
  Still waiting: 2 customer(s)
```

After `T1` is served, `T2` becomes the next token to be served and everyone moves up one position —
that is FIFO in action.
