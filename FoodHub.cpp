/*
 * ============================================================
 *        FoodHub - Online Food Ordering System
 *        Programming Fundamentals Semester Project
 * ============================================================
 *
 * Concepts used: variables, if-else, switch, loops, functions,
 * arrays, structures, strings and basic file handling.
 *
 * Data files (created automatically in the same folder):
 *   menu.txt       -> all food items
 *   customers.txt  -> registered customer accounts
 *   orders.txt     -> confirmed customer orders
 * ============================================================
 */

#include <iostream>   // cin, cout
#include <fstream>    // ifstream, ofstream
#include <string>     // string, getline, to_string
#include <iomanip>    // setw, left (for neat tables)
#include <cstdlib>    // exit

using namespace std;

// ------------------------------------------------------------
//                    CONSTANTS
// ------------------------------------------------------------
const int MAX_FOOD = 100;        // maximum food items in the menu
const int MAX_CUSTOMERS = 100;   // maximum registered customers
const int MAX_CART = 30;         // maximum different items in one order
const int SCREEN_WIDTH = 64;     // width of borders and separators
const int MAX_QUANTITY = 20;     // largest quantity allowed per item
const int MAX_PRICE = 50000;     // largest price the admin can set

const string MENU_FILE = "menu.txt";
const string CUSTOMER_FILE = "customers.txt";
const string ORDER_FILE = "orders.txt";

const string ADMIN_USERNAME = "admin";
const string ADMIN_PASSWORD = "admin123";

// ------------------------------------------------------------
//                    STRUCTURES
// ------------------------------------------------------------

// One item on the food menu
struct FoodItem {
    int id;            // e.g. 101
    string name;       // e.g. "Halwa Puri"
    string category;   // "Breakfast", "Lunch", "Dinner" or "High Tea"
    int price;         // price in Rupees
    bool available;    // true = can be ordered
};

// One registered customer
struct Customer {
    string name;
    string username;
    string password;
};

// One line in a customer's cart (an item plus its quantity)
struct OrderItem {
    int foodId;
    string name;
    int price;
    int quantity;
};

// ------------------------------------------------------------
//                    GLOBAL DATA (ARRAYS)
// ------------------------------------------------------------
// These arrays are used by many functions, so they are global.
FoodItem menu[MAX_FOOD];
int foodCount = 0;               // how many food items are stored

Customer customers[MAX_CUSTOMERS];
int customerCount = 0;           // how many customers are stored

// The four meal categories (index 0 to 3)
string categoryNames[4] = {"Breakfast", "Lunch", "Dinner", "High Tea"};

// ------------------------------------------------------------
//                    FUNCTION PROTOTYPES
// ------------------------------------------------------------
// Display helpers
void printLine(char symbol);
void printCentered(string text);
void printHeading(string title);
void showSuccess(string message);
void showError(string message);
void pauseScreen();

// Input helpers
void checkEndOfInput();
int readNumber(string prompt);
bool isBlank(string text);
string readText(string prompt);

// File handling
void addDefaultItem(int id, string name, string category, int price, bool available);
void loadDefaultMenu();
void loadMenu();
void saveMenu();
void loadCustomers();
void saveNewCustomer(Customer newCustomer);
int countOrders();
void saveOrder(int orderId, int customerIndex, OrderItem cart[], int cartCount, int total);

// Menus and screens
void displayMainMenu();
void displayCustomerMenu();
void displayAdminMenu();
void displayMealCategories();
void displayFoodMenu(int categoryIndex);
void viewAllFoodItems();
int findFoodIndex(int foodId);

// Customer section
void customerSection();
void browseMenu();
void customerAccountMenu();
int registerCustomer();
int loginCustomer();
void placeOrder(int customerIndex);
int addItemToCart(int categoryIndex, OrderItem cart[], int cartCount);
void displayCart(OrderItem cart[], int cartCount);
int calculateBill(OrderItem cart[], int cartCount);
bool checkout(int customerIndex, OrderItem cart[], int cartCount);
void generateReceipt(int orderId, int customerIndex, OrderItem cart[], int cartCount, int total);

// Admin section
void adminSection();
bool adminLogin();
int chooseCategory();
int generateFoodId(int categoryIndex);
void addFoodItem();
void updateFoodItem();
void removeFoodItem();
void changeAvailability();
void viewOrders();
void printOrderItems(string itemsText);

