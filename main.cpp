/*
 * ShopSmart - Small Shop Sales & Inventory Analyzer
 * Language : C++17  (no external libraries needed)
 *
 * What it does:
 *   1. Reads sales.csv and inventory.csv
 *   2. Shows total revenue and revenue per category
 *   3. Finds the Top-N best selling products        (Min-Heap algorithm)
 *   4. Sorts all products by revenue                (Merge Sort algorithm)
 *   5. ABC (Pareto) classification of products      (cumulative analysis)
 *   6. Predicts "days of stock left" and warns before stock runs out
 *   7. Searches any product quickly                 (Binary Search algorithm)
 *   8. Saves a full report to report.txt
 */

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

// ---------------------------------------------------------------
// Data structures
// ---------------------------------------------------------------
struct Product {
    string name;
    string category;
    long long unitsSold = 0;
    double revenue = 0.0;
    int daysWithSales = 0;   // number of sales records (used for averages)
    int stock = 0;
    int reorderLevel = 0;
    bool hasInventory = false;
    char abcClass = 'C';
};

struct SalesRow {
    string date, product, category;
    int quantity;
    double price;
};

// ---------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------
vector<string> splitCSV(const string &line) {
    vector<string> parts;
    string item;
    stringstream ss(line);
    while (getline(ss, item, ',')) parts.push_back(item);
    return parts;
}

string line(int n = 70, char c = '-') { return string(n, c); }

// ---------------------------------------------------------------
// ALGORITHM 1: Merge Sort (sort products by revenue, high -> low)
// Time complexity: O(n log n)
// ---------------------------------------------------------------
void mergeSortProducts(vector<Product> &a, int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortProducts(a, left, mid);
    mergeSortProducts(a, mid + 1, right);

    vector<Product> temp;
    int i = left, j = mid + 1;
    while (i <= mid && j <= right) {
        if (a[i].revenue >= a[j].revenue) temp.push_back(a[i++]);
        else temp.push_back(a[j++]);
    }
    while (i <= mid) temp.push_back(a[i++]);
    while (j <= right) temp.push_back(a[j++]);
    for (int k = 0; k < (int)temp.size(); k++) a[left + k] = temp[k];
}

// ---------------------------------------------------------------
// ALGORITHM 2: Min-Heap for Top-K products
// Keeps only K items in memory. Time complexity: O(n log k)
// ---------------------------------------------------------------
struct HeapItem {
    double revenue;
    int index;
    bool operator>(const HeapItem &o) const { return revenue > o.revenue; }
};

vector<int> topKProducts(const vector<Product> &products, int k) {
    priority_queue<HeapItem, vector<HeapItem>, greater<HeapItem>> minHeap;
    for (int i = 0; i < (int)products.size(); i++) {
        minHeap.push({products[i].revenue, i});
        if ((int)minHeap.size() > k) minHeap.pop();   // drop the smallest
    }
    vector<int> result;
    while (!minHeap.empty()) { result.push_back(minHeap.top().index); minHeap.pop(); }
    reverse(result.begin(), result.end());            // highest first
    return result;
}

