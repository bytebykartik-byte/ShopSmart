# ShopSmart – Small Shop Sales & Inventory Analyzer

A C++ program that helps a small shop owner (kirana / general store) understand their sales and avoid running out of stock.
It reads two simple CSV files (which can be exported from Excel) and gives instant business insights.

## Problem
Small shopkeepers track sales in notebooks. They do not know which products earn the most money, which are slow-moving,
or when a product will run out. This causes lost sales (stock-outs) and money stuck in slow items.

## Features
- Total revenue, units sold and revenue by category
- Top 10 best sellers (Min-Heap algorithm)
- Slow-moving products (Merge Sort algorithm)
- ABC / Pareto classification of products (A = top ~70% of revenue)
- Stock alerts with "days of stock left" and suggested reorder quantity
- Fast product search (Binary Search) with a hash map for O(1) lookups
- Saves a complete report to `report.txt`

## Algorithms & Data Structures Used
| Task | Technique | Complexity |
|------|-----------|-----------|
| Product lookup while loading data | Hash Map (`unordered_map`) | O(1) average |
| Sort products by revenue | Merge Sort (written from scratch) | O(n log n) |
| Top-K best sellers | Min-Heap (`priority_queue`) | O(n log k) |
| Search product by name | Binary Search (written from scratch) | O(log n) |
| ABC classification | Sorted cumulative-percentage scan | O(n log n) |

## Project Structure
```
shopsmart/
├── main.cpp        # complete source code
├── sales.csv       # sample data: 90 days, 30 products, 2,305 records
├── inventory.csv   # sample current stock and reorder levels
├── report.txt      # sample generated report
└── README.md
```

## How to Run
**Requirements:** a C++ compiler (g++ 9 or newer). No other libraries.

1. Download or clone this repository.
2. Open a terminal inside the project folder.
3. Compile: `g++ -std=c++17 -O2 main.cpp -o shopsmart`
4. Run: `./shopsmart` (Windows: `shopsmart.exe`)
5. Type a menu number (1–7) and press Enter. Type `0` to exit.

To use your own shop's data, replace `sales.csv` and `inventory.csv` keeping the same column names:
- `sales.csv`: `date,product,category,quantity,unit_price` (date as YYYY-MM-DD)
- `inventory.csv`: `product,stock,reorder_level`

No compiler? Open https://www.onlinegdb.com, choose C++, paste `main.cpp`, and upload the two CSV files.

## Sample Output
See `report.txt`.

## Future Work
Graphical dashboard, demand forecasting using moving averages / ML, barcode scanner and billing integration, mobile app.

## Author
Kartik Kumar Mathur – B.Tech CSE, Semester 5