// ============================================================
//                         MAIN
// ============================================================
// main() only controls the overall flow of the program.
int main() {
    loadMenu();        // read food items from menu.txt
    loadCustomers();   // read accounts from customers.txt

    int choice = 0;
    while (choice != 3) {
        displayMainMenu();
        choice = readNumber("  Enter your choice (1-3): ");

        switch (choice) {
            case 1:
                customerSection();
                break;
            case 2:
                adminSection();
                break;
            case 3:
                printHeading("THANK YOU FOR VISITING FOODHUB!");
                printCentered("See you again soon :)");
                printLine('=');
                break;
            default:
                showError("Invalid choice! Please enter 1, 2 or 3.");
                pauseScreen();
        }
    }
    return 0;
}

// ============================================================
//                 DISPLAY HELPER FUNCTIONS
// ============================================================

// Prints a full line of one symbol, e.g. ======
void printLine(char symbol) {
    for (int i = 0; i < SCREEN_WIDTH; i++) {
        cout << symbol;
    }
    cout << endl;
}

// Prints text in the middle of the screen width
void printCentered(string text) {
    int length = text.length();
    int spaces = (SCREEN_WIDTH - length) / 2;
    for (int i = 0; i < spaces; i++) {
        cout << " ";
    }
    cout << text << endl;
}

// Prints a title between two borders
void printHeading(string title) {
    cout << endl;
    printLine('=');
    printCentered(title);
    printLine('=');
}

void showSuccess(string message) {
    cout << "\n  [SUCCESS] " << message << endl;
}

void showError(string message) {
    cout << "\n  [ERROR] " << message << endl;
}

// Waits until the user presses Enter
void pauseScreen() {
    string dummy;
    cout << "\n  Press Enter to continue...";
    getline(cin, dummy);
    checkEndOfInput();
}

// ============================================================
//                 INPUT HELPER FUNCTIONS
// ============================================================

// If the input stream has ended (e.g. Ctrl+Z / Ctrl+D), close safely.
// All data is already saved after every change, so nothing is lost.
void checkEndOfInput() {
    if (cin.eof()) {
        cout << "\n\n  Input ended. Closing FoodHub. Goodbye!" << endl;
        exit(0);
    }
}

// Reads a whole number safely. If the user types letters,
// the error is cleared and the user is asked again (no crash).
int readNumber(string prompt) {
    int number;
    while (true) {
        cout << prompt;
        cin >> number;
        checkEndOfInput();

        if (cin.fail()) {
            cin.clear();               // clear the error state
            cin.ignore(1000, '\n');    // throw away the wrong input
            showError("Please enter a valid number.");
        } else {
            cin.ignore(1000, '\n');    // remove the leftover Enter key
            return number;
        }
    }
}

// Returns true if the text is empty or only spaces
bool isBlank(string text) {
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] != ' ') {
            return false;
        }
    }
    return true;
}

// Reads a line of text that is not empty and has no '|' symbol
// ('|' is used to separate fields in our text files)
string readText(string prompt) {
    string text;
    while (true) {
        cout << prompt;
        getline(cin, text);
        checkEndOfInput();

        if (isBlank(text)) {
            showError("This field cannot be empty.");
        } else if (text.find('|') != string::npos) {
            showError("The '|' character is not allowed.");
        } else {
            return text;
        }
    }
}

// ============================================================
//                 FILE HANDLING FUNCTIONS
// ============================================================

// Adds one item to the menu array (used for the default menu)
void addDefaultItem(int id, string name, string category, int price, bool available) {
    menu[foodCount].id = id;
    menu[foodCount].name = name;
    menu[foodCount].category = category;
    menu[foodCount].price = price;
    menu[foodCount].available = available;
    foodCount++;
}

