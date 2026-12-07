/*
 * ============================================================
 *        FoodHub - Online Food Ordering System
 *        Programming Fundamentals Semester Project
 * ============================================================
 *
 * Concepts used: variables, if-else, switch, loops, functions,
 * arrays, structures, strings and basic file handling.
 *
 * How a customer orders:
 *   Browse Menu -> pick a menu -> enter Food ID
 *   -> (sign in / sign up the first time) -> enter quantity
 *   -> item goes to the cart -> Checkout / Add more / Browse more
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
const int MAX_CART = 30;         // maximum different items in the cart
const int SCREEN_WIDTH = 64;     // width of borders and separators
const int MAX_QUANTITY = 20;     // largest quantity allowed per item
const int MAX_PRICE = 50000;     // largest price the admin can set
const int CATEGORY_COUNT = 5;    // number of menus

// Values returned by orderFromCategory() to say where to go next
const int BROWSE_OTHER_MENUS = 1;
const int GO_TO_MAIN_MENU = 2;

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
    string category;   // "Breakfast", "Lunch", "Dinner", "High Tea" or "Beverages"
    int price;         // price in Rupees
    bool available;    // true = can be ordered
};

// One registered customer
struct Customer {
    string name;
    string username;
    string password;
};

// One line in the cart (an item plus its quantity)
struct OrderItem {
    int foodId;
    string name;
    int price;
    int quantity;
};

// ------------------------------------------------------------
//                    GLOBAL DATA (ARRAYS)
// ------------------------------------------------------------
// These are used by many functions, so they are global.
FoodItem menu[MAX_FOOD];
int foodCount = 0;               // how many food items are stored

Customer customers[MAX_CUSTOMERS];
int customerCount = 0;           // how many customers are stored

OrderItem cart[MAX_CART];        // the signed-in customer's cart
int cartCount = 0;               // how many different items are in the cart

int loggedInCustomer = -1;       // index of the signed-in customer, -1 = guest

// The five menus (index 0 to 4)
string categoryNames[CATEGORY_COUNT] = {"Breakfast", "Lunch", "Dinner", "High Tea", "Beverages"};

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
void showStatusBar();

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
void saveOrder(int orderId, int total);

// Menus and screens
void displayMainMenu();
void displayAdminMenu();
void displayMealCategories();
void displayFoodMenu(int categoryIndex);
void viewAllFoodItems();
int findFoodIndex(int foodId);

// Customer: browsing and accounts
void browseMenu();
int orderFromCategory(int categoryIndex);
bool accountMenu();
bool registerCustomer();
bool loginCustomer();
void signOut();

// Customer: cart and checkout
bool addItemToCart(int categoryIndex, int foodId);
void displayCart();
int calculateBill();
void removeCartItem();
bool checkout();
void generateReceipt(int orderId, int total);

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
    while (choice != 5) {
        displayMainMenu();
        choice = readNumber("  Enter your choice (1-5): ");

        switch (choice) {
            case 1:
                browseMenu();
                break;
            case 2:
                checkout();
                break;
            case 3:
                // Option 3 is "Sign In / Sign Up" for guests and "Sign Out" for customers
                if (loggedInCustomer == -1) {
                    accountMenu();
                } else {
                    signOut();
                }
                break;
            case 4:
                adminSection();
                break;
            case 5:
                printHeading("THANK YOU FOR VISITING FOODHUB!");
                printCentered("See you again soon :)");
                printLine('=');
                break;
            default:
                showError("Invalid choice! Please enter a number from 1 to 5.");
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

// Shows who is signed in and what is in the cart
void showStatusBar() {
    if (loggedInCustomer == -1) {
        cout << "  Guest (not signed in)";
    } else {
        cout << "  Signed in: " << customers[loggedInCustomer].name;
    }
    cout << "   |   Cart: " << cartCount << " item(s), Rs. " << calculateBill() << endl;
    printLine('-');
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
    addDefaultItem(405, "Dahi Bhalla", "High Tea", 200, true);
    addDefaultItem(406, "Chocolate Cake Slice", "High Tea", 300, false);
    addDefaultItem(407, "Club Sandwich", "High Tea", 350, true);

    // Beverages (IDs 501 onwards)
    addDefaultItem(501, "Mineral Water (500ml)", "Beverages", 60, true);
    addDefaultItem(502, "Soft Drink (345ml)", "Beverages", 100, true);
    addDefaultItem(503, "Fresh Lime", "Beverages", 150, true);
    addDefaultItem(504, "Sweet Lassi", "Beverages", 180, true);
    addDefaultItem(505, "Mango Shake", "Beverages", 250, true);
    addDefaultItem(506, "Cold Coffee", "Beverages", 280, true);
    addDefaultItem(507, "Fresh Orange Juice", "Beverages", 300, false);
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

// Adds the current cart as one confirmed order at the end of orders.txt.
// File format: orderId|customerName|username|item1;item2;...|total
void saveOrder(int orderId, int total) {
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
            << customers[loggedInCustomer].name << "|"
            << customers[loggedInCustomer].username << "|"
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
    showStatusBar();
    printCentered("MAIN MENU");
    printLine('-');
    cout << "  1. Browse Menu & Order\n";
    cout << "  2. View Cart & Checkout\n";
    if (loggedInCustomer == -1) {
        cout << "  3. Sign In / Sign Up\n";
    } else {
        cout << "  3. Sign Out\n";
    }
    cout << "  4. Admin Section\n";
    cout << "  5. Exit\n";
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

// Shows the five menus (the caller adds its own extra options)
void displayMealCategories() {
    for (int i = 0; i < CATEGORY_COUNT; i++) {
        cout << "  " << i + 1 << ". " << categoryNames[i] << endl;
    }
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
        cout << "  No food items in this menu yet.\n";
    }
    printLine('-');
}

// Shows the menus of all five categories
void viewAllFoodItems() {
    for (int i = 0; i < CATEGORY_COUNT; i++) {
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
//                 CUSTOMER: BROWSING AND ACCOUNTS
// ============================================================

// Anyone can browse. Signing in is only needed to add items.
void browseMenu() {
    bool browsing = true;
    while (browsing) {
        printHeading("BROWSE MENU");
        showStatusBar();
        displayMealCategories();
        cout << "  6. Back to Main Menu\n";
        printLine('-');
        int choice = readNumber("  Select a menu (1-6): ");

        if (choice >= 1 && choice <= CATEGORY_COUNT) {
            int next = orderFromCategory(choice - 1);   // choice 1 -> index 0
            if (next == GO_TO_MAIN_MENU) {
                browsing = false;
            }
        } else if (choice == 6) {
            browsing = false;
        } else {
            showError("Invalid choice! Please enter a number from 1 to 6.");
            pauseScreen();
        }
    }
}

// Shows one menu and lets the customer add items from it.
// Returns BROWSE_OTHER_MENUS or GO_TO_MAIN_MENU.
int orderFromCategory(int categoryIndex) {
    while (true) {
        displayFoodMenu(categoryIndex);
        showStatusBar();
        int foodId = readNumber("  Enter Food ID to add to cart (0 = back to menus): ");

        if (foodId == 0) {
            return BROWSE_OTHER_MENUS;
        }

        // If the item could not be added, show this menu again
        if (!addItemToCart(categoryIndex, foodId)) {
            continue;
        }

        // The item was added: ask what to do next
        printLine('-');
        cout << "  What would you like to do next?\n";
        cout << "  1. Proceed to Checkout\n";
        cout << "  2. Add more from " << categoryNames[categoryIndex] << " menu\n";
        cout << "  3. Browse other menus\n";
        cout << "  4. Back to Main Menu (your cart is saved)\n";
        printLine('-');
        int next = readNumber("  Enter your choice (1-4): ");

        switch (next) {
            case 1:
                if (checkout()) {
                    return GO_TO_MAIN_MENU;   // order placed
                }
                break;                        // not placed yet: stay on this menu
            case 2:
                break;                        // show this menu again
            case 3:
                return BROWSE_OTHER_MENUS;
            case 4:
                return GO_TO_MAIN_MENU;
            default:
                showError("Invalid choice. Showing the menu again.");
                pauseScreen();
        }
    }
}

// Lets a guest sign in or create an account.
// Returns true if the customer is now signed in.
bool accountMenu() {
    while (true) {
        printHeading("SIGN IN / SIGN UP");
        cout << "  1. Sign In (I already have an account)\n";
        cout << "  2. Sign Up (create a new account)\n";
        cout << "  3. Cancel\n";
        printLine('-');
        int choice = readNumber("  Enter your choice (1-3): ");

        switch (choice) {
            case 1:
                if (loginCustomer()) {
                    return true;
                }
                break;   // wrong details: show this menu again
            case 2:
                if (registerCustomer()) {
                    return true;
                }
                break;
            case 3:
                return false;
            default:
                showError("Invalid choice! Please enter 1, 2 or 3.");
                pauseScreen();
        }
    }
}

// Creates a new account and signs the customer in.
// Returns true if the account was created.
bool registerCustomer() {
    printHeading("CREATE NEW ACCOUNT");

    if (customerCount >= MAX_CUSTOMERS) {
        showError("Sorry, no more accounts can be created.");
        pauseScreen();
        return false;
    }

    Customer newCustomer;
    newCustomer.name = readText("  Enter your full name : ");

    // Keep asking until the username is valid and not already taken
    bool validUsername = false;
    while (!validUsername) {
        newCustomer.username = readText("  Choose a username (0 to cancel): ");

        if (newCustomer.username == "0") {
            return false;   // user cancelled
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

    loggedInCustomer = customerCount - 1;   // sign the new customer in
    cartCount = 0;
    showSuccess("Account created! Welcome to FoodHub, " + newCustomer.name + ".");
    return true;
}

// Checks username and password. Returns true if they match.
bool loginCustomer() {
    printHeading("CUSTOMER SIGN IN");
    string username = readText("  Username: ");
    string password = readText("  Password: ");

    for (int i = 0; i < customerCount; i++) {
        if (customers[i].username == username && customers[i].password == password) {
            loggedInCustomer = i;
            cartCount = 0;
            showSuccess("Signed in! Welcome back, " + customers[i].name + ".");
            return true;
        }
    }

    showError("Incorrect username or password. Please try again.");
    pauseScreen();
    return false;
}

// Signs the customer out (the cart is emptied)
void signOut() {
    if (cartCount > 0) {
        cout << "\n  Your cart still has " << cartCount << " item(s). Signing out will empty it.\n";
        int confirm = readNumber("  Sign out anyway? 1 = Yes, 2 = No: ");
        if (confirm != 1) {
            return;
        }
    }
    string name = customers[loggedInCustomer].name;
    loggedInCustomer = -1;
    cartCount = 0;
    showSuccess("Goodbye, " + name + "! You have been signed out.");
    pauseScreen();
}

// ============================================================
//                 CUSTOMER: CART AND CHECKOUT
// ============================================================

// Checks the Food ID, makes sure the customer is signed in,
// asks for the quantity and puts the item in the cart.
// Returns true if the item was added.
bool addItemToCart(int categoryIndex, int foodId) {
    // The ID must exist AND belong to the menu being shown
    int index = findFoodIndex(foodId);
    if (index == -1 || menu[index].category != categoryNames[categoryIndex]) {
        showError("Invalid Food ID. Please choose an ID from the list above.");
        pauseScreen();
        return false;
    }

    if (!menu[index].available) {
        showError(menu[index].name + " is currently not available.");
        pauseScreen();
        return false;
    }

    // Guests must sign in (or sign up) before adding to the cart
    if (loggedInCustomer == -1) {
        cout << "\n  You selected " << menu[index].name << ".\n";
        cout << "  Please sign in or create an account to add it to your cart.\n";
        if (!accountMenu()) {
            cout << "\n  Item not added. You can keep browsing as a guest.\n";
            pauseScreen();
            return false;
        }
    }

    cout << "\n  Selected: " << menu[index].name << " - Rs. " << menu[index].price << endl;
    int quantity = readNumber("  Enter quantity (1-" + to_string(MAX_QUANTITY) + "): ");
    if (quantity < 1 || quantity > MAX_QUANTITY) {
        showError("Invalid quantity. It must be between 1 and " + to_string(MAX_QUANTITY) + ".");
        pauseScreen();
        return false;
    }

    // If the item is already in the cart, just increase the quantity
    for (int i = 0; i < cartCount; i++) {
        if (cart[i].foodId == foodId) {
            cart[i].quantity += quantity;
            showSuccess(to_string(quantity) + " more " + menu[index].name
                        + " added. Quantity in cart: " + to_string(cart[i].quantity));
            return true;
        }
    }

    if (cartCount >= MAX_CART) {
        showError("Your cart is full. Please checkout first.");
        pauseScreen();
        return false;
    }

    // Add a new line to the cart
    cart[cartCount].foodId = menu[index].id;
    cart[cartCount].name = menu[index].name;
    cart[cartCount].price = menu[index].price;
    cart[cartCount].quantity = quantity;
    cartCount++;

    showSuccess(to_string(quantity) + " x " + menu[index].name + " added to your cart.");
    return true;
}

// Prints the items in the cart as a table with the total
void displayCart() {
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
    cout << "  " << left << setw(47) << "TOTAL BILL" << "Rs. " << calculateBill() << endl;
    printLine('-');
}

// Adds up price x quantity for every item in the cart
int calculateBill() {
    int total = 0;
    for (int i = 0; i < cartCount; i++) {
        total += cart[i].price * cart[i].quantity;
    }
    return total;
}

// Removes one line from the cart
void removeCartItem() {
    int number = readNumber("  Enter item No. to remove (0 to cancel): ");
    if (number == 0) {
        return;
    }
    if (number < 1 || number > cartCount) {
        showError("Invalid item number.");
        pauseScreen();
        return;
    }

    string removedName = cart[number - 1].name;

    // Shift every item after it one place to the left
    for (int i = number - 1; i < cartCount - 1; i++) {
        cart[i] = cart[i + 1];
    }
    cartCount--;

    showSuccess(removedName + " removed from your cart.");
    pauseScreen();
}

// Shows the cart with options to confirm, remove items or keep shopping.
// Returns true if the order was placed.
bool checkout() {
    while (true) {
        printHeading("MY CART");

        if (cartCount == 0) {
            cout << "  Your cart is empty. Choose 'Browse Menu & Order' to add food.\n";
            pauseScreen();
            return false;
        }

        cout << "  Customer: " << customers[loggedInCustomer].name << endl;
        printLine('-');
        displayCart();
        cout << "  1. Confirm & Place Order\n";
        cout << "  2. Remove an Item\n";
        cout << "  3. Continue Shopping\n";
        printLine('-');
        int choice = readNumber("  Enter your choice (1-3): ");

        switch (choice) {
            case 1: {
                int total = calculateBill();
                int orderId = 1000 + countOrders() + 1;   // first order is 1001
                saveOrder(orderId, total);
                generateReceipt(orderId, total);
                cartCount = 0;                            // empty the cart for the next order
                pauseScreen();
                return true;
            }
            case 2:
                removeCartItem();
                break;
            case 3:
                return false;
            default:
                showError("Invalid choice! Please enter 1, 2 or 3.");
                pauseScreen();
        }
    }
}

// Prints the final receipt
void generateReceipt(int orderId, int total) {
    printHeading("FOODHUB - ORDER RECEIPT");
    cout << "  Order ID      : " << orderId << endl;
    cout << "  Customer Name : " << customers[loggedInCustomer].name << endl;
    cout << "  Username      : " << customers[loggedInCustomer].username << endl;
    printLine('-');
    displayCart();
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

// Asks the admin to pick a menu. Returns 0-4, or -1 for cancel.
int chooseCategory() {
    cout << "\n  Select a menu:\n";
    displayMealCategories();
    cout << "  6. Cancel\n";
    int choice = readNumber("  Enter your choice (1-6): ");

    if (choice >= 1 && choice <= CATEGORY_COUNT) {
        return choice - 1;
    }
    if (choice != 6) {
        showError("Invalid menu.");
    }
    return -1;
}

// New ID = highest ID in that menu + 1
// (Breakfast 101+, Lunch 201+, Dinner 301+, High Tea 401+, Beverages 501+)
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

    // Do not allow the same name twice in one menu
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
