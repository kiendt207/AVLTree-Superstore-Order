# 🛒 AVLTree Superstore Order 

![Language](https://img.shields.io/badge/Language-C-blue.svg)
![Data Structures](https://img.shields.io/badge/Data%20Structures-AVL%20Tree%20%7C%20Hash%20Table-orange.svg)
![Concept](https://img.shields.io/badge/Concept-Backend%20Engine%20%7C%20In--Memory%20DB-success.svg)

A high-performance, in-memory database engine built entirely in C to manage and query large-scale Superstore retail data. This project implements advanced data structures from scratch to provide efficient CRUD operations, acting as a lightweight backend simulation without relying on external SQL databases.

## 🚀 Key Features

* **Custom CSV Parser:** A robust, state-machine-based parser capable of safely reading raw CSV files, handling edge cases like embedded commas within quoted strings (e.g., `"Eldon Base for Dictation, Half-Size"`).
* **$O(\log n)$ Search Engine:** Utilizes an automatically self-balancing AVL Tree as the primary indexing structure based on `OrderID`.
* **Collision Handling (Two-Tier Comparison):** Uses a combination of Mathematical Hashing (Polynomial Rolling Hash) for ultra-fast tree traversal and strict String Matching (`strcmp`) for resolving hash collisions.
* **$O(1)$ Item Insertion:** Employs Singly Linked Lists at each AVL node to handle multiple items under the same order instantly.
* **Relational Data Mapping:** Integrates a Hash Table with Separate Chaining to map regions to specific managers (`People.csv`) and flags returned orders (`Returns.csv`).
* **Soft Deletion:** Safely removes items or entire orders by severing tree/list pointers and freeing memory without shifting large arrays, preserving physical data integrity.
* **In-Order Export:** Serializes the current database state back into a pristine CSV file alphabetically sorted by `OrderID` using an In-order tree traversal algorithm.

## 🧠 Core Data Structures Implemented

| Structure | Usage / Purpose | Time Complexity (Avg) |
| :--- | :--- | :--- |
| **AVL Tree** | Primary index for Order IDs. Handles automatic rebalancing (LL, RR, LR, RL rotations) upon insertions and deletions. | $O(\log n)$ |
| **Hash Table** | Maps regions to manager names and optimizes string comparisons during tree traversal. Uses Separate Chaining for collisions. | $O(1)$ |
| **Linked List** | Attached to AVL nodes to store multiple `rowID` indexes for items sharing the exact same `OrderID`. | $O(1)$ (Insert) |
| **Array of Structs** | The physical storage engine (`database`) holding the raw, linear records to preserve cache locality. | $O(1)$ (Access) |

## 🛠️ Build and Run Instructions
**Prerequisites**
    GCC Compiler (MinGW for Windows, or native GCC for Linux/macOS)
    Ensure the .csv data files are extracted and placed in the working directory.

## 💻 CLI Usage (Menu Interfaces)
Upon execution, the system will automatically load all CSV data into the RAM and present the interactive menu:

* **Search Order:** Enter an OrderID (e.g., CA-2016-152156) to view all purchased items, aggregated sales, manager info, and return status.
* **Add/Update Order:** Insert a new item. The engine dynamically decides whether to create a new AVL node or chain it to an existing order.
* **Delete Item:** Remove a specific product from an order using its unique RowID.
* **Delete Order:** Nuke an entire order from the index, triggering an AVL node deletion and successor replacement.
* **Export to CSV:** Save the live memory state to Exported_Superstore_Orders.csv.
Exit: Safely terminate and free all allocated memory.

## ⚙️ Technical Highlights & Memory Management
* **Input Sanitization:** Uses custom buffer clearing logic (clearInputBuffer) and newline trimming (strcspn) to prevent buffer overflow and input skipping in the CLI.
* **Memory Leak Prevention:** Strictly implements bottom-up memory freeing during node deletions. ItemNodes are completely freed before destroying the parent AVLNode.