// The starting menu, used only the first time (when menu.txt does not exist)
void loadDefaultMenu() {
    foodCount = 0;

    // Breakfast (IDs 101 onwards)
    addDefaultItem(101, "Paratha", "Breakfast", 80, true);
    addDefaultItem(102, "Omelette", "Breakfast", 120, true);
    addDefaultItem(103, "Aloo Paratha", "Breakfast", 150, true);
    addDefaultItem(104, "Halwa Puri", "Breakfast", 180, true);
    addDefaultItem(105, "Channay with Naan", "Breakfast", 200, true);
    addDefaultItem(106, "French Toast", "Breakfast", 220, true);
    addDefaultItem(107, "Pancakes", "Breakfast", 250, true);

    // Lunch (IDs 201 onwards)
    addDefaultItem(201, "Daal Chawal", "Lunch", 220, true);
    addDefaultItem(202, "Chicken Shawarma", "Lunch", 250, true);
    addDefaultItem(203, "Chicken Biryani", "Lunch", 350, true);
    addDefaultItem(204, "Beef Pulao", "Lunch", 400, true);
    addDefaultItem(205, "Zinger Burger", "Lunch", 450, true);
    addDefaultItem(206, "Chicken Karahi (Half)", "Lunch", 900, true);

    // Dinner (IDs 301 onwards)
    addDefaultItem(301, "Garlic Naan", "Dinner", 70, true);
    addDefaultItem(302, "Chicken Tikka", "Dinner", 400, true);
    addDefaultItem(303, "Seekh Kabab (4 pcs)", "Dinner", 480, true);
    addDefaultItem(304, "Beef Nihari", "Dinner", 550, true);
    addDefaultItem(305, "Fish Fry", "Dinner", 800, false);
    addDefaultItem(306, "Chicken Handi", "Dinner", 950, true);
    addDefaultItem(307, "Mutton Karahi (Half)", "Dinner", 1600, true);

    // High Tea (IDs 401 onwards)
    addDefaultItem(401, "Samosa", "High Tea", 50, true);
    addDefaultItem(402, "Doodh Patti Chai", "High Tea", 60, true);
    addDefaultItem(403, "Vegetable Pakora", "High Tea", 150, true);
    addDefaultItem(404, "Chicken Roll", "High Tea", 180, true);
    addDefaultItem(405, "Cold Coffee", "High Tea", 280, true);
    addDefaultItem(406, "Chocolate Cake Slice", "High Tea", 300, false);
    addDefaultItem(407, "Club Sandwich", "High Tea", 350, true);
}

// Reads all food items from menu.txt into the menu array.
// File format (one item per line):  id|name|category|price|available
void loadMenu() {
    ifstream inFile(MENU_FILE);

    // First run: no file yet, so create it with the default menu
    if (!inFile) {
        loadDefaultMenu();
        saveMenu();
        return;
    }

    foodCount = 0;
    int id, price, available;
    string name, category;

    while (foodCount < MAX_FOOD && inFile >> id) {
        inFile.ignore();                    // skip the '|' after the id
        getline(inFile, name, '|');         // read up to the next '|'
        getline(inFile, category, '|');
        inFile >> price;
        inFile.ignore();                    // skip the '|' after the price
        inFile >> available;                // 1 = available, 0 = not

        menu[foodCount].id = id;
        menu[foodCount].name = name;
        menu[foodCount].category = category;
        menu[foodCount].price = price;
        menu[foodCount].available = (available == 1);
        foodCount++;
    }
    inFile.close();
}

// Writes the whole menu array back to menu.txt (overwrites the file)
void saveMenu() {
    ofstream outFile(MENU_FILE);
    if (!outFile) {
        showError("Could not save the menu file!");
        return;
    }
    for (int i = 0; i < foodCount; i++) {
        outFile << menu[i].id << "|"
                << menu[i].name << "|"
                << menu[i].category << "|"
                << menu[i].price << "|"
                << menu[i].available << endl;   // bool prints as 1 or 0
    }
    outFile.close();
}

// Reads all accounts from customers.txt.
// File format (one customer per line):  name|username|password
void loadCustomers() {
    ifstream inFile(CUSTOMER_FILE);
    if (!inFile) {
        return;   // no customers registered yet
    }

    customerCount = 0;
    string name, username, password;

    while (customerCount < MAX_CUSTOMERS && getline(inFile, name, '|')) {
        getline(inFile, username, '|');
        getline(inFile, password);          // read till the end of the line

        customers[customerCount].name = name;
        customers[customerCount].username = username;
        customers[customerCount].password = password;
        customerCount++;
    }
    inFile.close();
}

// Adds one new customer to the end of customers.txt
void saveNewCustomer(Customer newCustomer) {
    ofstream outFile(CUSTOMER_FILE, ios::app);   // ios::app = append mode
    if (!outFile) {
        showError("Could not save the customer file!");
        return;
    }
    outFile << newCustomer.name << "|"
            << newCustomer.username << "|"
            << newCustomer.password << endl;
    outFile.close();
}

// Counts how many orders are saved (one order per line in orders.txt)
int countOrders() {
    ifstream inFile(ORDER_FILE);
    if (!inFile) {
        return 0;
    }
    int count = 0;
    string line;
    while (getline(inFile, line)) {
        if (!isBlank(line)) {
            count++;
        }
    }
    inFile.close();
    return count;
}

