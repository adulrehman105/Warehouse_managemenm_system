/*************************************************
 * Warehouse Management System (WMS)
 * Course: DSA - CS-221
 * Degree: BEE
 *
 * Features:
 * - Product management (add/update/delete)
 * - Stock management (IN/OUT)
 * - Transaction logs
 * - Multi-role login system (Admin/Staff/Viewer)
 * - File storage for persistence
 * - Input validation to prevent infinite loops
 *************************************************/

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <ctime>
#include <iomanip>
#include <limits> // For input validation
using namespace std;

// ==========================================
// UTILITY FUNCTIONS
// ==========================================

// Returns current timestamp as string
string getCurrentTime() {
    time_t now = time(nullptr);
    string t = ctime(&now);
    t.pop_back(); // Remove trailing newline
    return t;
}

// Pauses execution until user presses Enter
void pressEnterToContinue() {
    cout << "\nPress Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

// Input validation helper for integers
int inputInt(const string& prompt) {
    int val;
    while (true) {
        cout << prompt;
        cin >> val;
        if (cin.fail()) {
            cout << "Invalid input. Enter a number.\n";
            cin.clear(); // Clear fail state
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Discard invalid input
        } else {
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Clear leftover input
            return val;
        }
    }
}

// Input validation helper for doubles
double inputDouble(const string& prompt) {
    double val;
    while (true) {
        cout << prompt;
        cin >> val;
        if (cin.fail()) {
            cout << "Invalid input. Enter a valid number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        } else {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return val;
        }
    }
}

// ==========================================
// TRANSACTION LOG QUEUE (SINGLY LINKED LIST)
// ==========================================

struct LogNode {
    string msg;    // Transaction description
    string time;   // Timestamp
    LogNode* next; // Pointer to next log
};

// Queue to store transaction logs
class TransactionQueue {
    LogNode *front, *rear; // Front and rear pointers
public:
    TransactionQueue(): front(nullptr), rear(nullptr) {}

    // Add a new transaction to the queue
    void enqueue(const string& m) {
        LogNode* n = new LogNode{m, getCurrentTime(), nullptr};
        if (!rear) front = rear = n;      // Queue empty
        else { rear->next = n; rear = n; } // Append at end
    }

    // Display all transaction logs
    void display() {
        if (!front) { cout << "No logs.\n"; return; }
        cout << "=== Transaction Logs ===\n";
        for (LogNode* t = front; t; t = t->next)
            cout << "[" << t->time << "] " << t->msg << endl;
        cout << "=======================\n";
    }
};

TransactionQueue logs; // Global transaction log object

// ==========================================
// PRODUCT LINKED LIST
// ==========================================

struct Product {
    int id;           // Unique product ID
    int qty;          // Quantity available
    string name;      // Product name
    string supplier;  // Supplier name
    string location;  // Warehouse location
    double price;     // Price per unit
    Product* next;    // Pointer to next product
};

class Inventory {
    Product* head; // Head pointer of product linked list
public:
    Inventory(): head(nullptr) {}

    // Find product by ID
    Product* find(int id) {
        for (Product* t = head; t; t = t->next)
            if (t->id == id) return t;
        return nullptr;
    }

    // Add new product
    void add(int id, string n, int q, string s, string loc, double p) {
        if (find(id)) { cout << "Duplicate ID.\n"; return; }
        Product* node = new Product{id,q,n,s,loc,p,nullptr};
        if (!head) head = node;
        else {
            Product* t = head;
            while (t->next) t = t->next; // Traverse to last node
            t->next = node;               // Append new product
        }
        save(); // Save to file
        cout << "Product added.\n";
    }

    // Update stock quantity (IN or OUT)
    void updateStock(int id, int q, bool in) {
        Product* p = find(id);
        if (!p) { cout << "Product not found.\n"; return; }
        if (!in && p->qty < q) { cout << "Insufficient stock\n"; return; }
        p->qty += in ? q : -q;
        logs.enqueue((in ? "IN " : "OUT ") + to_string(q) + " of " + p->name);
        save(); // Save changes
    }

    // Generate inventory report (sorted by quantity)
    void report() {
        if (!head) { cout << "Inventory empty.\n"; return; }

        // Create a temporary sorted linked list
        Product* sortedHead = nullptr;
        for (Product* t = head; t; t = t->next) {
            Product* newNode = new Product{t->id, t->qty, t->name, t->supplier, t->location, t->price, nullptr};
            if (!sortedHead) sortedHead = newNode;
            else {
                if (newNode->qty < sortedHead->qty) {
                    newNode->next = sortedHead;
                    sortedHead = newNode;
                } else {
                    Product* cur = sortedHead;
                    while (cur->next && cur->next->qty <= newNode->qty)
                        cur = cur->next;
                    newNode->next = cur->next;
                    cur->next = newNode;
                }
            }
        }

        // Display header
        cout << left << setw(5) << "ID" << setw(20) << "Name" << setw(6) << "Qty"
             << setw(15) << "Supplier" << setw(12) << "Location" << setw(8) << "Price\n";
        cout << string(70, '=') << "\n";

        // Display products
        for (Product* t = sortedHead; t; t = t->next)
            cout << setw(5) << t->id << setw(20) << t->name << setw(6) << t->qty
                 << setw(15) << t->supplier << setw(12) << t->location << setw(8) << t->price << "\n";

        // Free temporary list to avoid memory leaks
        while (sortedHead) { Product* temp = sortedHead; sortedHead = sortedHead->next; delete temp; }
    }

    // Save inventory to file
    void save() {
        ofstream f("inventory.txt");
        for (Product* t = head; t; t = t->next)
            f << t->id << "," << t->name << "," << t->qty << "," << t->supplier
              << "," << t->location << "," << t->price << "\n";
    }

    // Load inventory from file
    void load() {
        ifstream f("inventory.txt"); string l;
        while (getline(f, l)) {
            vector<string> v; size_t p;
            while ((p = l.find(',')) != string::npos) {
                v.push_back(l.substr(0, p));
                l.erase(0, p + 1);
            }
            v.push_back(l);
            if (v.size() == 6)
                add(stoi(v[0]), v[1], stoi(v[2]), v[3], v[4], stod(v[5]));
        }
    }

    // Delete product by ID
    void deleteProduct(int id) {
        Product* cur = head;
        Product* prev = nullptr;
        while (cur && cur->id != id) { prev = cur; cur = cur->next; }
        if (!cur) { cout << "Product not found.\n"; return; }
        if (!prev) head = cur->next; else prev->next = cur->next;
        delete cur;
        save();
        cout << "Product deleted.\n";
    }
};

Inventory inventory; // Global inventory object

// ==========================================
// ORDER MANAGEMENT
// ==========================================

struct Order { int productId, qty; string type, time; Order* next; };
class OrderList {
    Order* head;
public:
    OrderList(): head(nullptr) {}

    void add(int pid, int q, string t) {
        head = new Order{pid, q, t, getCurrentTime(), head};
    }

    void display() {
        if (!head) { cout << "No orders.\n"; return; }
        cout << "=== Orders ===\n";
        for (Order* t = head; t; t = t->next)
            cout << "[" << t->time << "] " << t->type << " - Product ID: "
                 << t->productId << " Qty: " << t->qty << "\n";
        cout << "==============\n";
    }
};

OrderList orders; // Global orders object

// ==========================================
// LOGIN SYSTEM
// ==========================================

string login() {
    string u, p, fu, fp, fr;
    cout << "Username: "; cin >> u;
    cout << "Password: "; cin >> p;
    ifstream f("users.txt");
    while (f >> fu >> fp >> fr)
        if (u == fu && p == fp) return fr; // Return role
    return ""; // Invalid credentials
}

// ==========================================
// MENU SYSTEMS
// ==========================================

void adminMenu() {
    while (true) {
        cout << "\n=== ADMIN MENU ===\n1. Add Product\n2. Update Stock\n3. Delete Product\n4. Inventory Report\n5. View Logs\n6. Logout\n";
        int choice = inputInt("Choice: ");
        if (choice == 6) break;

        int id, qty; string name, supplier, location; double price;
        switch (choice) {
            case 1:
                id = inputInt("Product ID: ");
                cout << "Name: "; cin >> name;
                qty = inputInt("Quantity: ");
                cout << "Supplier: "; cin >> supplier;
                cout << "Location: "; cin >> location;
                price = inputDouble("Price: ");
                inventory.add(id, name, qty, supplier, location, price);
                break;
            case 2:
                id = inputInt("Product ID: ");
                qty = inputInt("Qty (positive for IN, negative for OUT): ");
                inventory.updateStock(id, abs(qty), qty > 0);
                break;
            case 3:
                id = inputInt("Enter Product ID to delete: ");
                inventory.deleteProduct(id);
                break;
            case 4:
                inventory.report();
                break;
            case 5:
                logs.display();
                break;
            default:
                cout << "Invalid choice.\n";
        }
        pressEnterToContinue();
    }
}

void staffMenu() {
    while (true) {
        cout << "\n=== STAFF MENU ===\n1. Update Stock\n2. Inventory Report\n3. View Logs\n4. Logout\n";
        int choice = inputInt("Choice: ");
        if (choice == 4) break;
        int id, qty;
        switch (choice) {
            case 1:
                id = inputInt("Product ID: ");
                qty = inputInt("Qty (positive for IN, negative for OUT): ");
                inventory.updateStock(id, abs(qty), qty > 0);
                break;
            case 2:
                inventory.report();
                break;
            case 3:
                logs.display();
                break;
            default:
                cout << "Invalid choice.\n";
        }
        pressEnterToContinue();
    }
}

void viewerMenu() {
    while (true) {
        cout << "\n=== VIEWER MENU ===\n1. Inventory Report\n2. View Logs\n3. Logout\n";
        int choice = inputInt("Choice: ");
        if (choice == 3) break;
        switch (choice) {
            case 1:
                inventory.report();
                break;
            case 2:
                logs.display();
                break;
            default:
                cout << "Invalid choice.\n";
        }
        pressEnterToContinue();
    }
}

// ==========================================
// MAIN FUNCTION
// ==========================================

int main() {
    // Create default users if file does not exist
    ifstream chk("users.txt");
    if (!chk.good()) {
        ofstream f("users.txt");
        f << "admin 1234 Admin\n";
        f << "staff 1111 Staff\n";
        f << "viewer 0000 Viewer\n";
    }

    // Load inventory from file
    inventory.load();

    // Main loop
    while (true) {
        cout << "\n=== WAREHOUSE MANAGEMENT SYSTEM ===\n1. Login\n2. Exit\n";
        int c = inputInt("Choice: ");
        if (c == 2) break;

        string role = login();
        if (role == "Admin") adminMenu();
        else if (role == "Staff") staffMenu();
        else if (role == "Viewer") viewerMenu();
        else cout << "Invalid username/password. Returning to main menu.\n";
    }

    return 0;
}