// ---------------------------------------------------------------
// ALGORITHM 3: Binary Search (products sorted by name)
// Time complexity: O(log n)
// ---------------------------------------------------------------
string toLower(string s) {
    transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

int binarySearchByName(const vector<Product> &sortedByName, const string &target) {
    int low = 0, high = (int)sortedByName.size() - 1;
    string t = toLower(target);
    while (low <= high) {
        int mid = low + (high - low) / 2;
        string m = toLower(sortedByName[mid].name);
        if (m == t) return mid;
        if (m < t) low = mid + 1; else high = mid - 1;
    }
    return -1;
}

// ---------------------------------------------------------------
// Global data
// ---------------------------------------------------------------
vector<Product> products;                  // all products
unordered_map<string, int> indexOf;        // ALGORITHM 4: Hash Map -> O(1) lookup
double totalRevenue = 0.0;
long long totalUnits = 0;
int totalDays = 0;
string firstDate, lastDate;

// ---------------------------------------------------------------
// Loading data
// ---------------------------------------------------------------
bool loadSales(const string &file) {
    ifstream in(file);
    if (!in) { cout << "ERROR: cannot open " << file << "\n"; return false; }
    string row;
    getline(in, row);  // skip header
    int count = 0;
    while (getline(in, row)) {
        if (row.empty()) continue;
        vector<string> p = splitCSV(row);
        if (p.size() < 5) continue;                       // skip bad rows
        SalesRow r;
        try {
            r = {p[0], p[1], p[2], stoi(p[3]), stod(p[4])};
        } catch (...) { continue; }                       // skip bad numbers
        if (r.quantity <= 0 || r.price < 0) continue;     // data cleaning

        if (indexOf.find(r.product) == indexOf.end()) {
            Product np;
            np.name = r.product;
            np.category = r.category;
            indexOf[r.product] = (int)products.size();
            products.push_back(np);
        }
        Product &pr = products[indexOf[r.product]];
        pr.unitsSold += r.quantity;
        pr.revenue += r.quantity * r.price;
        pr.daysWithSales++;
        totalRevenue += r.quantity * r.price;
        totalUnits += r.quantity;
        if (firstDate.empty() || r.date < firstDate) firstDate = r.date;
        if (lastDate.empty() || r.date > lastDate) lastDate = r.date;
        count++;
    }
    cout << "Loaded " << count << " sales records for " << products.size() << " products.\n";
    return true;
}

bool loadInventory(const string &file) {
    ifstream in(file);
    if (!in) { cout << "ERROR: cannot open " << file << "\n"; return false; }
    string row;
    getline(in, row);
    int count = 0;
    while (getline(in, row)) {
        vector<string> p = splitCSV(row);
        if (p.size() < 3) continue;
        auto it = indexOf.find(p[0]);
        if (it == indexOf.end()) continue;
        try {
            products[it->second].stock = stoi(p[1]);
            products[it->second].reorderLevel = stoi(p[2]);
            products[it->second].hasInventory = true;
            count++;
        } catch (...) { continue; }
    }
    cout << "Loaded inventory for " << count << " products.\n";
    return true;
}

// number of days between first and last date (simple: count distinct from YYYY-MM-DD)
int daysBetween(const string &a, const string &b) {
    auto toDays = [](const string &d) {
        int y = stoi(d.substr(0, 4)), m = stoi(d.substr(5, 2)), dd = stoi(d.substr(8, 2));
        int md[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        int days = y * 365 + y / 4 - y / 100 + y / 400;
        bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
        for (int i = 0; i < m - 1; i++) days += md[i] + (i == 1 && leap ? 1 : 0);
        return days + dd;
    };
    return toDays(b) - toDays(a) + 1;
}

// ---------------------------------------------------------------
// Analysis functions (each writes to any output stream so the same
// code prints to screen AND to report.txt)
// ---------------------------------------------------------------
void printSummary(ostream &out) {
    out << line(70, '=') << "\n SALES SUMMARY\n" << line(70, '=') << "\n";
    out << " Period           : " << firstDate << " to " << lastDate << " (" << totalDays << " days)\n";
    out << " Products tracked : " << products.size() << "\n";
    out << " Units sold       : " << totalUnits << "\n";
    out << fixed << setprecision(2);
    out << " Total revenue    : Rs " << totalRevenue << "\n";
    out << " Avg daily revenue: Rs " << (totalDays ? totalRevenue / totalDays : 0) << "\n\n";

    unordered_map<string, double> cat;
    for (auto &p : products) cat[p.category] += p.revenue;
    vector<pair<string, double>> cv(cat.begin(), cat.end());
    sort(cv.begin(), cv.end(), [](auto &a, auto &b) { return a.second > b.second; });
    out << " Revenue by category:\n";
    for (auto &c : cv)
        out << "   " << left << setw(16) << c.first << right << setw(12) << c.second
            << "   (" << setw(5) << setprecision(1) << (100 * c.second / totalRevenue) << "%)"
            << setprecision(2) << "\n";
    out << "\n";
}

void printTopN(ostream &out, int n) {
    n = min(n, (int)products.size());
    vector<int> top = topKProducts(products, n);
    out << line(70, '=') << "\n TOP " << n << " BEST SELLING PRODUCTS (by revenue)  [Min-Heap]\n" << line(70, '=') << "\n";
    out << left << setw(5) << " #" << setw(26) << "Product" << right << setw(10) << "Units"
        << setw(14) << "Revenue (Rs)" << "\n" << line() << "\n";
    out << fixed << setprecision(2);
    int rank = 1;
    for (int idx : top) {
        out << " " << left << setw(4) << rank++ << setw(26) << products[idx].name << right
            << setw(10) << products[idx].unitsSold << setw(14) << products[idx].revenue << "\n";
    }
    out << "\n";
}

void printBottomN(ostream &out, int n) {
    vector<Product> sorted = products;
    mergeSortProducts(sorted, 0, (int)sorted.size() - 1);
    n = min(n, (int)sorted.size());
    out << line(70, '=') << "\n BOTTOM " << n << " SLOW-MOVING PRODUCTS  [Merge Sort]\n" << line(70, '=') << "\n";
    out << fixed << setprecision(2);
    for (int i = (int)sorted.size() - 1; i >= (int)sorted.size() - n; i--)
        out << " " << left << setw(26) << sorted[i].name << right << setw(10) << sorted[i].unitsSold
            << " units" << setw(12) << sorted[i].revenue << " Rs\n";
    out << "\n";
}

void runABC() {
    vector<Product> sorted = products;
    mergeSortProducts(sorted, 0, (int)sorted.size() - 1);
    double cum = 0;
    for (auto &p : sorted) {
        cum += p.revenue;
        double share = cum / totalRevenue;
        char cls = share <= 0.70 ? 'A' : (share <= 0.90 ? 'B' : 'C');
        // The product that crosses 70% still belongs to A
        p.abcClass = cls;
    }
    // make sure the first product is always class A
    if (!sorted.empty()) sorted[0].abcClass = 'A';
    for (auto &s : sorted) products[indexOf[s.name]].abcClass = s.abcClass;
}

void printABC(ostream &out) {
    runABC();
    vector<Product> sorted = products;
    mergeSortProducts(sorted, 0, (int)sorted.size() - 1);
    int a = 0, b = 0, c = 0;
    double ra = 0, rb = 0, rc = 0;
    for (auto &p : sorted) {
        if (p.abcClass == 'A') { a++; ra += p.revenue; }
        else if (p.abcClass == 'B') { b++; rb += p.revenue; }
        else { c++; rc += p.revenue; }
    }
    out << line(70, '=') << "\n ABC ANALYSIS (Pareto principle)\n" << line(70, '=') << "\n";
    out << fixed << setprecision(1);
    out << " Class A: " << a << " products -> " << 100 * ra / totalRevenue << "% of revenue (never run out of these!)\n";
    out << " Class B: " << b << " products -> " << 100 * rb / totalRevenue << "% of revenue (stock normally)\n";
    out << " Class C: " << c << " products -> " << 100 * rc / totalRevenue << "% of revenue (keep minimum stock)\n\n";
    out << " Class A products: ";
    for (auto &p : sorted) if (p.abcClass == 'A') out << p.name << "; ";
    out << "\n\n";
}

void printStockAlerts(ostream &out) {
    runABC();
    struct Alert { string name; int stock; double avgDaily; double daysLeft; char cls; int reorder; string level; };
    vector<Alert> alerts;
    for (auto &p : products) {
        if (!p.hasInventory) continue;
        double avgDaily = totalDays ? (double)p.unitsSold / totalDays : 0;
        double daysLeft = avgDaily > 0 ? p.stock / avgDaily : 9999;
        string level = "OK";
        if (daysLeft < 3 || p.stock <= p.reorderLevel / 2) level = "CRITICAL";
        else if (daysLeft < 7 || p.stock <= p.reorderLevel) level = "REORDER";
        if (level != "OK") alerts.push_back({p.name, p.stock, avgDaily, daysLeft, p.abcClass, p.reorderLevel, level});
    }
    sort(alerts.begin(), alerts.end(), [](const Alert &x, const Alert &y) { return x.daysLeft < y.daysLeft; });

    out << line(70, '=') << "\n STOCK ALERTS (predicted days of stock left)\n" << line(70, '=') << "\n";
    if (alerts.empty()) { out << " All products have healthy stock.\n\n"; return; }
    out << left << setw(24) << " Product" << right << setw(7) << "Stock" << setw(10) << "Avg/day"
        << setw(10) << "Days left" << setw(6) << "ABC" << setw(11) << "Status" << "\n" << line() << "\n";
    out << fixed << setprecision(1);
    for (auto &a : alerts)
        out << " " << left << setw(23) << a.name << right << setw(7) << a.stock << setw(10) << a.avgDaily
            << setw(10) << a.daysLeft << setw(6) << a.cls << setw(11) << a.level << "\n";
    out << "\n Suggested order quantity = (avg daily sales x 14 days) - current stock\n";
    out << " Suggested orders:\n";
    for (auto &a : alerts) {
        int qty = (int)(a.avgDaily * 14 + 0.5) - a.stock;
        if (qty > 0) out << "   " << left << setw(26) << a.name << " order about " << qty << " units\n";
    }
    out << "\n";
}

void searchProduct() {
    vector<Product> byName = products;
    sort(byName.begin(), byName.end(), [](const Product &a, const Product &b) { return toLower(a.name) < toLower(b.name); });
    cout << "Enter exact product name: ";
    string name;
    getline(cin, name);
    int idx = binarySearchByName(byName, name);
    if (idx < 0) { cout << "Product not found. (Names are case-insensitive but must be complete.)\n"; return; }
    const Product &p = byName[idx];
    runABC();
    cout << fixed << setprecision(2);
    cout << "\n Product  : " << p.name << "\n Category : " << p.category
         << "\n Units    : " << p.unitsSold << "\n Revenue  : Rs " << p.revenue
         << "\n ABC class: " << products[indexOf[p.name]].abcClass;
    if (p.hasInventory) cout << "\n Stock    : " << p.stock << " (reorder level " << p.reorderLevel << ")";
    cout << "\n";
}

void saveReport(const string &file) {
    ofstream out(file);
    out << "SHOPSMART FULL REPORT\n\n";
    printSummary(out);
    printTopN(out, 10);
    printBottomN(out, 5);
    printABC(out);
    printStockAlerts(out);
    cout << "Report saved to " << file << "\n";
}

// ---------------------------------------------------------------
// Menu
// ---------------------------------------------------------------
int main(int argc, char *argv[]) {
    string salesFile = argc > 1 ? argv[1] : "sales.csv";
    string invFile = argc > 2 ? argv[2] : "inventory.csv";

    cout << "\n*** ShopSmart: Sales & Inventory Analyzer ***\n\n";
    if (!loadSales(salesFile)) return 1;
    loadInventory(invFile);
    totalDays = daysBetween(firstDate, lastDate);
    if (products.empty()) { cout << "No valid data found.\n"; return 1; }

    while (true) {
        cout << "\n----------- MENU -----------\n"
             << " 1. Sales summary\n 2. Top 10 best sellers\n 3. Slow-moving products\n"
             << " 4. ABC analysis\n 5. Stock alerts & reorder suggestions\n"
             << " 6. Search a product\n 7. Save full report to report.txt\n 0. Exit\n"
             << "Choose: ";
        string choice;
        getline(cin, choice);
        if (choice == "1") printSummary(cout);
        else if (choice == "2") printTopN(cout, 10);
        else if (choice == "3") printBottomN(cout, 5);
        else if (choice == "4") printABC(cout);
        else if (choice == "5") printStockAlerts(cout);
        else if (choice == "6") searchProduct();
        else if (choice == "7") saveReport("report.txt");
        else if (choice == "0" || !cin) { cout << "Goodbye!\n"; break; }
        else cout << "Invalid choice, try again.\n";
    }
    return 0;
}