// Adds one confirmed order to the end of orders.txt.
// File format: orderId|customerName|username|item1;item2;...|total
void saveOrder(int orderId, int customerIndex, OrderItem cart[], int cartCount, int total) {
    ofstream outFile(ORDER_FILE, ios::app);
    if (!outFile) {
        showError("Could not save the order file!");
        return;
    }

    // Build one text line describing all the items, separated by ';'
    string itemsText = "";
    for (int i = 0; i < cartCount; i++) {
        if (i > 0) {
            itemsText += ";";
        }
        itemsText += cart[i].name + " x " + to_string(cart[i].quantity)
                   + " = Rs. " + to_string(cart[i].price * cart[i].quantity);
    }

    outFile << orderId << "|"
            << customers[customerIndex].name << "|"
            << customers[customerIndex].username << "|"
            << itemsText << "|"
            << total << endl;
    outFile.close();
}

// ============================================================
//                 MENUS AND SCREENS
// ============================================================

void displayMainMenu() {
    cout << endl;
    printLine('*');
    cout << "          _____               _ _   _       _\n";
    cout << "         |  ___|__   ___   __| | | | |_   _| |__\n";
    cout << "         | |_ / _ \\ / _ \\ / _` | |_| | | | | '_ \\\n";
    cout << "         |  _| (_) | (_) | (_| |  _  | |_| | |_) |\n";
    cout << "         |_|  \\___/ \\___/ \\__,_|_| |_|\\__,_|_.__/\n";
    cout << endl;
    printCentered("~ Your Food, Your Choice! ~");
    printLine('*');
    cout << endl;
    printCentered("MAIN MENU");
    printLine('-');
    cout << "  1. Customer Section\n";
    cout << "  2. Admin Section\n";
    cout << "  3. Exit\n";
    printLine('-');
}

void displayCustomerMenu() {
    printHeading("CUSTOMER SECTION");
    cout << "  1. Browse Food Menu\n";
    cout << "  2. Place an Order (Login / Register)\n";
    cout << "  3. Back to Main Menu\n";
    printLine('-');
}

void displayAdminMenu() {
    printHeading("ADMIN DASHBOARD");
    cout << "  Food Items: " << foodCount
         << "   |   Customers: " << customerCount
         << "   |   Orders: " << countOrders() << endl;
    printLine('-');
    cout << "  1. View All Food Items\n";
    cout << "  2. Add New Food Item\n";
    cout << "  3. Update Food Item Price\n";
    cout << "  4. Remove Food Item\n";
    cout << "  5. Change Food Availability\n";
    cout << "  6. View All Customer Orders\n";
    cout << "  7. Logout\n";
    printLine('-');
}

// Shows the four categories (the caller adds its own extra options)
void displayMealCategories() {
    cout << "  1. Breakfast\n";
    cout << "  2. Lunch\n";
    cout << "  3. Dinner\n";
    cout << "  4. High Tea\n";
}

// Shows all food items of one category in a neat table
void displayFoodMenu(int categoryIndex) {
    string category = categoryNames[categoryIndex];
    printHeading(category + " Menu");

    cout << "  " << left << setw(8) << "ID" << setw(28) << "Food Item"
         << setw(12) << "Price" << "Status" << endl;
    printLine('-');

    int itemsShown = 0;
    for (int i = 0; i < foodCount; i++) {
        if (menu[i].category == category) {
            cout << "  " << left << setw(8) << menu[i].id
                 << setw(28) << menu[i].name
                 << "Rs. " << setw(8) << menu[i].price;
            if (menu[i].available) {
                cout << "Available";
            } else {
                cout << "Not Available";
            }
            cout << endl;
            itemsShown++;
        }
    }

    if (itemsShown == 0) {
        cout << "  No food items in this category yet.\n";
    }
    printLine('-');
}

// Shows the menus of all four categories
void viewAllFoodItems() {
    for (int i = 0; i < 4; i++) {
        displayFoodMenu(i);
    }
}

// Searches the menu array for a food ID.
// Returns the position (index) of the item, or -1 if not found.
int findFoodIndex(int foodId) {
    for (int i = 0; i < foodCount; i++) {
        if (menu[i].id == foodId) {
            return i;
        }
    }
    return -1;
}

// ============================================================
//                 CUSTOMER SECTION
// ============================================================

void customerSection() {
    int choice = 0;
    while (choice != 3) {
        displayCustomerMenu();
        choice = readNumber("  Enter your choice (1-3): ");

        switch (choice) {
            case 1:
                browseMenu();
                break;
            case 2:
                customerAccountMenu();
                break;
            case 3:
                break;   // go back to the main menu
            default:
                showError("Invalid choice! Please enter 1, 2 or 3.");
                pauseScreen();
        }
    }
}

