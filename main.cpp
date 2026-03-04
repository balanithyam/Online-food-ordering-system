#include <iostream>
#include <vector>
#include <fstream>
#include <ctime>
#include <exception>
#include <map>
#include <cctype>
#include <sstream>
#include <algorithm>
#include <iomanip>
#include <unordered_set>
using namespace std;
class Menu;
class MenuItem;
class Customer;
class Order;
void displayFormattedMenu(const Menu& menu);
void displayManagerHelpInfo();
void calculateDiscount(const MenuItem& item, string couponCode = "-");
inline void recommendDish(const string& restaurantName);
class InvalidMenuSelection : public exception {
public:
    const char* what() const noexcept override {
        return "Invalid item selection. Please choose a valid item number.";
    }
};
class FileException : public exception {
public:
    const char* what() const noexcept override {
        return "Error opening file.";
    }
};

class MenuItem {
private:
    string name;
    string description;
    double price;
    bool available;
    string category;
    int preparationTime;
    int stock;
    Menu* parentMenu;
    double rating;
    int ratingCount;
public:
    MenuItem(string n, string d, double p, string cat, Menu* menu, bool a, int prepTime, int s) : name(n), description(d), price(p), category(cat), parentMenu(menu),available(a),
    preparationTime(prepTime), stock(s), rating(0.0), ratingCount(0) {}

