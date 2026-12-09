# 🍔 FoodExpress Lahore – Food Delivery Management System

A menu-driven, console-based food delivery system written in **C++17**.
Every data structure is implemented **from scratch**. No STL containers or
algorithms (`vector`, `map`, `queue`, `sort`, etc.) are used; only `string`,
`iostream` and `fstream`.

> **Course:** Data Structures (CS-2001), Fall 2026
> **University:** FAST – National University of Computing and Emerging Sciences, Lahore Campus
> **Type:** Individual final project

---

## 📖 About the Project

FoodExpress is a (fictional) food delivery company in Lahore. A call-center
agent takes an order by phone number, picks items from a restaurant menu and
places the order. The restaurant cooks orders first come, first served. Ready
orders wait for a rider, and premium customers are served first. The system
finds the best free rider on the city map and prints the route. At the end of
the day a report is generated and compressed with Huffman coding.

## ✨ Features

- **City Map** – shortest route, delivery zone by distance levels, road closure and re-open with connectivity check
- **Customers** – add / remove / search, ID range listing, top spender, tree display in 3 traversal orders
- **Phone Lookup** – custom hash table with automatic growth to the next prime
- **Restaurants and Menus** – menus always sorted by price, printed forward and backward with a custom iterator (`MenuWalker`)
- **Kitchen** – first come, first served queue per restaurant (max 10 waiting orders)
- **Orders and Dispatch** – bill with delivery fee, priority for premium customers, fair rider selection
- **Undo** – multi-level undo for Place Order, Cancel Order, Add / Remove Menu Item
- **Delivery and Reports** – delivery history, sorting by bill, daily report
- **Report Compression** – Huffman coding with code table, decode check and size saved
- **Self-Check** – `fxCheck` validates all structures after every operation

## 🧠 Data Structures and Complexity

| Module | Data Structure | Complexity |
|---|---|---|
| City map | Adjacency list + BFS | Shortest route and delivery zone: **O(V + E)** |
| Customers | **AVL tree** (self-balancing) | Add / remove / search: **O(log n)** worst case |
| Phone lookup | Hash table with **chaining**, base `PHONE_SALT = 977`, starts with 11 slots, grows to next prime ≥ 2× when more than 75% full | Add / find / remove: **O(1)** average |
| Menu | **Doubly linked list** kept sorted by price | Print forward / backward: O(n), add / remove: O(n) |
| Kitchen | **Circular array queue** (size 10) | Add / remove: **O(1)**, no shifting |
| Ready orders | **Binary heap** (premium first, then smaller order ID); each order stores its own heap position | Insert / next / cancel: **O(log n)** |
| Riders | **Circular linked list** (`RiderRing`) | Fair round-robin start after last rider |
| Undo | **Stack** of actions | O(1) per push / pop |
| History sort | **Heap sort** on an array of pointers (in place) | **O(n log n)** worst case |
| Compression | **Huffman tree** built with a min-heap | O(k log k) for k distinct characters |

**Design rule followed:** every customer and every order is stored only once
in memory. All other structures (AVL tree, hash table, heap, kitchen queues,
history) only hold pointers to that single record.

## 🗂️ Project Structure

| File(s) | Purpose |
|---|---|
| `main.cpp` | Menu-driven user interface |
| `foodexpress.h/.cpp` | Ties all modules together, loads files, `fxCheck` |
| `graph.h/.cpp` | City map, BFS, delivery zone, road closure |
| `customer.h/.cpp` | Customer record and AVL tree |
| `phoneHash.h/.cpp` | Phone number hash table |
| `restaurant.h/.cpp` | Restaurants, sorted menus, `MenuWalker` iterator |
| `kitchen.h/.cpp` | Circular queue for each kitchen |
| `order.h/.cpp` | Order record and status |
| `orderManager.h/.cpp` | Place / cancel / dispatch / deliver, history, daily report |
| `readyHeap.h/.cpp` | Priority queue of READY orders |
| `rider.h/.cpp` | Rider circular list (`RiderRing`) and best-rider search |
| `undostack.h/.cpp` | Undo stack |
| `huffman.h/.cpp` | Huffman compression of the daily report |
| `util.h/.cpp` | Safe input helpers |
| `areas.txt`, `roads.txt`, `restaurants.txt`, `riders.txt` | Input data |

## 🚀 How to Build and Run

Requirements: a C++17 compiler (for example g++).

```bash
g++ -std=c++17 *.cpp -o foodexpress
./foodexpress            # on Windows: foodexpress.exe
```

Keep the four `.txt` files in the **same folder** as the executable.

## 📄 Input File Formats

| File | Format | Example |
|---|---|---|
| `areas.txt` | `areaID,name` | `0,Gulberg` |
| `roads.txt` | `fromArea,toArea` (two-way road) | `0,1` |
| `restaurants.txt` | `restaurantID,name,areaID` | `1,Burger Point,0` |
| `riders.txt` | `riderID,name,areaID` | `1,Usman,1` |

## 🖥️ Main Menu

```
===== MAIN MENU =====
1. City map
2. Customers
3. Restaurants & menus
4. Orders & dispatch
5. Undo last action
6. Reports
7. Run self-check
8. Load demo data
0. Exit
```

## 💡 Example (from the sample files)

- **Shortest route** Gulberg → Township: `Gulberg -> Model Town -> Township (2 roads)`
- **Delivery zone** from Gulberg, K = 2: Level 1: DHA, Model Town, Anarkali. Level 2: Johar Town, Township.
- **Bill:** 2 burgers at Rs. 650 from Burger Point (Gulberg) to Johar Town (2 roads) = 1300 + (2 × 50) = **Rs. 1,400**


## 👤 Author

**Minahil Mustafa** – 25L-0030
GitHub: https://github.com/MinahilMustafa-AI

## ⚠️ Academic Note

This project was submitted as coursework for CS-2001 at FAST-NUCES Lahore.
If you are a student of the same course, please do not copy it. Write your
own solution.