// Browsing does NOT need a login
void browseMenu() {
    int choice = 0;
    while (choice != 5) {
        printHeading("BROWSE FOOD MENU");
        displayMealCategories();
        cout << "  5. Back to Customer Menu\n";
        printLine('-');
        choice = readNumber("  Select a category (1-5): ");

        switch (choice) {
            case 1:
            case 2:
            case 3:
            case 4:
                displayFoodMenu(choice - 1);   // choice 1 -> index 0
                pauseScreen();
                break;
            case 5:
                break;
            default:
                showError("Invalid choice! Please enter a number from 1 to 5.");
                pauseScreen();
        }
    }
}

// Asks the customer to log in or create an account before ordering
void customerAccountMenu() {
    int choice = 0;
    while (choice != 3) {
        printHeading("CUSTOMER ACCOUNT");
        cout << "  To place an order, please log in or create an account.\n";
        printLine('-');
        cout << "  1. Login\n";
        cout << "  2. Create New Account\n";
        cout << "  3. Back\n";
        printLine('-');
        choice = readNumber("  Enter your choice (1-3): ");

        int customerIndex = -1;
        switch (choice) {
            case 1:
                customerIndex = loginCustomer();
                break;
            case 2:
                customerIndex = registerCustomer();
                break;
            case 3:
                break;
            default:
                showError("Invalid choice! Please enter 1, 2 or 3.");
                pauseScreen();
        }

        // If login or registration worked, start ordering
        if (customerIndex != -1) {
            placeOrder(customerIndex);
            showSuccess("You have been logged out. Come back soon!");
            pauseScreen();
            choice = 3;   // return to the customer menu
        }
    }
}

// Creates a new account. Returns the new customer's index, or -1.
int registerCustomer() {
    printHeading("CREATE NEW ACCOUNT");

    if (customerCount >= MAX_CUSTOMERS) {
        showError("Sorry, no more accounts can be created.");
        pauseScreen();
        return -1;
    }

    Customer newCustomer;
    newCustomer.name = readText("  Enter your full name : ");

    // Keep asking until the username is valid and not already taken
    bool validUsername = false;
    while (!validUsername) {
        newCustomer.username = readText("  Choose a username (0 to cancel): ");

        if (newCustomer.username == "0") {
            return -1;   // user cancelled
        }

        validUsername = true;
        if (newCustomer.username.find(' ') != string::npos) {
            showError("Username cannot contain spaces.");
            validUsername = false;
        } else {
            // Check for duplicate usernames
            for (int i = 0; i < customerCount; i++) {
                if (customers[i].username == newCustomer.username) {
                    showError("This username is already taken. Try another one.");
                    validUsername = false;
                    break;
                }
            }
        }
    }

    // Keep asking until the password is at least 4 characters
    newCustomer.password = readText("  Choose a password (min 4 characters): ");
    while (newCustomer.password.length() < 4) {
        showError("Password must be at least 4 characters long.");
        newCustomer.password = readText("  Choose a password (min 4 characters): ");
    }

    // Store in the array and in the file
    customers[customerCount] = newCustomer;
    customerCount++;
    saveNewCustomer(newCustomer);

    showSuccess("Account created! Welcome to FoodHub, " + newCustomer.name + ".");
    pauseScreen();
    return customerCount - 1;   // index of the new customer
}

// Checks username and password. Returns the customer's index, or -1.
int loginCustomer() {
    printHeading("CUSTOMER LOGIN");
    string username = readText("  Username: ");
    string password = readText("  Password: ");

    for (int i = 0; i < customerCount; i++) {
        if (customers[i].username == username && customers[i].password == password) {
            showSuccess("Login successful! Welcome back, " + customers[i].name + ".");
            pauseScreen();
            return i;
        }
    }

    showError("Incorrect username or password. Please try again.");
    pauseScreen();
    return -1;
}