    MenuItem(string n, string d, double p, string cat, bool a = true, int prepTime = 30, int s = 100) : name(n), description(d), price(p), category(cat), parentMenu(nullptr),
    available(a), preparationTime(prepTime), stock(s), rating(0.0), ratingCount(0) {}
    void rateItem(int score) {
        if (score < 1 || score > 5) {
            cout << "Invalid rating! Please provide a rating from 1 to 5." << endl;
            return;
        }
        double totalRating = rating * ratingCount + score;
        ratingCount++;
        rating = totalRating / ratingCount;
        cout << "Thank you for rating " << name << " with a score of " << score << "!" << endl;
    }
    double getRating() const { return rating; }
    int getRatingCount() const { return ratingCount; }
    string getName() const { return name; }
    string getDescription() const { return description; }
    double getPrice() const { return price; }
    bool isAvailable() const { return available; }
    string getCategory() const { return category; }
    int getPreparationTime() const { return preparationTime; }
    int getStock() const { return stock; }
    Menu* getParentMenu() const { return parentMenu; }
    void setName(const string& n);
    void setDescription(const string& d);
    void setPrice(double p);
    void setStock(int s);
    void setPreparationTime(int time);
    void setCategory(const string& cat);
    void setParentMenu(Menu* menu);
    virtual void displayInfo() const {
        cout << "[" << category << "] " << name << "\nDescription: " << description << "\nPrice: Rs." << price << "\nPrep Time: " << preparationTime << " mins"<< "\nStock: " << stock;
        cout << (available ? "\nStatus: Available" : "\nStatus: Not Available") << endl;
    }
    virtual string getType() const { return "Regular"; }
    virtual string getExtraInfo() const { return ""; }
    void reduceStock(int quantity);
    friend void calculateDiscount(const MenuItem& item, string couponCode);
    friend ostream& operator<<(ostream& os, const MenuItem& item);
    friend ostream& operator<<(ostream& os, const MenuItem& item) {
        os << "[" << item.category << "] " << item.name << "\nDescription: " << item.description << "\nPrice: Rs." << item.price
        << "\nPrep Time: " << item.preparationTime << " mins" << "\nStock: " << item.stock;
        os << (item.available ? "\nStatus: Available" : "\nStatus: Not Available") << endl;
        return os;
    }
    ~MenuItem(){}
};
class SpecialMenuItem : public MenuItem {
private:
    string specialType;
public:
    SpecialMenuItem(string n, string d, double p, string type, string cat, bool a = true, int prepTime = 30, int s = 100) : MenuItem(n, d, p, cat, a, prepTime, s), specialType(type) {}
    void displayInfo() const override {
        MenuItem::displayInfo();
        cout << "Special Type: " << specialType << endl;
    }
    void setSpecialType(const string& type);
    string getType() const override { return "Special"; }
    string getExtraInfo() const override { return specialType; }
    ~SpecialMenuItem(){}
};
class ComboMealItem : public MenuItem {
private:
    vector<MenuItem*> comboItems;
public:
    ComboMealItem(string n, string d, double p, vector<MenuItem*> items, string cat, bool a = true, int prepTime = 45, int s = 50) : MenuItem(n, d, p, cat, a, prepTime, s), comboItems(items) {}
    void displayInfo() const override {
        MenuItem::displayInfo();
        cout << "Combo Includes:\n";
        for (const auto& item : comboItems) {
            cout << "- " << item->getName() << "\n";
        }
    }
    const vector<MenuItem*>& getComboItems() const { return comboItems; }
    string getType() const override { return "Combo"; }
    string getExtraInfo() const override {
        string comboInfo;
        for (const auto& item : comboItems) {
            comboInfo += item->getName() + ", ";
        }
        if (!comboInfo.empty()) comboInfo.erase(comboInfo.length() - 2);
        return comboInfo;
    }
    ~ComboMealItem(){}
};
class CategoryManager {
private:
    vector<string> categories;
    string currentRestaurant;
public:
    void setRestaurant(const string& name) { currentRestaurant = name; }
    void addCategory(const string& category) {
        if (find(categories.begin(), categories.end(), category) == categories.end()) {
            categories.push_back(category);
            cout << "Category '" << category << "' added successfully to " << currentRestaurant << ".\n";
        } else {
            cout << "Category already exists for " << currentRestaurant << "!\n";
        }
    }
    void displayCategories() const {
        cout << "\nAvailable Categories for " << currentRestaurant << ":\n";
        for (int i = 0; i < categories.size(); i++) {
            cout << i+1 << ". " << categories[i] << "\n";
        }
    }
    string getCategory(int index) const {
        if (index >= 1 && index <= categories.size()) {
            return categories[index-1];
        }
        return "";
    }
    bool hasCategories() const { return !categories.empty(); }
    vector<string> getCategories() const { return categories; }
    ~CategoryManager(){}
};
class Menu {
private:
    string restaurantName;
    vector<MenuItem*> items;
    CategoryManager categoryManager;
    bool needsSave = false;
    string filename;
    void toggleItemAvailability() {
        displayMenu();
        cout << "Enter item number to toggle: ";
        int itemNum;
        cin >> itemNum;
        if (itemNum < 1 || itemNum > items.size()) {
            throw InvalidMenuSelection();
        }
        MenuItem* item = items[itemNum - 1];
        bool newStatus = !item->isAvailable();
        item->setStock(newStatus ? 1 : 0);
        cout << "Item " << item->getName() << " is now " << (newStatus ? "AVAILABLE" : "UNAVAILABLE") << endl;
    }
    void removeDuplicateItems() {
        vector<MenuItem*> uniqueItems;
        unordered_set<string> seenNames;
        for (auto item : items) {
            if (seenNames.find(item->getName()) == seenNames.end()) {
                uniqueItems.push_back(item);
                seenNames.insert(item->getName());
            }
            else {
                delete item;
            }
        }
        items = uniqueItems;
    }
public:
    ~Menu() {
        for (auto item : items) {
            delete item;
        }
    }
    void clearMenu() {
        for (auto item : items) {
            delete item;
        }
        items.clear();
    }
    void markDirty() {
        needsSave = true;
    }
    void saveIfNeeded() {
        if (needsSave) {
            saveToFile(filename);
            needsSave = false;
            cout << "Auto-saved menu with updated stocks.\n";
        }
    }
    void addItem(MenuItem* item) {
        items.push_back(item);
        markDirty();
    }
    void displayMenu() {
        cout << "\n--- MENU for " << restaurantName << " ---\n";
        int index = 1;
        for (const auto &item : items) {
            cout << "Item " << index++ << ":\n";
            cout << *item;
            cout << "--------------------\n";
        }
    }
    MenuItem* getItemByName(const string& name) {
        for (auto item : items) {
            if (item->getName() == name) {
                return item;
            }
        }
        return nullptr;
    }
    vector<MenuItem*> getItems() const { return items; }
    CategoryManager& getCategoryManager() { return categoryManager; }
    string getRestaurantName() const { return restaurantName; }
    void setRestaurantName(const string& name) {
        restaurantName = name;
        filename = "menu_" + name + ".txt";
    }
    void updateItemStock() {
        cout << "\nEnter item NAME to update stock: ";
        string itemName;
        cin.ignore();
        getline(cin, itemName);
        MenuItem* selectedItem = nullptr;
        for (auto item : items) {
            if (item->getName() == itemName) {
                selectedItem = item;
                break;
            }
        }
        if (!selectedItem) {
            cout << "Item not found!\n";
            return;
        }
        cout << "Current stock of " << selectedItem->getName() << ": " << selectedItem -> getStock() << endl;
        cout << "Enter new stock quantity: ";
        int newStock;
        cin >> newStock;
        if (newStock >= 0) {
            selectedItem->setStock(newStock);
            cout << "Stock updated successfully!\n";
            saveToFile("menu_" + restaurantName + ".txt");
        } else {
            cout << "Invalid stock quantity!\n";
        }
    }
    void updateItemPrice() {
        cout << "\nEnter item NAME to update price: ";
        string itemName;
        cin.ignore();
        getline(cin, itemName);
        MenuItem* selectedItem = nullptr;
        for (auto item : items) {
            if (item->getName() == itemName) {
                selectedItem = item;
                break;
            }
        }
        if (!selectedItem) {
            cout << "Item not found!\n";
            return;
        }
        cout << "Current price of " << selectedItem->getName() << ": Rs." << selectedItem ->getPrice() << endl;
        cout << "Enter new price: Rs.";
        double newPrice;
        cin >> newPrice;
        if (newPrice >= 0) {
            selectedItem->setPrice(newPrice);
            cout << "Price updated successfully!\n";
            saveToFile("menu_" + restaurantName + ".txt");
        } else {
            cout << "Invalid price!\n";
        }
    }
    void updatePreparationTime() {
        cout << "\nEnter item NAME to update preparation time: ";
        string itemName;
        cin.ignore();
        getline(cin, itemName);
        MenuItem* selectedItem = nullptr;
        for (auto item : items) {
            if (item->getName() == itemName) {
                selectedItem = item;
                break;
            }
        }
        if (!selectedItem) {
            cout << "Item not found!\n";
            return;
        }
        cout << "Current preparation time for " << selectedItem->getName() << ": " << selectedItem->getPreparationTime() << " mins\n";
        cout << "Enter new preparation time (minutes): ";
        int newTime;
        cin >> newTime;
        if (newTime > 0) {
            selectedItem->setPreparationTime(newTime);
            cout << "Preparation time updated successfully!\n";
            saveToFile("menu_" + restaurantName + ".txt");
        } else {
            cout << "Invalid time! Must be greater than 0.\n";
        }
    }
    void displayByCategory() {
        map<string, vector<MenuItem*>> categorizedItems;
        for (auto item : items) {
            if (item->isAvailable()) {
                categorizedItems[item->getCategory()].push_back(item);
            }
        }
        cout << "\n========== MENU BY CATEGORY (" << restaurantName << ") ==========\n";
        for (const auto& pair : categorizedItems) {
            cout << "\nCategory: " << pair.first << "\n";
            for (const auto& item : pair.second) {
                item->displayInfo();
                cout << "--------------------\n";
            }
        }
    }
    void saveToFile(const string& filename) {
        removeDuplicateItems();
        ofstream outFile(filename);
        if (!outFile) throw FileException();
        outFile << "Restaurant: " << restaurantName << endl;
        outFile << "Categories: ";
        for (size_t i = 0; i < categoryManager.getCategories().size(); ++i) {
            if (i != 0) outFile << ",";
            outFile << categoryManager.getCategories()[i];
        }
        outFile << "\n----------------------------------------\n";
        for (const auto& item : items) {
            outFile << "---\n";
            outFile << "Type: " << item->getType() << endl;
            outFile << "Name: " << item->getName() << endl;
            outFile << "Description: " << item->getDescription() << endl;
            outFile << "Price: " << item->getPrice() << endl;
            outFile << "Available: " << (item->isAvailable() ? "Yes" : "No") << endl;
            outFile << "Category: " << item->getCategory() << endl;
            outFile << "PrepTime: " << item->getPreparationTime() << endl;
            outFile << "Stock: " << item->getStock() << endl;
            if (item->getType() != "Regular") {
                outFile << "Extra Info: " << item->getExtraInfo() << endl;
            }
            if (item->getType() == "Combo") {
                outFile << "Combo Items: " << item->getExtraInfo() << endl;
            }
        }
        outFile << "========================================" << endl;
        outFile.close();
    }
    void loadFromFile(const string& filename) {
        ifstream file(filename);
        if (!file) {
            cout << "Creating new menu file: " << filename << endl;
            return;
        }
        clearMenu();
        string line;
        getline(file, line);
        restaurantName = line.substr(line.find(":") + 2);
        getline(file, line);
        string categoriesStr = line.substr(line.find(":") + 2);
        stringstream ss(categoriesStr);
        string category;
        while (getline(ss, category, ',')) {
            categoryManager.addCategory(category);
        }
        getline(file, line);
        while (getline(file, line)) {
            if (line == "---") {
                string type, name, description, category, extraInfo;
                double price = 0;
                bool available = false;
                int prepTime = 0, stock = 0;
                while (getline(file, line) && line != "---" && line != "========================================") {
                    size_t colonPos = line.find(":");
                    string key = line.substr(0, colonPos);
                    string value = line.substr(colonPos + 2);
                    if (key == "Type") type = value;
                    else if (key == "Name") name = value;
                    else if (key == "Description") description = value;
                    else if (key == "Price") price = stod(value);
                    else if (key == "Available") available = (value == "Yes");
                    else if (key == "Category") category = value;
                    else if (key == "PrepTime") prepTime = stoi(value);
                    else if (key == "Stock") stock = stoi(value);
                    else if (key == "Extra Info" || key == "Combo Items") extraInfo = value;
                }
                if (type == "Regular") {
                    addItem(new MenuItem(name, description, price, category, this, available, prepTime, stock));
                }
                else if (type == "Special") {
                    addItem(new SpecialMenuItem(name, description, price, extraInfo, category, available, prepTime, stock));
                }
                else if (type == "Combo") {
                    vector<MenuItem*> comboItems;
                    stringstream itemSS(extraInfo);
                    string itemName;
                    while (getline(itemSS, itemName, ',')) {
                        itemName.erase(0, itemName.find_first_not_of(" \t"));
                        itemName.erase(itemName.find_last_not_of(" \t") + 1);
                        MenuItem* item = getItemByName(itemName);
                        if (item) comboItems.push_back(item);
                    }
                    addItem(new ComboMealItem(name, description, price, comboItems, category, available, prepTime, stock));
                }
            }
        }
        file.close();
        cout << "Menu loaded successfully from " << filename << " with " << items.size() << " items." << endl;
    }
};
void MenuItem::setName(const string& n) {
    name = n;
    if (parentMenu) parentMenu->markDirty();
}
void MenuItem::setDescription(const string& d) {
    description = d;
    if (parentMenu) parentMenu->markDirty();
}
void MenuItem::setPrice(double p) {
    price = p;
    if (parentMenu) parentMenu->markDirty();
}
void MenuItem::setStock(int s) {
    stock = s;
    available = (s > 0);
    if (parentMenu) parentMenu->markDirty();
}
void MenuItem::setPreparationTime(int time) {
    preparationTime = time;
    if (parentMenu) parentMenu->markDirty();
}
void MenuItem::setCategory(const string& cat) {
    category = cat;
    if (parentMenu) parentMenu->markDirty();
}
void MenuItem::setParentMenu(Menu* menu) { parentMenu = menu; }
void MenuItem::reduceStock(int quantity) {
    if (stock >= quantity) {
        stock -= quantity;
        available = (stock > 0);
        if (parentMenu) parentMenu->markDirty();
        cout << "Stock updated: " << name << " now has " << stock << " left\n";
    }
}
void SpecialMenuItem::setSpecialType(const string& type) {
    specialType = type;
    if (getParentMenu()) {
        getParentMenu()->markDirty();
    }
}
class Customer {
private:
    string name;
    string username;
    string password;
    string restaurantName;
    string role;
    string phone;
    string deliveryArea;
    bool isPasswordValid(const string& pass) {
        bool hasUpper = false, hasDigit = false, hasSpecial = false;
        if (pass.length() < 6) return false;
        for (char c : pass) {
            if (isupper(c)) hasUpper = true;
            if (isdigit(c)) hasDigit = true;
            if (!isalnum(c)) hasSpecial = true;
        }
        return (hasUpper && hasDigit && hasSpecial);
    }
    public:
        void setName(const string& n) { name = n; }
        string getName() const { return name; }
        string getRestaurantName() const { return restaurantName; }
        string getRole() const { return role; }
        string getPhone() const { return phone; }
        string getDeliveryArea() const { return deliveryArea; }
        string getUsername() const { return username; }
        void setPassword(const string& newPass) {
            if (isPasswordValid(newPass)) {
                password = newPass;
            } else {
                cout << "Weak password! Password not changed.\n";
            }
        }
        void signup() {
            cout << "\n*************************** SIGN UP PAGE ***************************\n";
            cout << "=> Enter new username: ";
            cin >> username;
            while (true) {
                cout << "=> Enter new password (min 6 chars, 1 uppercase, 1 digit, 1 special char): ";
                cin >> password;
                if (isPasswordValid(password)) break;
                cout << "Weak password! Try again.\n";
            }
            cout << "=> Select role (1=Customer, 2=Manager, 3=Super Admin): ";
            int roleChoice;
            cin >> roleChoice;
            cin.ignore();
            role = (roleChoice == 1) ? "customer" : (roleChoice == 2) ? "manager" : "superadmin";
            if (role == "manager" || role == "customer") {
                cout << "=> Enter restaurant name: ";
                getline(cin, restaurantName);
            } else {
                restaurantName = "ALL";
            }
            cout << "=> Sign up successful! Please login with your credentials.\n";
        }
        bool login() {
            cout << "\n**************************** LOGIN PAGE ****************************\n";
            cout << "=> Enter username: ";
            string inputUser;
            cin >> inputUser;
            cout << "=> Enter password: ";
            string inputPass;
            cin >> inputPass;
            if (inputUser == username && inputPass == password) {
                cout << "/// Login successful! Welcome as " << role << ".\n";
                return true;
            }
            cout << "/// Invalid credentials!\n";
            return false;
        }
        void setDeliveryDetails() {
            cout << "\n********************** CUSTOMER DETAILS PAGE **********************\n";
            cout << "=> Name: ";
            cin.ignore();
            getline(cin, name);
            cout << "=> Phone number: ";
            getline(cin, phone);
            cout << "=> Delivery area (1-6):\n";
            cout << "[1] Bryant Nagar\n[2] Millerpuram\n[3] Palayamkottai Road\n";
            cout << "[4] Pudukottai\n[5] Tenkasi\n[6] Vadasery\n";
            cout << "Enter choice: ";
            int area;
            cin >> area;
            switch(area) {
                case 1: deliveryArea = "Bryant Nagar"; break;
                case 2: deliveryArea = "Millerpuram"; break;
                case 3: deliveryArea = "Palayamkottai Road"; break;
                case 4: deliveryArea = "Pudukottai "; break;
                case 5: deliveryArea = "Tenkasi"; break;
                case 6: deliveryArea = "Vadasery"; break;
                default: deliveryArea = "Unknown";
            }
        }
        ~Customer(){}
};
template <typename T>
class GenericOrder {
protected:
    vector<pair<T*, int>> orderedItems;
    double totalAmount = 0;
    string orderTime, deliveryTime, orderStatus;
    Customer* customer;
    string restaurantName;
    int totalPreparationTime = 0;
    string getCurrentTime() {
        time_t now = time(0);
        return ctime(&now);
    }
public:
    GenericOrder(Customer& c, const string& restaurant)
    : customer(&c), restaurantName(restaurant),
    orderStatus("Preparing"), deliveryTime("Not Delivered Yet") {
        orderTime = getCurrentTime();
    }
    const vector<pair<T*, int>>& getOrderedItems() const{ return orderedItems; }
    void addItem(T* item, int quantity = 1, string couponCode = "-") {
        if (item && item->isAvailable() && item->getStock() >= quantity) {
            orderedItems.emplace_back(item, quantity);
            totalAmount += item->getPrice() * quantity;
            totalPreparationTime += item->getPreparationTime();
            item->reduceStock(quantity);
            calculateDiscount(*item, couponCode);
            cout << "Added " << quantity << " x " << item->getName() << " (Remaining stock: " << item->getStock() << ")\n";
        } else {
            cout << "Cannot add " << item->getName() << ": Not available or insufficient stock (Available: " << item->getStock() << ")\n";
        }
    }
    void removeItem(int index) {
        if (index >= 0 && index < orderedItems.size()) {
            auto& itemPair = orderedItems[index];
            totalAmount -= itemPair.first->getPrice() * itemPair.second;
            totalPreparationTime -= itemPair.first->getPreparationTime();
            itemPair.first->setStock(itemPair.first->getStock() + itemPair.second);
            orderedItems.erase(orderedItems.begin() + index);
            cout << "Item removed from order.\n";
        } else {
            cout << "Invalid item index.\n";
        }
    }
    double calculateTotal() const {
        return totalAmount;
    }
    ~GenericOrder(){}
};
class Order : public GenericOrder<MenuItem> {
public:
    static void savePaymentRecord(const string& customerName,const string& restaurantName,double amount) {
        ofstream paymentFile("restaurant_payments.txt", ios::app);
        if (!paymentFile) {
            paymentFile.open("restaurant_payments.txt");
            if (!paymentFile) {
                cerr << "Error: Could not create payment records file!\n";
                return;
            }
        }
        paymentFile << customerName << "|" << restaurantName << "|" << fixed << setprecision(2) << amount << "\n";
        paymentFile.close();
    }
    Order(Customer& c, const string& restaurant) : GenericOrder<MenuItem>(c, restaurant) {}
    static void displayRestaurantTotals() {
        ifstream paymentFile("restaurant_payments.txt");
        if (!paymentFile) {
            cout << "\n=== NO PAYMENT RECORDS FOUND ===\n";
            cout << "No restaurant payment data available yet.\n";
            cout << "=================================\n";
            return;
        }
        if (paymentFile.peek() == ifstream::traits_type::eof()) {
            cout << "\n=== NO PAYMENT RECORDS FOUND ===\n";
            cout << "The payment file exists but is empty.\n";
            cout << "=================================\n";
            paymentFile.close();
            return;
        }
        map<string, double> totals;
        string line;
        int recordCount = 0;
        while (getline(paymentFile, line)) {
                recordCount++;
                size_t firstDelim = line.find('|');
                size_t secondDelim = line.find('|', firstDelim + 1);
                if (firstDelim == string::npos || secondDelim == string::npos) {
                    cout << "Warning: Skipping malformed record on line " << recordCount << "\n";
                    continue;
                }
                string restaurant = line.substr(firstDelim + 1, secondDelim - firstDelim - 1);
                string amountStr = line.substr(secondDelim + 1);
                try {
                    double amount = stod(amountStr);
                    totals[restaurant] += amount;
                } catch (...) {
                    cout << "Warning: Invalid amount format on line " << recordCount << "\n";
                }
        }
        paymentFile.close();
        if (totals.empty()) {
            cout << "\n=== NO VALID PAYMENT RECORDS ===\n";
            cout << "Found records but none could be processed.\n";
        } else {
            cout << "\n=== RESTAURANT PAYMENT TOTALS ===\n";
            for (const auto& [restaurant, total] : totals) {
                cout << restaurant << ": Rs." << fixed << setprecision(2) << total << "\n";
            }
        }
        cout << "=================================\n";
    }
    void completeOrder(Menu& menu) {
updateOrderStatus("Delivered");
menu.saveIfNeeded();
}
    void saveOrderToFile() const {
        ofstream orderFile("orders.txt", ios::app);
        if (!orderFile) throw FileException();
        orderFile << "Restaurant: " << restaurantName << endl;
        orderFile << "Order Time: " << orderTime;
        orderFile << "Customer: " << customer->getName() << endl;
        orderFile << "Status: " << orderStatus << endl;
        orderFile << "Delivery Time: " << deliveryTime << endl;
        orderFile << "Total Amount: Rs." << totalAmount << endl;
        orderFile << "Items:\n";
        for (const auto& itemPair : orderedItems) {
            orderFile << "- " << itemPair.first->getName() << " x" << itemPair.second << " (Rs." << itemPair.first->getPrice() << " each)\n";
        }
        orderFile << "========================================\n";
    }
    void updateOrderStatus(string newStatus) {
        orderStatus = newStatus;
        if (newStatus == "Delivered") {
            deliveryTime = getCurrentTime();
        }
    }
    void displayOrderSummary() {
        cout << "\n--- ORDER SUMMARY (" << restaurantName << ") ---\n";
        cout << "Order Time: " << orderTime;
        cout << "Status: " << orderStatus << "\n";
        cout << "Customer: " << customer->getName() << "\n";
        cout << left << setw(5) << "Qty" << setw(25) << "Item" << setw(15) << "Unit Price" << setw(15) << "Subtotal" << setw(15) << "Prep Time" << endl;
        cout << "------------------------------------------------------------\n";
        for (const auto& itemPair : orderedItems) {
            MenuItem* item = itemPair.first;
            int qty = itemPair.second;
            cout << left << setw(5) << qty << setw(25) << item->getName()
            << setw(15) << ("Rs." + to_string(item->getPrice()))
            << setw(15) << ("Rs." + to_string(item->getPrice() * qty))
            << setw(15) << (to_string(item->getPreparationTime()) + " mins") << endl;
        }
        cout << "------------------------------------------------------------\n";
        cout << "Total Preparation Time: " << totalPreparationTime << " minutes\n";
        cout << "Total Amount: Rs." << totalAmount << "\n";
    }
    void showEstimatedTime() {
        int distance;
        cout << "Enter delivery distance (km): ";
        cin >> distance;
        int deliveryTime = distance * 2;
        cout << "Estimated delivery time: " << (totalPreparationTime + deliveryTime) << " minutes (" << totalPreparationTime << " mins cooking + "
        << deliveryTime << " mins delivery)\n";
    }
};
void viewAllOrders() {
    ifstream orderFile("orders.txt");
    if (!orderFile) {
        cout << "No orders found!\n";
        return;
    }
    cout << "\n====== ALL ORDERS ======\n";
    string line;
    while (getline(orderFile, line)) {
        cout << line << endl;
    }
}
void manageRestaurants(Menu& menu) {
    while (true) {
        cout << "\n====== RESTAURANT MANAGEMENT ======\n";
        cout << "1. View current menu\n";
        cout << "2. Add new item\n";
        cout << "3. Update existing item\n";
        cout << "4. Toggle item availability\n";
        cout << "5. Manage categories\n";
        cout << "6. Save changes\n";
        cout << "7. Display Restaurant Totals\n";
        cout << "8. Return to Super Admin menu\n";
        cout << "Enter choice: ";
        int choice;
        cin >> choice;
        cin.ignore();
        try {
            switch (choice) {
                case 1: {
                    cout << "\n=== CURRENT MENU ===\n";
                    displayFormattedMenu(menu);
                    break;
                }
                case 2: {
                    cout << "\n=== ADD NEW MENU ITEM ===\n";
                    cout << "1. Regular Item\n2. Special Item\n3. Combo Meal\nChoice: ";
                    int itemType;
                    cin >> itemType;
                    cin.ignore();
                    string name, desc, category;
                    double price;
                    int prepTime, stock;

                    cout << "Item name: ";
                    getline(cin, name);
                    cout << "Description: ";
                    getline(cin, desc);
                    cout << "Price: Rs.";
                    cin >> price;
                    cout << "Preparation time (mins): ";
                    cin >> prepTime;
                    cout << "Initial stock: ";
                    cin >> stock;
                    cin.ignore();
                    menu.getCategoryManager().displayCategories();
                    cout << "Category number (0 to create new): ";
                    int catChoice;
                    cin >> catChoice;
                    cin.ignore();

                    if (catChoice == 0) {
                        cout << "New category name: ";
                        getline(cin, category);
                        menu.getCategoryManager().addCategory(category);
                    } else {
                        category = menu.getCategoryManager().getCategory(catChoice);
                    }
                    if (itemType == 1) {
                        menu.addItem(new MenuItem(name, desc, price, category, true, prepTime, stock));
                    }
                    else if (itemType == 2) {
                        string specialType;
                        cout << "Special type: ";
                        getline(cin, specialType);
                        menu.addItem(new SpecialMenuItem(name, desc, price, specialType, category, true, prepTime, stock));
                    }
                    else if (itemType == 3) {
                        vector<MenuItem*> comboItems;
                        cout << "Enter item names for combo (comma separated): ";
                        string comboList;
                        getline(cin, comboList);
                        stringstream ss(comboList);
                        string itemName;
                        while (getline(ss, itemName, ',')) {
                            MenuItem* item = menu.getItemByName(itemName);
                            if (item) comboItems.push_back(item);
                            else cout << "Item '" << itemName << "' not found!\n";
                        }
                        menu.addItem(new ComboMealItem(name, desc, price, comboItems, category, true, prepTime, stock));
                    }
                    cout << "Item added successfully!\n";
                    break;
                }
                case 3: {
                    cout << "\n=== UPDATE EXISTING ITEM ===\n";
                    menu.displayMenu();
                    cout << "Enter item number to update: ";
                    int itemNum;
                    cin >> itemNum;
                    cin.ignore();
                    if (itemNum < 1 || itemNum > menu.getItems().size()) {
                        throw InvalidMenuSelection();
                    }
                    MenuItem* item = menu.getItems()[itemNum-1];
                    if (!item->getParentMenu()) {
                        item->setParentMenu(&menu);
                    }
                    cout << "\nCurrent details:\n";
                    item->displayInfo();
                    cout << "\nEnter new details (leave blank to keep current):\n";
                    string input;
                    cout << "Name [" << item->getName() << "]: ";
                    getline(cin, input);
                    if (!input.empty()) item->setName(input);
                    cout << "Description [" << item->getDescription() << "]: ";
                    getline(cin, input);
                    if (!input.empty()) item->setDescription(input);
                    cout << "Price [" << item->getPrice() << "]: ";
                    getline(cin, input);
                    if (!input.empty()) {
                        try {
                            item->setPrice(stod(input));
                        } catch (...) {
                            cout << "Invalid price entered! Price not updated.\n";
                        }
                    }
                    cout << "Stock [" << item->getStock() << "]: ";
                    getline(cin, input);
                    if (!input.empty()) {
                        try {
                            item->setStock(stoi(input));
                        } catch (...) {
                            cout << "Invalid stock quantity entered! Stock not updated.\n";
                        }
                    }
                    cout << "Preparation Time [" << item->getPreparationTime() << "]: ";
                    getline(cin, input);
                    if (!input.empty()) {
                        try {
                            item->setPreparationTime(stoi(input));
                        } catch (...) {
                            cout << "Invalid time entered! Preparation time not updated.\n";
                        }
                    }
                    menu.getCategoryManager().displayCategories();
                    cout << "Category [" << item->getCategory() << "] (enter number or 0 to keep): ";
                    getline(cin, input);
                    if (!input.empty() && input != "0") {
                        try {

                            int catNum = stoi(input);
                            string newCat = menu.getCategoryManager().getCategory(catNum);
                            if (!newCat.empty()) {
                                item->setCategory(newCat);
                            } else {
                                cout << "Invalid category number! Category not updated.\n";
                            }
                        } catch (...) {
                            cout << "Invalid input! Category not updated.\n";
                        }
                    }
                    if (item->getType() == "Special") {
                        cout << "Special Type [" << item->getExtraInfo() << "]: ";
                        getline(cin, input);
                        if (!input.empty()) {
                            if (SpecialMenuItem* special = dynamic_cast<SpecialMenuItem*>(item))
{
                                special->setSpecialType(input);
                            }
                        }
                    }
                    else if (item->getType() == "Combo") {
                        cout << "Note: Combo contents cannot be modified through this menu.\n";
                    }
                    menu.markDirty();
                    menu.saveToFile("menu_" + menu.getRestaurantName() + ".txt");
                    cout << "Item updated successfully!\n";
                    break;
                }
                case 4: {
                    cout << "\n=== TOGGLE ITEM AVAILABILITY ===\n";

                    menu.displayMenu();
                    cout << "Enter item number to toggle: ";
                    int itemNum;
                    cin >> itemNum;
                    if (itemNum < 1 || itemNum > menu.getItems().size()) {
                        throw InvalidMenuSelection();
                    }

                    MenuItem* item = menu.getItems()[itemNum-1];
                    bool newStatus = !item->isAvailable();
                    cout << "Item '" << item->getName() << "' is now "
                         << (newStatus ? "AVAILABLE" : "UNAVAILABLE") << endl;
                    break;
                }
                case 5: {
                    cout << "\n=== MANAGE CATEGORIES ===\n";
                    cout << "1. Add category\n2. Remove category\nChoice: ";
                    int catChoice;
                    cin >> catChoice;
                    cin.ignore();

                    if (catChoice == 1) {
                        string newCat;
                        cout << "New category name: ";
                        getline(cin, newCat);
                        menu.getCategoryManager().addCategory(newCat);
                        cout << "Category added!\n";
                    }
                    else if (catChoice == 2) {
                        menu.getCategoryManager().displayCategories();
                        cout << "Category number to remove: ";
                        int catNum;
                        cin >> catNum;
                        cout << "Category removal would be implemented here.\n";
                    }
                    break;
                }
                case 6: {
                    string filename = "menu_" + menu.getRestaurantName() + ".txt";
                    menu.saveToFile(filename);
                    cout << "Changes saved to " << filename << endl;
                    break;
                }
                case 7:
                    Order::displayRestaurantTotals();
                    break;
                case 8:
                    return;
                default:
                    throw InvalidMenuSelection();
            }
        } catch (const exception& e) {
            cout << "Error: " << e.what() << endl;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }
}
void resetUserPassword(vector<Customer>& customers) {
    cout << "\nEnter username to reset: ";
    string username;
    cin >> username;
    cout << "Password reset feature would go here\n";
    bool found = false;
    for (auto& customer : customers) {
        if (customer.getUsername() == username) {
            string newPassword;
            cout << "Enter new password: ";
            cin >> newPassword;
            customer.setPassword(newPassword);
            cout << "Password reset successfully for user: " << username << endl;
            found = true;
            break;
        }
    }
    if (!found) {
        cout << "Error: Username '" << username << "' not found." << endl;
    }
}
void calculateDiscount(const MenuItem& item, string couponCode) {
    double discount = 0.0;
    double price = item.getPrice();
    if (couponCode == "DOMINOS20") {
        discount = price * 0.20;
    } else if (couponCode == "BB15") {
        discount = price * 0.15;
    } else if (couponCode == "KK10") {
        discount = price * 0.10;
    } else if (couponCode == "SE25") {
        discount = price * 0.25;
    } else if (couponCode == "MURUGAN10") {
        discount = price * 0.10;
    } else if (couponCode == "ANNAPOORNA15") {
        discount = price * 0.15;
    } else if (couponCode == "A2B20") {
        discount = price * 0.20;
    } else {
        discount = (price > 100) ? price * 0.10 : price * 0.05;
    }
    cout << "Discount applied: Rs." << discount << "\nFinal Price: Rs." << (price - discount) << "\n";
}
inline void recommendDish(const string& restaurantName) {
    string lowerName = restaurantName;
    transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
    cout << "\nRecommended Dish for " << restaurantName << ": ";
    if (lowerName.find("domino's") != string::npos) {
        cout << "Cheese Pizza!\n";
    } else if (lowerName.find("biryani bliss") != string::npos) {
        cout << "Chicken Biryani!\n";
    } else if (lowerName.find("spicy eats") != string::npos) {
        cout << "Chicken 65!\n";
    } else if (lowerName.find("kerala kitchen") != string::npos) {
        cout << "Veg meals!\n";
    } else if (lowerName.find("murugan") != string::npos) {
        cout << "Ghee Podi Idli with Sambar!\n";
    } else if (lowerName.find("annapoorna") != string::npos) {
        cout << "Ghee Pongal + Filter Coffee!\n";
    } else if (lowerName.find("a2b") != string::npos) {
        cout << "Sweet pongal\n";
    } else {
        cout << "Butter Paneer Masala (Chef's Special)!\n";
    }
}
void managerMenu(Menu& menu, Customer& manager) {
    while (true) {
        cout << "\n=> Please select an action as RESTAURANT MANAGER:\n";
        cout << "[1] Create/update menu\n";
        cout << "[2] Update prices\n";
        cout << "[3] Update stock\n";
        cout << "[4] Update preparation time\n";
        cout << "[5] View current menu\n";
        cout << "[6] View stats\n";
        cout << "[7] View Manager Help info\n";
        cout << "[8] Exit manager menu\n";
        cout << "Enter choice: ";
        int choice;
        cin >> choice;
        try {
            switch(choice) {
                case 1: {
                    cout << "\n===== MENU MANAGEMENT OPTIONS =====\n";
                    cout << "[1] Simple Add Items (quick entry)\n";
                    cout << "[2] Advanced Menu Management (categories/special items)\n";
                    cout << "Enter choice: ";
                    int menuTypeChoice;
                    cin >> menuTypeChoice;
                    if (menuTypeChoice == 1) {
                        cout << "\n*********************** CREATE/UPDATE MENU PAGE ***********************\n";
                        cout << "/// You have selected the option to: Update/Create Menu\n\n";
                        int itemCount = menu.getItems().size() + 1;
                        char continueChoice = 'Y';
                        while (toupper(continueChoice) == 'Y') {
                            string name;
                            double price;
                            int prepTime, stock;
                            cout << "=> Enter name of item #" << itemCount << ": ";
                            cin.ignore();
                            getline(cin, name);
                            cout << "=> Enter price of item #" << itemCount << ": $";
                            cin >> price;
                            cout << "=> Enter preparation time of item #" << itemCount << " (in minutes): ";
                            cin >> prepTime;
                            cout << "=> Enter stock quantity of item #" << itemCount << ": ";
                            cin >> stock;
                            menu.addItem(new MenuItem(name, "", price, "Main Course", true, prepTime, stock));
                            cout << "=> Do you wish to continue? [Y/N] ";
                            cin >> continueChoice;
                            while (toupper(continueChoice) != 'Y' && toupper(continueChoice) != 'N'){
                                cout << "/// Sorry, that is not a valid selection. Please try again!\n";
                                cout << "=> Do you wish to continue? [Y/N] ";
                                cin >> continueChoice;
                            }
                            itemCount++;
                        }
                    }
                    else if (menuTypeChoice == 2) {
                        cout << "\n===== ADVANCED MENU MANAGEMENT =====" << endl;
                        cout << "[1] Add Category\n";
                        cout << "[2] Add Regular Item\n";
                        cout << "[3] Add Special Item\n";
                        cout << "[4] Add Combo Meal\n";
                        cout << "[5] Back to Manager Menu\n";
                        cout << "Enter choice: ";

                        int menuChoice;
                        cin >> menuChoice;
                        cin.ignore();
                        if (menuChoice == 1) {
                            string newCategory;
                            cout << "Enter new category name: ";
                            getline(cin, newCategory);
                            menu.getCategoryManager().addCategory(newCategory);
                        }
                        else if (menuChoice >= 2 && menuChoice <= 4) {

                            string name, desc, category;
                            double price;
                            int prepTime, stock;

                            cout << "Enter item name: ";
                            getline(cin, name);
                            cout << "Enter description: ";
                            getline(cin, desc);
                            cout << "Enter price: Rs.";
                            cin >> price;
                            cout << "Enter preparation time (mins): ";
                            cin >> prepTime;
                            cout << "Enter initial stock: ";
                            cin >> stock;
                            cin.ignore();

                            menu.getCategoryManager().displayCategories();
                            cout << "Enter category number: ";
                            int catChoice;
                            cin >> catChoice;
                            cin.ignore();
                            category = menu.getCategoryManager().getCategory(catChoice);

                            if (menuChoice == 2) {
                                menu.addItem(new MenuItem(name, desc, price, category, true, prepTime, stock));
                            }
                            else if (menuChoice == 3) {
                                string specialType;
                                cout << "Enter special type: ";
                                getline(cin, specialType);

                                menu.addItem(new SpecialMenuItem(name, desc, price, specialType, category, true, prepTime, stock));
                            }
                            else if (menuChoice == 4) {
                                vector<MenuItem*> comboItems;
                                cout << "Enter items to include in combo (separate by commas): ";
                                string comboList;
                                getline(cin, comboList);

                                stringstream ss(comboList);
                                string itemName;
                                while (getline(ss, itemName, ',')) {
                                    MenuItem* item = menu.getItemByName(itemName);
                                    if (item) comboItems.push_back(item);
                                }

                                menu.addItem(new ComboMealItem(name, desc, price, comboItems, category, true, prepTime, stock));
                            }
                            cout << "Item added successfully!\n";
                        }
                    }
                    cout << "\n/// Displaying updated menu...\n";
                    cout << "/// There are currently " << menu.getItems().size() << " item(s) on the menu.\n";
                    displayFormattedMenu(menu);
                    string menuFile = "menu_" + manager.getRestaurantName() + ".txt";
                    menu.saveToFile(menuFile);
                    break;
                }
                case 2:
                    displayFormattedMenu(menu);
                    menu.updateItemPrice();
                    menu.saveToFile("menu_" + manager.getRestaurantName() + ".txt");
                    break;
                case 3:
                    displayFormattedMenu(menu);
                    menu.updateItemStock();
                    menu.saveToFile("menu_" + manager.getRestaurantName() + ".txt");
                    break;
                case 4:
                    displayFormattedMenu(menu);
                    menu.updatePreparationTime();
                    menu.saveToFile("menu_" + manager.getRestaurantName() + ".txt");
                    break;
                case 5:
                    displayFormattedMenu(menu);
                    break;
                case 6:
                    cout << "\n**************************** VIEW STATS ****************************\n";
                    cout << "/// Stats not available.\n";
                    cout << "/// Reason: No orders have been made yet or not implemented.\n";
                    break;
                case 7:
                    displayManagerHelpInfo();
                    break;
                case 8:
                    return;
                default:
                    throw InvalidMenuSelection();
                }
            } catch (const exception& e) {
                cout << "Error: " << e.what() << endl;
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
        }
    }
void displayFormattedMenu(const Menu& menu) {
    const vector<MenuItem*>& items = menu.getItems();
    cout <<"\n====================================================================";
    cout << "\n--- MENU for " << menu.getRestaurantName() << " ---";
    cout <<"\n====================================================================\n";
    cout << "\n=== REGULAR ITEMS ===\n";
    cout << left << setw(4) << "NO." << setw(25) << "ITEM NAME" << setw(20) << "CATEGORY" << setw(35) << "DESCRIPTION" << setw(15) << "PRICE" << setw(20) << "PREP TIME" << "STOCK" << endl;
    cout << string(130, '-') << endl;
    int regularCount = 1;
    for (const auto& item : items) {
        if (item->getType() == "Regular") {
            string desc = item->getDescription();
            if (desc.length() > 30) desc = desc.substr(0, 27) + "...";
            cout << left << setw(4) << regularCount++;
            cout << setw(25) << item->getName();
            cout << setw(20) << item->getCategory();
            cout << setw(35) << desc;
            cout << "Rs." << fixed << setprecision(2) << setw(12) << item->getPrice();
            cout << setw(20) << (to_string(item->getPreparationTime()) + " mins");
            cout << item->getStock() << endl;
        }
        cout << "\n=== SPECIAL ITEMS ===\n";
        cout << left << setw(4) << "NO." << setw(25) << "ITEM NAME" << setw(20) << "CATEGORY" << setw(35) << "DESCRIPTION" << setw(15) << "PRICE" << setw(20) << "PREP TIME" << "STOCK" << endl;
        cout << string(130, '-') << endl;
        int specialCount = 1;
        for (const auto& item : items) {
            if (item->getType() == "Special") {
                string desc = item->getDescription();
                if (desc.length() > 30) desc = desc.substr(0, 27) + "...";
                cout << left << setw(4) << specialCount++;
                cout << setw(25) << item->getName();
                cout << setw(20) << item->getCategory();
                cout << setw(35) << desc;
                cout << "Rs." << fixed << setprecision(2) << setw(12) << item->getPrice();
                cout << setw(20) << (to_string(item->getPreparationTime()) + " mins");
                cout << item->getStock() << endl;
            }
        }
        cout << "\n=== COMBO MEALS ===\n";
        cout << left << setw(4) << "NO." << setw(25) << "COMBO NAME" << setw(20) << "CATEGORY" << setw(35) << "INCLUDED ITEMS" << setw(15) << "PRICE" << setw(20) << "PREP TIME" << "STOCK" << endl;
        cout << string(130, '-') << endl;
        int comboCount = 1;
        for (const auto& item : items) {
            if (item->getType() == "Combo") {
                string comboItems = item->getExtraInfo();
                if (comboItems.empty()) comboItems = "No items listed";
                else if (comboItems.length() > 30) comboItems = comboItems.substr(0, 27) + "...";
                cout << left << setw(4) << comboCount++;
                cout << setw(25) << item->getName();
                cout << setw(20) << item->getCategory();
                cout << setw(35) << comboItems;
                cout << "Rs." << fixed << setprecision(2) << setw(12) << item->getPrice();
                cout << setw(20) << (to_string(item->getPreparationTime()) + " mins");
                cout << item->getStock() << endl;
            }
        }
        cout << "====================================================================\n";
    }
}

void displayCustomerMenu(const Menu& menu) {
    const vector<MenuItem*>& items = menu.getItems();
    cout << "\n--- MENU for " << menu.getRestaurantName() << " ---";
    cout <<"\n====================================================================\n";
    cout << left << setw(4) << "NO." << setw(25) << "ITEM NAME" << setw(15) << "CATEGORY" << setw(15) << "PRICE" << setw(20) << "PREP TIME" << "STOCK" << endl;
    cout << string(90, '-') << endl;
    int itemNumber = 1;
    for (const auto& item : items) {
        if (item->isAvailable()) {
            cout << left << setw(4) << itemNumber++;
            cout << setw(25) << item->getName();
            cout << setw(15) << item->getCategory();
            cout << "Rs." << fixed << setprecision(2) << setw(12) << item->getPrice();
            cout << setw(20) << (to_string(item->getPreparationTime()) + " mins");
            cout << item->getStock() << endl;
        }
    }
}
void displayManagerHelpInfo() {
cout << "\n********************** MANAGER HELP INFO PAGE ***********************\n";
cout << "/// You have selected the option to: View Manager Help Info\n\n";
cout << "Welcome to the Restaurant Management System!\n";
cout << "This system enables Restaurant Managers to:\n";
cout << "- Create and update menus\n";
cout << "- Modify prices and stock\n";
cout << "- View restaurant statistics\n\n";
cout << "MAIN OPTIONS:\n";
cout << "1. Create/Update Menu - Add new items or modify existing ones\n";
cout << "2. Update Prices - Change pricing for menu items\n";
cout << "3. Update Stock - Modify available quantities\n";
cout << "4. Update Prep Time - Adjust preparation times\n";
cout << "5. View Menu - See current offerings\n";
cout << "6. View Stats - Check sales and popularity data\n";
cout << "7. Help - Display this information\n";
cout << "8. Exit - Return to main menu\n";
cout <<
"=============================================================\n";
}
void customerMenu(Menu& menu, Customer& customer) {
    customer.setDeliveryDetails();
    Order order(customer, customer.getRestaurantName());
    cout << "\n========================================";
    cout << "\nPERSONALIZED RECOMMENDATION";
    cout << "\n========================================\n";
    recommendDish(customer.getRestaurantName());
    cout << "========================================\n\n";

    while (true) {
        if (!order.getOrderedItems().empty()) {
            cout << "\n=== YOUR CURRENT ORDER ===" << endl;
            order.displayOrderSummary();
        }
        cout << "\n====================================================================";
        cout << "\n--- ORDER FROM " << menu.getRestaurantName() << " ---";
        cout << "\n====================================================================\n";

        vector<MenuItem*> availableItems;
        int itemNumber = 1;
        map<int, MenuItem*> itemMap;
        cout << "\n=== REGULAR ITEMS ===\n";
        for (const auto& item : menu.getItems()) {
            if (item->isAvailable() && item->getType() == "Regular") {
                cout << left << setw(4) << itemNumber << item->getName()
                     << " (Rs." << fixed << setprecision(2) << item->getPrice() << ")\n";
                itemMap[itemNumber] = item;
                availableItems.push_back(item);
                itemNumber++;
            }
        }
        cout << "\n=== SPECIAL ITEMS ===\n";
        for (const auto& item : menu.getItems()) {
            if (item->isAvailable() && item->getType() == "Special") {
                cout << left << setw(4) << itemNumber << item->getName()
                     << " (Rs." << fixed << setprecision(2) << item->getPrice() << ")\n";
                itemMap[itemNumber] = item;
                availableItems.push_back(item);
                itemNumber++;
            }
        }
        cout << "\n=== COMBO MEALS ===\n";
        for (const auto& item : menu.getItems()) {
            if (item->isAvailable() && item->getType() == "Combo") {
                cout << left << setw(4) << itemNumber << item->getName()
                     << " (Rs." << fixed << setprecision(2) << item->getPrice() << ")\n";
                itemMap[itemNumber] = item;
                availableItems.push_back(item);
                itemNumber++;
            }
        }
        cout << "\nOptions:" << endl;
        cout << "[1] Add item to order" << endl;
        cout << "[2] Remove item from order" << endl;
        cout << "[0] Finish & Place Order" << endl;
        cout << "Enter your choice: ";

        int choice;
        cin >> choice;

        if (choice == 0) {
            break;
        }
        switch (choice) {
            case 1: {
                cout << "Enter item number to add (1-" << availableItems.size() << "): ";
                int itemNum;
                cin >> itemNum;

                if (itemNum < 1 || itemNum > availableItems.size()) {
                    cout << "Invalid item number!" << endl;
                    break;
                }
                cout << "Enter quantity: ";
                int quantity;
                cin >> quantity;

                cout << "Enter coupon code (or - to skip): ";
                string coupon;
                cin >> coupon;

                try {
                    order.addItem(itemMap[itemNum], quantity, coupon);
                    cout << "Item added successfully!" << endl;
                } catch (const InvalidMenuSelection& e) {
                    cout << "Error: " << e.what() << endl;
                }
                break;
            }
            case 2: {
                if (order.getOrderedItems().empty()) {
                    cout << "Your order is empty!" << endl;
                    break;
                }
                cout << "Enter item number to remove (1-" << order.getOrderedItems().size() << "): ";
                int removeIndex;
                cin >> removeIndex;
                if (removeIndex < 1 || removeIndex > order.getOrderedItems().size()) {
                    cout << "Invalid item number!" << endl;
                } else {
                    order.removeItem(removeIndex - 1);
                    cout << "Item removed successfully!" << endl;
                }
                break;
            }
            default:
                cout << "Invalid choice! Try again." << endl;
        }
    }
    if (!order.getOrderedItems().empty()) {
        cout << "\n=== FINAL ORDER SUMMARY ===" << endl;
        order.displayOrderSummary();
        order.showEstimatedTime();

        cout << "\nConfirm order? (Y/N): ";
        char confirm;
        cin >> confirm;

        if (toupper(confirm) == 'Y') {
            order.updateOrderStatus("Out for Delivery");
            order.updateOrderStatus("Delivered");
            Order::savePaymentRecord(customer.getName(), customer.getRestaurantName(), order.calculateTotal());
            order.saveOrderToFile();
            order.completeOrder(menu);

            cout << "\nOrder placed successfully! Thank you." << endl;
            cout << "Your order has been delivered. Please rate the items:\n";
            for (const auto& itemPair : order.getOrderedItems()) {
                MenuItem* item = itemPair.first;
                int ratingScore;
                cout << "Please rate the item '" << item->getName() << "' (1-5): ";
                cin >> ratingScore;

                if (ratingScore < 1 || ratingScore > 5) {
                    cout << "Invalid rating! Please provide a rating between 1 and 5." << endl;
                } else {
                    item->rateItem(ratingScore);
                    cout << "Thank you for rating " << item->getName() << " with a score of "
                         << ratingScore << "!" << endl;
                }
            }
        } else {
            cout << "Order cancelled." << endl;
        }
    } else {
        cout << "No items in order. Goodbye!" << endl;
    }
}
int main() {
    cout <<"===================================================================\n";
    cout << "====================== Welcome to Food Fiesta======================\n";
    cout <<"===================================================================\n";
    char start;
    cout << "\n=> Would you like to start using this program? [Y/N] ";
    cin >> start;
    if (toupper(start) != 'Y') return 0;
    vector<Customer> users;
    map<string, Menu> restaurantMenus;
    while (true) {
        cout << "\n=> Please select your identity:\n";
        cout << "[M] Restaurant Manager\n";
        cout << "[C] Customer\n";
        cout << "[A] System Administrator\n";
        cout << "[Q] Quit\n";
        cout << "Enter choice: ";
        char choice;
        cin >> choice;
        choice = toupper(choice);
        if (choice == 'Q') break;
        if (choice == 'M' || choice == 'C' || choice == 'A') {
                Customer user;
        cout << "\n[1] Login\n[2] Sign up\nEnter choice: ";
        int authChoice;
        cin >> authChoice;
        if (authChoice == 1) {
            if (!user.login()) continue;
        } else if (authChoice == 2) {
            user.signup();
            users.push_back(user);
            if (!user.login()) continue;
        } else {
            cout << "Invalid choice!\n";
            continue;
        }
        if (user.getRole() != "superadmin") {
            Menu& menu = restaurantMenus[user.getRestaurantName()];
            menu.setRestaurantName(user.getRestaurantName());
            try {
                menu.loadFromFile("menu_" + user.getRestaurantName() + ".txt");
            } catch (const FileException& e) {
                cout << "Creating new menu for " << user.getRestaurantName() << endl;
            }
        }
        if (user.getRole() == "manager") {
            Menu& menu = restaurantMenus[user.getRestaurantName()];
            managerMenu(menu, user);
        } else if (user.getRole() == "superadmin") {
            while (true) {
                cout << "\n====== SUPER ADMIN PANEL ======\n";
                cout << "1. View all orders\n";
                cout << "2. Manage restaurants\n";
                cout << "3. Reset user password\n";
                cout << "4. Exit to main menu\n";
                cout << "Enter choice: ";
                int superChoice;
                    cin >> superChoice;
                    switch (superChoice) {
                        case 1: viewAllOrders(); break;
                        case 2: {
                            string restaurantName;
                            cout << "Enter restaurant name to manage (exactly as saved): ";
                            cin.ignore();
                            getline(cin, restaurantName);

                            Menu& menu = restaurantMenus[restaurantName];
                            menu.setRestaurantName(restaurantName);
                            string filename = "menu_" + restaurantName + ".txt";
                            try {
                               cout << "Loading menu from: " << filename << endl;
                               menu.loadFromFile(filename);
                               cout << "Loaded categories for " << restaurantName << ":\n";
                               menu.getCategoryManager().displayCategories();
                            } catch (const FileException& e) {
                               cout << "Creating new menu for " << restaurantName << endl;
                            }
                            manageRestaurants(menu);
                            break;
                        }
                        case 3:
                            resetUserPassword(users);
                            break;
                        case 4:
                            break;

                        default:
                            cout << "Invalid choice!\n";
                    }
                    if (superChoice == 4) break;
                }
            }
            else {
                Menu& menu = restaurantMenus[user.getRestaurantName()];
                customerMenu(menu, user);
            }
        } else {
            cout << "Invalid selection!\n";
        }
    }
    cout << "\nThank you for using Food Fiesta!\n";
    return 0;
}