// The ordering screen: add items, view cart, checkout or cancel
void placeOrder(int customerIndex) {
    OrderItem cart[MAX_CART];   // items chosen by the customer
    int cartCount = 0;          // how many different items are in the cart
    bool ordering = true;

    while (ordering) {
        printHeading("PLACE YOUR ORDER");
        cout << "  Customer: " << customers[customerIndex].name
             << "   |   Items in cart: " << cartCount
             << "   |   Bill: Rs. " << calculateBill(cart, cartCount) << endl;
        printLine('-');
        displayMealCategories();
        cout << "  5. View My Cart\n";
        cout << "  6. Finish Ordering & Checkout\n";
        cout << "  7. Cancel Order & Logout\n";
        printLine('-');
        int choice = readNumber("  Enter your choice (1-7): ");

        switch (choice) {
            case 1:
            case 2:
            case 3:
            case 4:
                cartCount = addItemToCart(choice - 1, cart, cartCount);
                break;
            case 5:
                printHeading("MY CART");
                displayCart(cart, cartCount);
                pauseScreen();
                break;
            case 6:
                if (cartCount == 0) {
                    showError("Your cart is empty. Please add at least one item.");
                    pauseScreen();
                } else if (checkout(customerIndex, cart, cartCount)) {
                    ordering = false;   // order placed, leave the loop
                }
                break;
            case 7:
                showSuccess("Order cancelled. Nothing was charged.");
                ordering = false;
                break;
            default:
                showError("Invalid choice! Please enter a number from 1 to 7.");
                pauseScreen();
        }
    }
}

// Shows one category and lets the customer add an item to the cart.
// Returns the (possibly updated) number of items in the cart.
int addItemToCart(int categoryIndex, OrderItem cart[], int cartCount) {
    displayFoodMenu(categoryIndex);
    int foodId = readNumber("  Enter Food ID to add (0 to go back): ");
    if (foodId == 0) {
        return cartCount;
    }

    // The ID must exist AND belong to the category being shown
    int index = findFoodIndex(foodId);
    if (index == -1 || menu[index].category != categoryNames[categoryIndex]) {
        showError("Invalid Food ID. Please choose an ID from the list above.");
        pauseScreen();
        return cartCount;
    }

    if (!menu[index].available) {
        showError(menu[index].name + " is currently not available.");
        pauseScreen();
        return cartCount;
    }

    int quantity = readNumber("  Enter quantity (1-" + to_string(MAX_QUANTITY) + "): ");
    if (quantity < 1 || quantity > MAX_QUANTITY) {
        showError("Invalid quantity. It must be between 1 and " + to_string(MAX_QUANTITY) + ".");
        pauseScreen();
        return cartCount;
    }

    // If the item is already in the cart, just increase the quantity
    for (int i = 0; i < cartCount; i++) {
        if (cart[i].foodId == foodId) {
            cart[i].quantity += quantity;
            showSuccess(to_string(quantity) + " more " + menu[index].name
                        + " added. Total quantity: " + to_string(cart[i].quantity));
            pauseScreen();
            return cartCount;
        }
    }

    if (cartCount >= MAX_CART) {
        showError("Your cart is full. Please checkout first.");
        pauseScreen();
        return cartCount;
    }

    // Add a new line to the cart
    cart[cartCount].foodId = menu[index].id;
    cart[cartCount].name = menu[index].name;
    cart[cartCount].price = menu[index].price;
    cart[cartCount].quantity = quantity;
    cartCount++;

    showSuccess(to_string(quantity) + " x " + menu[index].name + " added to your cart.");
    pauseScreen();
    return cartCount;
}

// Prints the items in the cart as a table with the total
void displayCart(OrderItem cart[], int cartCount) {
    if (cartCount == 0) {
        cout << "  Your cart is empty.\n";
        return;
    }

    cout << "  " << left << setw(5) << "No." << setw(26) << "Item"
         << setw(10) << "Price" << setw(6) << "Qty" << "Subtotal" << endl;
    printLine('-');

    for (int i = 0; i < cartCount; i++) {
        cout << "  " << left << setw(5) << i + 1
             << setw(26) << cart[i].name
             << setw(10) << cart[i].price
             << setw(6) << cart[i].quantity
             << "Rs. " << cart[i].price * cart[i].quantity << endl;
    }

    printLine('-');
    cout << "  " << left << setw(47) << "TOTAL BILL" << "Rs. "
         << calculateBill(cart, cartCount) << endl;
    printLine('-');
}

// Adds up price x quantity for every item in the cart
int calculateBill(OrderItem cart[], int cartCount) {
    int total = 0;
    for (int i = 0; i < cartCount; i++) {
        total += cart[i].price * cart[i].quantity;
    }
    return total;
}

// Shows the order summary and asks for confirmation.
// Returns true if the order was confirmed and saved.
bool checkout(int customerIndex, OrderItem cart[], int cartCount) {
    printHeading("ORDER SUMMARY");
    displayCart(cart, cartCount);
    cout << "  1. Confirm & Place Order\n";
    cout << "  2. Go Back (keep ordering)\n";
    printLine('-');
    int choice = readNumber("  Enter your choice (1-2): ");

    if (choice != 1) {
        return false;
    }

    int total = calculateBill(cart, cartCount);
    int orderId = 1000 + countOrders() + 1;   // first order is 1001

    saveOrder(orderId, customerIndex, cart, cartCount, total);
    generateReceipt(orderId, customerIndex, cart, cartCount, total);
    pauseScreen();
    return true;
}

// Prints the final receipt
void generateReceipt(int orderId, int customerIndex, OrderItem cart[], int cartCount, int total) {
    printHeading("FOODHUB - ORDER RECEIPT");
    cout << "  Order ID      : " << orderId << endl;
    cout << "  Customer Name : " << customers[customerIndex].name << endl;
    cout << "  Username      : " << customers[customerIndex].username << endl;
    printLine('-');
    displayCart(cart, cartCount);
    cout << "  Payment Method : Cash on Delivery" << endl;
    cout << "  Amount Payable : Rs. " << total << endl;
    cout << endl;
    printCentered("*** ORDER CONFIRMED! ***");
    printCentered("Thank you for ordering from FoodHub.");
    printCentered("Your food will be ready shortly.");
    printLine('=');
}

// ============================================================
//                 ADMIN SECTION
// ============================================================

void adminSection() {
    if (!adminLogin()) {
        pauseScreen();
        return;
    }

    int choice = 0;
    while (choice != 7) {
        displayAdminMenu();
        choice = readNumber("  Enter your choice (1-7): ");

        switch (choice) {
            case 1:
                viewAllFoodItems();
                break;
            case 2:
                addFoodItem();
                break;
            case 3:
                updateFoodItem();
                break;
            case 4:
                removeFoodItem();
                break;
            case 5:
                changeAvailability();
                break;
            case 6:
                viewOrders();
                break;
            case 7:
                showSuccess("Admin logged out successfully.");
                break;
            default:
                showError("Invalid choice! Please enter a number from 1 to 7.");
        }
        pauseScreen();
    }
}

// Admin gets 3 attempts to enter the correct credentials
bool adminLogin() {
    printHeading("ADMIN LOGIN");
    for (int attempt = 1; attempt <= 3; attempt++) {
        string username = readText("  Admin Username: ");
        string password = readText("  Admin Password: ");

        if (username == ADMIN_USERNAME && password == ADMIN_PASSWORD) {
            showSuccess("Welcome, Admin!");
            return true;
        }
        showError("Wrong admin username or password. Attempts left: " + to_string(3 - attempt));
        cout << endl;
    }
    showError("Too many failed attempts. Returning to the main menu.");
    return false;
}

// Asks the admin to pick a category. Returns 0-3, or -1 for cancel.
int chooseCategory() {
    cout << "\n  Select a category:\n";
    displayMealCategories();
    cout << "  5. Cancel\n";
    int choice = readNumber("  Enter your choice (1-5): ");

    if (choice >= 1 && choice <= 4) {
        return choice - 1;
    }
    if (choice != 5) {
        showError("Invalid category.");
    }
    return -1;
}

// New ID = highest ID in that category + 1
// (Breakfast starts at 101, Lunch at 201, Dinner at 301, High Tea at 401)
int generateFoodId(int categoryIndex) {
    int highestId = (categoryIndex + 1) * 100;
    for (int i = 0; i < foodCount; i++) {
        if (menu[i].category == categoryNames[categoryIndex] && menu[i].id > highestId) {
            highestId = menu[i].id;
        }
    }
    return highestId + 1;
}

void addFoodItem() {
    printHeading("ADD NEW FOOD ITEM");

    if (foodCount >= MAX_FOOD) {
        showError("The menu is full. Remove an item first.");
        return;
    }

    int categoryIndex = chooseCategory();
    if (categoryIndex == -1) {
        return;
    }

    string name = readText("  Enter food name: ");
    if (name.length() > 25) {
        showError("Food name is too long (maximum 25 characters).");
        return;
    }

    // Do not allow the same name twice in one category
    for (int i = 0; i < foodCount; i++) {
        if (menu[i].name == name && menu[i].category == categoryNames[categoryIndex]) {
            showError(name + " already exists in " + categoryNames[categoryIndex] + ".");
            return;
        }
    }

    int price = readNumber("  Enter price (Rs.): ");
    if (price <= 0 || price > MAX_PRICE) {
        showError("Invalid price. It must be between 1 and " + to_string(MAX_PRICE) + ".");
        return;
    }

    // Store the new item at the end of the array
    menu[foodCount].id = generateFoodId(categoryIndex);
    menu[foodCount].name = name;
    menu[foodCount].category = categoryNames[categoryIndex];
    menu[foodCount].price = price;
    menu[foodCount].available = true;
    foodCount++;

    saveMenu();
    showSuccess(name + " added to " + categoryNames[categoryIndex]
                + " with ID " + to_string(menu[foodCount - 1].id) + ".");
}

void updateFoodItem() {
    printHeading("UPDATE FOOD ITEM PRICE");
    viewAllFoodItems();

    int foodId = readNumber("  Enter Food ID to update (0 to cancel): ");
    if (foodId == 0) {
        return;
    }

    int index = findFoodIndex(foodId);
    if (index == -1) {
        showError("No food item found with ID " + to_string(foodId) + ".");
        return;
    }

    cout << "  Current price of " << menu[index].name << ": Rs. " << menu[index].price << endl;
    int newPrice = readNumber("  Enter new price (Rs.): ");
    if (newPrice <= 0 || newPrice > MAX_PRICE) {
        showError("Invalid price. It must be between 1 and " + to_string(MAX_PRICE) + ".");
        return;
    }

    menu[index].price = newPrice;
    saveMenu();
    showSuccess("Price of " + menu[index].name + " updated to Rs. " + to_string(newPrice) + ".");
}

void removeFoodItem() {
    printHeading("REMOVE FOOD ITEM");
    viewAllFoodItems();

    int foodId = readNumber("  Enter Food ID to remove (0 to cancel): ");
    if (foodId == 0) {
        return;
    }

    int index = findFoodIndex(foodId);
    if (index == -1) {
        showError("No food item found with ID " + to_string(foodId) + ".");
        return;
    }

    string removedName = menu[index].name;
    cout << "  Are you sure you want to remove " << removedName << "?\n";
    int confirm = readNumber("  1 = Yes, 2 = No: ");
    if (confirm != 1) {
        cout << "\n  Removal cancelled.\n";
        return;
    }

    // Shift every item after it one place to the left
    for (int i = index; i < foodCount - 1; i++) {
        menu[i] = menu[i + 1];
    }
    foodCount--;

    saveMenu();
    showSuccess(removedName + " has been removed from the menu.");
}

void changeAvailability() {
    printHeading("CHANGE FOOD AVAILABILITY");
    viewAllFoodItems();

    int foodId = readNumber("  Enter Food ID (0 to cancel): ");
    if (foodId == 0) {
        return;
    }

    int index = findFoodIndex(foodId);
    if (index == -1) {
        showError("No food item found with ID " + to_string(foodId) + ".");
        return;
    }

    // Flip the availability: true becomes false, false becomes true
    menu[index].available = !menu[index].available;
    saveMenu();

    if (menu[index].available) {
        showSuccess(menu[index].name + " is now AVAILABLE.");
    } else {
        showSuccess(menu[index].name + " is now NOT AVAILABLE.");
    }
}

// Reads orders.txt and prints every order neatly
void viewOrders() {
    printHeading("ALL CUSTOMER ORDERS");

    ifstream inFile(ORDER_FILE);
    if (!inFile) {
        cout << "  No orders have been placed yet.\n";
        return;
    }

    int orderId, total;
    string name, username, items;
    int orderCount = 0;
    int totalSales = 0;

    while (inFile >> orderId) {
        inFile.ignore();                    // skip '|'
        getline(inFile, name, '|');
        getline(inFile, username, '|');
        getline(inFile, items, '|');
        inFile >> total;

        cout << "  Order ID : " << orderId << endl;
        cout << "  Customer : " << name << " (" << username << ")" << endl;
        cout << "  Items    :" << endl;
        printOrderItems(items);
        cout << "  Total    : Rs. " << total << endl;
        printLine('-');

        orderCount++;
        totalSales += total;
    }
    inFile.close();

    if (orderCount == 0) {
        cout << "  No orders have been placed yet.\n";
    } else {
        cout << "  Total Orders: " << orderCount
             << "   |   Total Sales: Rs. " << totalSales << endl;
        printLine('=');
    }
}

// Prints the items text, putting each item (separated by ';') on its own line
void printOrderItems(string itemsText) {
    cout << "     - ";
    for (int i = 0; i < (int)itemsText.length(); i++) {
        if (itemsText[i] == ';') {
            cout << endl << "     - ";
        } else {
            cout << itemsText[i];
        }
    }
    cout << endl;
}
