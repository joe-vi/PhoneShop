/*
 * PHONE SHOP BILLING SYSTEM
 * =========================
 * A console-based billing and inventory management system
 * for a smartphone shop.
 *
 * Modernized from legacy Turbo C++ to standard C++11.
 * Fixes: buffer overflows, constructor errors, off-by-one bugs,
 *        duplicate conditions, poor variable names, unsafe I/O,
 *        recursive main() calls, and DOS-only APIs.
 */

#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <iomanip>
#include <ctime>
#include <cctype>
#include <climits>
#include <limits>

#ifdef _WIN32
    #include <conio.h>
    #include <windows.h>
    void clearScreen() { system("cls"); }
    void sleepMs(int ms) { Sleep(ms); }
#else
    #include <termios.h>
    #include <unistd.h>
    #include <strings.h>
    #define strcmpi strcasecmp
    void clearScreen() { system("clear"); }
    void sleepMs(int ms) { usleep(ms * 1000); }
    char getch() {
        struct termios oldSettings, newSettings;
        char ch;
        tcgetattr(STDIN_FILENO, &oldSettings);
        newSettings = oldSettings;
        newSettings.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newSettings);
        ch = getchar();
        tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);
        return ch;
    }
#endif

using namespace std;

// ============================================================
// Constants
// ============================================================
const int MAX_STOCK_ITEMS     = 100;
const int MAX_CART_ITEMS      = 10;
const int MAX_BRAND_LEN       = 15;
const int MAX_MODEL_LEN       = 25;
const int MAX_NAME_LEN        = 25;
const int MAX_ADDRESS_LEN     = 80;
const int MAX_PHONE_LEN       = 12;
const int PASSWORD_LEN        = 8;
const int INITIAL_BILL_NUMBER = 101;
const int INITIAL_CUSTOMER_ID = 101;
const int MAX_LOGIN_ATTEMPTS  = 3;
const int MAX_STOCK_RETRIES   = 3;

// Data file names
const char BILL_FILE[]     = "BILL.dat";
const char ITEMS_FILE[]    = "ITEMS.dat";
const char CUSTOMER_FILE[] = "CUSTOMER.dat";
const char PASSWORD_FILE[] = "PASSWORD.dat";
const char TEMP1_FILE[]    = "TEMP1.dat";
const char TEMP2_FILE[]    = "TEMP2.dat";
const char TEMP_FILE[]     = "TEMP.dat";

// Tracks whether startup sequence has been shown
static bool isInitialized = false;

// ============================================================
// Utility: safe string input — replaces unsafe gets()
// ============================================================
void safeInput(char* buffer, int maxLen) {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.getline(buffer, maxLen);
}

// ============================================================
// Utility: wait for any keypress
// ============================================================
void waitForKey() {
    getch();
}

// ============================================================
// Utility: prompt user for Y/N, return 'Y' or 'N'
// ============================================================
char promptYesNo(const char* prompt) {
    char answer;
    do {
        cout << prompt;
        cin >> answer;
        answer = toupper((unsigned char)answer);
    } while (answer != 'Y' && answer != 'N');
    return answer;
}

// ============================================================
// Utility: read a masked (starred) password from console
// ============================================================
void readMaskedPassword(char* buffer, int maxLen) {
    int  idx = 0;
    char ch;
    while (idx < maxLen) {
        ch = getch();
        int ascii = (int)(unsigned char)ch;
        if ((ascii == 8 || ascii == 127) && idx > 0) {  // backspace
            cout << "\b \b";
            idx--;
        } else if (ascii == 13 || ascii == 10) {         // enter
            break;
        } else if (ascii >= 32 && ascii < 127) {         // printable char
            buffer[idx] = ch;
            cout << "*";
            idx++;
        }
    }
    buffer[idx] = '\0';
}

// ============================================================
// CLASS: BillRecord — stores one billing transaction header
// ============================================================
class BillRecord {
    double billNumber;
    double customerId;
    double netAmount;
    int    billDay;
    int    billMonth;
    int    itemCount;
    float  billYear;

public:
    BillRecord();

    void incrementItemCount()           { itemCount++; }
    void decrementItemCount()           { itemCount--; }
    void resetItemCount()               { itemCount = 0; }
    void setBillNumber(double num)      { billNumber = num; }
    void setCustomerId(double id)       { customerId = id; }
    void setNetAmount(long double amt)  { netAmount = (double)amt; }

    void insertDate();
    void display();

    int         getDay()        const { return billDay; }
    int         getMonth()      const { return billMonth; }
    float       getYear()       const { return billYear; }
    double      getBillNumber() const { return billNumber; }
    int         getItemCount()  const { return itemCount; }
    double      getCustomerId() const { return customerId; }
    long double getNetAmount()  const { return netAmount; }
};

BillRecord::BillRecord() {
    billDay    = 0;
    billMonth  = 0;
    billYear   = 0;
    itemCount  = 0;
    netAmount  = 0;
    billNumber = INITIAL_BILL_NUMBER;
    customerId = INITIAL_CUSTOMER_ID;
}

void BillRecord::insertDate() {
    cout << "\n DATE (DD):   "; cin >> billDay;
    cout << "\n MONTH (MM):  "; cin >> billMonth;
    cout << "\n YEAR (YYYY): "; cin >> billYear;
}

void BillRecord::display() {
    cout << "\n\n DATE: "            << billDay << "/" << billMonth << "/" << billYear;
    cout << "\n\n BILL No: "         << billNumber;
    cout << "\n\n CUSTOMER ID: "     << customerId;
    cout << "\n\n NO OF PRODUCTS: "  << itemCount;
}

// ============================================================
// CLASS: Customer — stores customer contact information
// ============================================================
class Customer {
    double customerId;
    char   customerName[MAX_NAME_LEN];
    char   address[MAX_ADDRESS_LEN];
    char   phoneNumber[MAX_PHONE_LEN];

public:
    Customer();

    void setId(double id) { customerId = id; }
    void input();
    void inputModify();
    void display();

    double getId() const { return customerId; }
};

Customer::Customer() {
    customerId = INITIAL_CUSTOMER_ID;
    strcpy(customerName, "");
    strcpy(address, "");
    strcpy(phoneNumber, "");
}

void Customer::input() {
    cout << "\n ENTER DETAILS OF CUSTOMER:";
    cout << "\n\n NAME:     ";
    safeInput(customerName, MAX_NAME_LEN);
    cout << " ADDRESS:  ";
    safeInput(address, MAX_ADDRESS_LEN);
    cout << " PHONE No: ";
    safeInput(phoneNumber, MAX_PHONE_LEN);
}

void Customer::inputModify() {
    cout << "\n\n CURRENT DETAILS:";
    cout << "\n\n NAME: " << customerName;
    if (promptYesNo("\n CHANGE NAME (Y/N)? ") == 'Y') {
        cout << "\n ENTER NEW NAME: ";
        safeInput(customerName, MAX_NAME_LEN);
    }
    cout << "\n ADDRESS: " << address;
    if (promptYesNo("\n CHANGE ADDRESS (Y/N)? ") == 'Y') {
        cout << "\n ENTER NEW ADDRESS: ";
        safeInput(address, MAX_ADDRESS_LEN);
    }
    cout << "\n PHONE No: " << phoneNumber;
    if (promptYesNo("\n CHANGE PHONE No (Y/N)? ") == 'Y') {
        cout << "\n ENTER NEW PHONE No: ";
        safeInput(phoneNumber, MAX_PHONE_LEN);
    }
}

void Customer::display() {
    cout << "\n\n CUSTOMER DETAILS:";
    cout << "\n\n CUSTOMER ID: " << customerId;
    cout << "\n\n NAME:        " << customerName;
    cout << "\n ADDRESS:     " << address;
    cout << "\n PHONE No:    " << phoneNumber;
}

// ============================================================
// CLASS: Item — stores product/inventory information
// ============================================================
class Item {
    char        brandName[MAX_BRAND_LEN];
    char        modelName[MAX_MODEL_LEN];
    int         quantity;
    long double unitPrice;

public:
    Item();

    void input();
    void display();
    void adjustQuantity(int delta) { quantity += delta; }
    void setQuantity(int qty)      { quantity = qty; }

    char*       getBrand()    { return brandName; }
    char*       getModel()    { return modelName; }
    int         getQuantity() const { return quantity; }
    long double getPrice()    const { return unitPrice; }
};

Item::Item() {
    strcpy(brandName, "");
    strcpy(modelName, "");
    quantity  = 0;
    unitPrice = 0;
}

void Item::input() {
    cout << "\n\n ENTER DETAILS OF ITEM:";
    cout << "\n\n BRAND:    ";
    safeInput(brandName, MAX_BRAND_LEN);
    cout << "\n MODEL:    ";
    safeInput(modelName, MAX_MODEL_LEN);
    cout << "\n PRICE:    "; cin >> unitPrice;
    cout << "\n QUANTITY: "; cin >> quantity;
}

void Item::display() {
    cout << "\n\n BRAND:    " << brandName;
    cout << "\n\n MODEL:    " << modelName;
    cout << "\n\n PRICE:    " << unitPrice;
    cout << "\n\n QUANTITY: " << quantity << "\n";
}

// ============================================================
// CLASS: PasswordRecord — stores the access password
// ============================================================
class PasswordRecord {
    char password[PASSWORD_LEN + 1];

public:
    PasswordRecord() { strcpy(password, ""); }

    void  nullTerminate()         { password[PASSWORD_LEN] = '\0'; }
    char* getPassword()           { return password; }
    void  setPassword(char* pwd)  {
        strncpy(password, pwd, PASSWORD_LEN);
        password[PASSWORD_LEN] = '\0';
    }
};

// ============================================================
// Utility: print bill table divider line
// ============================================================
void printTableDivider() {
    cout << "\n --------------------------------------------------------------------------";
}

// ============================================================
// Utility: print bill table header
// ============================================================
void printTableHeader() {
    printTableDivider();
    cout << "\n Sl No. | BRAND          | MODEL          | PRICE     | QUANTITY  | TOTAL";
    cout << "\n ====== | =====          | =====          | =====     | ========  | =====";
}

// ============================================================
// Utility: count decimal digits in a value (for column padding)
// ============================================================
int countDigits(long double value) {
    int digits = 1;
    long double base = 1;
    while (value / base > 10) {
        digits++;
        base *= 10;
    }
    return digits;
}

// ============================================================
// Utility: print one row of the bill table
// ============================================================
void printItemRow(int rowIndex, Item& item, long double& runningTotal) {
    cout << "\n        |                |                |           |           |      ";
    cout << "\n " << rowIndex + 1 << ".";
    cout << (rowIndex >= 9 ? setw(6) : setw(7)) << "| ";

    // Brand column (up to 14 chars, padded to 16)
    char brandBuf[MAX_BRAND_LEN];
    strncpy(brandBuf, item.getBrand(), MAX_BRAND_LEN - 1);
    brandBuf[MAX_BRAND_LEN - 1] = '\0';
    int brandPad = 17 - (int)strlen(brandBuf);
    cout << brandBuf;
    cout << setw(brandPad > 1 ? brandPad : 1) << "| ";

    // Model column (up to 14 chars, truncated if longer)
    char modelBuf[MAX_MODEL_LEN];
    strncpy(modelBuf, item.getModel(), MAX_MODEL_LEN - 1);
    modelBuf[MAX_MODEL_LEN - 1] = '\0';
    int modelLen = (int)strlen(modelBuf);
    if (modelLen <= 14) {
        cout << modelBuf;
        cout << setw(15 - modelLen + 2) << "    | ";
    } else {
        char truncated[16];
        strncpy(truncated, modelBuf, 14);
        truncated[14] = '\0';
        cout << truncated << "| ";
    }

    // Price column
    long double price      = item.getPrice();
    int         priceWidth = countDigits(price);
    cout << price;
    cout << setw(12 - priceWidth) << "| ";

    // Quantity column
    int qty      = item.getQuantity();
    int qtyWidth = countDigits((long double)qty);
    cout << qty;
    cout << setw(12 - qtyWidth) << "| ";

    // Line total
    long double lineTotal = price * qty;
    cout << lineTotal;
    runningTotal += lineTotal;
}

// ============================================================
// Utility: let user pick a brand then model from inventory.
// Populates uniqueBrands and uniqueBrandCount.
// Returns index into inventory[], or -1 on bad selection.
// ============================================================
int selectItemFromInventory(Item inventory[], int inventoryCount,
                            Item uniqueBrands[], int& uniqueBrandCount) {
    uniqueBrandCount = 0;

    // Build unique-brand list
    for (int i = 0; i < inventoryCount; i++) {
        bool isDuplicate = false;
        for (int j = 0; j < i; j++) {
            if (strcmpi(inventory[j].getBrand(), inventory[i].getBrand()) == 0) {
                isDuplicate = true;
                break;
            }
        }
        if (!isDuplicate && uniqueBrandCount < MAX_CART_ITEMS) {
            uniqueBrands[uniqueBrandCount] = inventory[i];
            uniqueBrandCount++;
            cout << "\n\n " << uniqueBrandCount << ". " << inventory[i].getBrand();
        }
    }

    cout << "\n\n ENTER THE BRAND NUMBER: ";
    int brandChoice;
    cin >> brandChoice;
    if (brandChoice < 1 || brandChoice > uniqueBrandCount) {
        cout << "\n\n INVALID BRAND SELECTION.";
        return -1;
    }

    // Build model list for chosen brand
    char selectedBrand[MAX_BRAND_LEN];
    strncpy(selectedBrand, uniqueBrands[brandChoice - 1].getBrand(), MAX_BRAND_LEN - 1);
    selectedBrand[MAX_BRAND_LEN - 1] = '\0';

    Item modelsForBrand[MAX_CART_ITEMS];
    int  modelCount = 0;

    clearScreen();
    for (int i = 0; i < inventoryCount && modelCount < MAX_CART_ITEMS; i++) {
        if (strcmpi(selectedBrand, inventory[i].getBrand()) == 0) {
            modelsForBrand[modelCount] = inventory[i];
            modelCount++;
            cout << "\n\n " << modelCount << ". " << inventory[i].getModel();
        }
    }

    cout << "\n\n ENTER MODEL NUMBER: ";
    int modelChoice;
    cin >> modelChoice;
    if (modelChoice < 1 || modelChoice > modelCount) {
        cout << "\n\n INVALID MODEL SELECTION.";
        return -1;
    }

    // Find the matching index in the original inventory array
    for (int i = 0; i < inventoryCount; i++) {
        if (strcmpi(inventory[i].getBrand(), modelsForBrand[modelChoice - 1].getBrand()) == 0 &&
            strcmpi(inventory[i].getModel(),  modelsForBrand[modelChoice - 1].getModel())  == 0 &&
            inventory[i].getPrice() == modelsForBrand[modelChoice - 1].getPrice()) {
            return i;
        }
    }
    return -1;
}

// ============================================================
// FUNCTION: billing — handle a complete sales transaction
// ============================================================
void billing() {
    clearScreen();

    int         inventoryCount  = 0;
    int         cartSize        = 0;
    int         customerFound   = 0;
    bool        hasExistingBill = false;
    long double totalAmount     = 0;
    double      customerId      = 0;

    BillRecord currentBill, tempBill;
    Item       inventory[MAX_STOCK_ITEMS];
    Item       cartItems[MAX_CART_ITEMS];
    Item       tempItem;
    Customer   currentCustomer;

    fstream billFile, itemsFile, customerFile;
    billFile.open(BILL_FILE, ios::in | ios::out);
    itemsFile.open(ITEMS_FILE, ios::in | ios::out);
    customerFile.open(CUSTOMER_FILE, ios::in | ios::app);

    if (!billFile || !itemsFile || !customerFile) {
        cout << "\n\n ERROR: Unable to open required data files.";
        cout << "\n\n Press any key to return...";
        waitForKey();
        if (billFile.is_open())     billFile.close();
        if (itemsFile.is_open())    itemsFile.close();
        if (customerFile.is_open()) customerFile.close();
        return;
    }

    // Scan existing bills to find the latest bill number and customer ID
    while (billFile.read((char*)&tempBill, sizeof(BillRecord))) {
        if (tempBill.getCustomerId() >= customerId) {
            customerId = tempBill.getCustomerId();
        }
        int itemsToSkip = tempBill.getItemCount();
        if (itemsToSkip > 0) {
            billFile.seekg(billFile.tellg() + streamoff(itemsToSkip * sizeof(Item)));
        }
        hasExistingBill = true;
    }

    if (hasExistingBill) {
        currentBill.setBillNumber(tempBill.getBillNumber() + 1);
        customerId++;
        currentBill.setCustomerId(customerId);
        currentCustomer.setId(customerId);
    }
    currentBill.resetItemCount();

    clearScreen();

    // Load inventory
    while (inventoryCount < MAX_STOCK_ITEMS &&
           itemsFile.read((char*)&inventory[inventoryCount], sizeof(Item))) {
        inventoryCount++;
    }

    if (inventoryCount == 0) {
        cout << "\n\n NO ITEMS FOUND IN INVENTORY.";
        cout << "\n\n Press any key to return...";
        waitForKey();
        billFile.close(); itemsFile.close(); customerFile.close();
        return;
    }

    if (promptYesNo("\n\n DO YOU WANT TO RETURN TO MAIN MENU (Y/N)? ") == 'Y') {
        billFile.close(); itemsFile.close(); customerFile.close();
        return;
    }

    currentBill.insertDate();

    // Add items to cart
    char addMore = 'Y';
    while (addMore == 'Y' && cartSize < MAX_CART_ITEMS) {
        clearScreen();
        currentBill.incrementItemCount();

        Item uniqueBrands[MAX_CART_ITEMS];
        int  uniqueBrandCount = 0;

        int selectedIdx = selectItemFromInventory(inventory, inventoryCount,
                                                  uniqueBrands, uniqueBrandCount);
        if (selectedIdx < 0) {
            currentBill.decrementItemCount();
            addMore = promptYesNo("\n\n ADD ANOTHER ITEM (Y/N)? ");
            continue;
        }

        // Validate quantity with limited retries
        int  quantity   = 0;
        int  retries    = MAX_STOCK_RETRIES;
        bool validQty   = false;
        do {
            cout << "\n\n QUANTITY: ";
            cin >> quantity;
            if (quantity <= 0) {
                cout << "\n QUANTITY MUST BE A POSITIVE NUMBER.";
            } else if (inventory[selectedIdx].getQuantity() < quantity) {
                cout << "\n NOT ENOUGH STOCK. AVAILABLE: "
                     << inventory[selectedIdx].getQuantity();
                retries--;
                if (retries == 0) {
                    cout << "\n MAX RETRIES REACHED. SKIPPING ITEM.";
                    currentBill.decrementItemCount();
                    break;
                }
            } else {
                validQty = true;
            }
        } while (!validQty && retries > 0);

        if (validQty) {
            cartItems[cartSize] = inventory[selectedIdx];
            cartItems[cartSize].setQuantity(quantity);
            cartItems[cartSize].display();
            cartSize++;
            inventory[selectedIdx].adjustQuantity(-quantity);
        }

        addMore = promptYesNo("\n\n\n ADD ANOTHER ITEM (Y/N)? ");
    }

    // Customer lookup / registration
    clearScreen();
    if (promptYesNo("\n\n\n IS THIS A NEW CUSTOMER (Y/N)? ") == 'Y') {
        currentCustomer.input();
    } else {
        while (customerFound == 0) {
            cout << "\n\n ENTER CUSTOMER ID: ";
            cin >> customerId;
            customerFile.seekg(0);
            while (customerFile.read((char*)&currentCustomer, sizeof(Customer))) {
                if (customerId == currentCustomer.getId()) {
                    currentBill.setCustomerId(currentCustomer.getId());
                    currentCustomer.display();
                    waitForKey();
                    customerFound = 1;
                    break;
                }
            }
            if (customerFound == 0) {
                cout << "\n\n RECORD NOT FOUND.";
                if (promptYesNo("\n\n REGISTER AS NEW CUSTOMER (Y/N)? ") == 'Y') {
                    customerFound = 1;
                    currentCustomer.input();
                }
            }
        }
    }

    // Display draft bill
    clearScreen();
    totalAmount = 0;
    printTableHeader();
    for (int i = 0; i < cartSize; i++) {
        printItemRow(i, cartItems[i], totalAmount);
    }
    cout << "\n        |                |                |           |           |      ";
    printTableDivider();
    cout << "\n                                      TOTAL:              Rs." << totalAmount << "/-";
    printTableDivider();

    // Optional item removal
    if (promptYesNo("\n\n REMOVE ANY ITEM FROM BILL (Y/N)? ") == 'Y') {
        do {
            cout << "\n\n ENTER ITEM NUMBER TO REMOVE: ";
            int removeIdx;
            cin >> removeIdx;
            if (removeIdx >= 1 && removeIdx <= cartSize) {
                for (int i = removeIdx - 1; i < cartSize - 1; i++) {
                    cartItems[i] = cartItems[i + 1];
                }
                cartSize--;
                currentBill.decrementItemCount();
            } else {
                cout << "\n INVALID ITEM NUMBER.";
            }
        } while (promptYesNo("\n REMOVE ANOTHER ITEM (Y/N)? ") == 'Y');
    }

    // Final confirmed bill display
    clearScreen();
    totalAmount = 0;
    currentBill.display();
    cout << "\n";
    currentCustomer.display();
    printTableHeader();
    for (int i = 0; i < cartSize; i++) {
        printItemRow(i, cartItems[i], totalAmount);
    }
    cout << "\n        |                |                |           |           |      ";
    printTableDivider();
    cout << "\n                                      TOTAL:              Rs." << totalAmount << "/-";
    printTableDivider();
    currentBill.setNetAmount(totalAmount);

    // Persist bill records — copy existing bills then append new one
    billFile.close();
    billFile.open(BILL_FILE, ios::in | ios::out);

    ofstream tempBillOut(TEMP1_FILE, ios::out);
    while (billFile.read((char*)&tempBill, sizeof(tempBill))) {
        tempBillOut.write((char*)&tempBill, sizeof(tempBill));
        int count = tempBill.getItemCount();
        for (int i = 0; i < count; i++) {
            billFile.read((char*)&tempItem, sizeof(Item));
            tempBillOut.write((char*)&tempItem, sizeof(Item));
        }
    }
    tempBillOut.write((char*)&currentBill, sizeof(currentBill));
    for (int i = 0; i < cartSize; i++) {
        tempBillOut.write((char*)&cartItems[i], sizeof(Item));
    }

    // Persist updated inventory
    ofstream tempItemsOut(TEMP2_FILE, ios::out);
    for (int i = 0; i < inventoryCount; i++) {
        tempItemsOut.write((char*)&inventory[i], sizeof(Item));
    }

    // Save new/updated customer
    customerFile.write((char*)&currentCustomer, sizeof(Customer));

    billFile.close();
    itemsFile.close();
    customerFile.close();
    tempBillOut.close();
    tempItemsOut.close();

    remove(BILL_FILE);
    rename(TEMP1_FILE, BILL_FILE);
    remove(ITEMS_FILE);
    rename(TEMP2_FILE, ITEMS_FILE);

    waitForKey();
}

// ============================================================
// FUNCTION: stock — manage inventory (add/remove products)
// ============================================================
void stock() {
    clearScreen();
    char continueChoice = 'Y';

    while (continueChoice == 'Y') {
        int inventoryCount = 0;

        fstream itemsFile(ITEMS_FILE, ios::in | ios::app);
        if (!itemsFile) {
            cout << "\n\n ERROR: Unable to open items file.";
            cout << "\n\n Press any key to return...";
            waitForKey();
            return;
        }

        cout << "\n\n\n 1. NEW STOCK.";
        cout << "\n\n 2. REMOVE STOCK.";
        cout << "\n\n 3. RETURN TO MAIN MENU.";
        cout << "\n\n\n ENTER YOUR OPTION: ";
        int mainChoice;
        cin >> mainChoice;

        Item inventory[MAX_STOCK_ITEMS];
        Item uniqueBrands[MAX_CART_ITEMS];
        int  uniqueBrandCount = 0;

        switch (mainChoice) {
        case 1: {
            cout << "\n\n\n 1. NEW PRODUCT.";
            cout << "\n\n 2. ADD STOCK TO EXISTING PRODUCT.";
            cout << "\n\n\n ENTER YOUR OPTION: ";
            int subChoice;
            cin >> subChoice;
            clearScreen();

            // Load current inventory
            while (inventoryCount < MAX_STOCK_ITEMS &&
                   itemsFile.read((char*)&inventory[inventoryCount], sizeof(Item))) {
                inventoryCount++;
            }

            if (subChoice == 1) {
                // Add a new product
                ofstream tempOut(TEMP_FILE, ios::out);
                for (int i = 0; i < inventoryCount; i++) {
                    tempOut.write((char*)&inventory[i], sizeof(Item));
                }
                do {
                    Item newItem;
                    clearScreen();
                    newItem.input();
                    if (promptYesNo("\n\n CONFIRM ADD (Y/N)? ") == 'Y') {
                        tempOut.write((char*)&newItem, sizeof(Item));
                    }
                } while (promptYesNo("\n\n ADD ANOTHER PRODUCT (Y/N)? ") == 'Y');
                itemsFile.close();
                tempOut.close();
                remove(ITEMS_FILE);
                rename(TEMP_FILE, ITEMS_FILE);

            } else if (subChoice == 2) {
                // Increase stock for an existing product
                do {
                    int selectedIdx = selectItemFromInventory(inventory, inventoryCount,
                                                              uniqueBrands, uniqueBrandCount);
                    if (selectedIdx >= 0) {
                        inventory[selectedIdx].display();
                        int additionalQty = 0;
                        cout << "\n QUANTITY TO ADD: ";
                        cin >> additionalQty;
                        if (additionalQty > 0) {
                            inventory[selectedIdx].adjustQuantity(additionalQty);
                            inventory[selectedIdx].display();
                        } else {
                            cout << "\n QUANTITY MUST BE POSITIVE. NO CHANGE MADE.";
                        }
                        waitForKey();
                    }
                } while (promptYesNo("\n\n UPDATE ANOTHER ITEM (Y/N)? ") == 'Y');

                ofstream tempOut(TEMP_FILE, ios::out);
                for (int i = 0; i < inventoryCount; i++) {
                    tempOut.write((char*)&inventory[i], sizeof(Item));
                }
                itemsFile.close();
                tempOut.close();
                remove(ITEMS_FILE);
                rename(TEMP_FILE, ITEMS_FILE);

            } else {
                cout << "\n\n INVALID ENTRY.";
                cout << "\n\n Press any key...";
                itemsFile.close();
                waitForKey();
            }
            break;
        }

        case 2: {
            cout << "\n\n 1. DELETE PRODUCT.";
            cout << "\n\n 2. DECREASE STOCK.";
            cout << "\n\n\n ENTER YOUR OPTION: ";
            int subChoice;
            cin >> subChoice;

            // Load current inventory
            while (inventoryCount < MAX_STOCK_ITEMS &&
                   itemsFile.read((char*)&inventory[inventoryCount], sizeof(Item))) {
                inventoryCount++;
            }

            if (subChoice == 1) {
                // Delete a product entirely
                do {
                    int selectedIdx = selectItemFromInventory(inventory, inventoryCount,
                                                              uniqueBrands, uniqueBrandCount);
                    if (selectedIdx >= 0) {
                        inventory[selectedIdx].display();
                        if (promptYesNo("\n\n CONFIRM DELETE (Y/N)? ") == 'Y') {
                            for (int i = selectedIdx; i < inventoryCount - 1; i++) {
                                inventory[i] = inventory[i + 1];
                            }
                            inventoryCount--;
                        }
                    }
                } while (promptYesNo("\n\n DELETE ANOTHER PRODUCT (Y/N)? ") == 'Y');

                ofstream tempOut(TEMP_FILE, ios::out);
                for (int i = 0; i < inventoryCount; i++) {
                    tempOut.write((char*)&inventory[i], sizeof(Item));
                }
                itemsFile.close();
                tempOut.close();
                remove(ITEMS_FILE);
                rename(TEMP_FILE, ITEMS_FILE);

            } else if (subChoice == 2) {
                // Decrease stock for a product
                do {
                    int selectedIdx = selectItemFromInventory(inventory, inventoryCount,
                                                              uniqueBrands, uniqueBrandCount);
                    if (selectedIdx >= 0) {
                        inventory[selectedIdx].display();
                        waitForKey();
                        clearScreen();
                        int removeQty = 0;
                        bool validQty = false;
                        do {
                            cout << "\n QUANTITY TO REMOVE: ";
                            cin >> removeQty;
                            if (removeQty <= 0) {
                                cout << "\n QUANTITY MUST BE POSITIVE.";
                            } else if (inventory[selectedIdx].getQuantity() < removeQty) {
                                cout << "\n NOT ENOUGH STOCK. AVAILABLE: "
                                     << inventory[selectedIdx].getQuantity();
                            } else {
                                validQty = true;
                            }
                        } while (!validQty);

                        inventory[selectedIdx].adjustQuantity(-removeQty);
                        inventory[selectedIdx].display();
                        waitForKey();
                    }
                } while (promptYesNo("\n\n UPDATE ANOTHER ITEM (Y/N)? ") == 'Y');

                ofstream tempOut(TEMP_FILE, ios::out);
                for (int i = 0; i < inventoryCount; i++) {
                    tempOut.write((char*)&inventory[i], sizeof(Item));
                }
                itemsFile.close();
                tempOut.close();
                remove(ITEMS_FILE);
                rename(TEMP_FILE, ITEMS_FILE);

            } else {
                cout << "\n\n INVALID ENTRY.";
                cout << "\n\n Press any key...";
                itemsFile.close();
                waitForKey();
            }
            break;
        }

        case 3:
            itemsFile.close();
            return;

        default:
            cout << "\n\n INVALID ENTRY.";
            cout << "\n\n Press any key...";
            itemsFile.close();
            waitForKey();
        }

        continueChoice = promptYesNo("\n\n CONTINUE IN STOCK MANAGEMENT (Y/N)? ");
    }

    waitForKey();
}

// ============================================================
// FUNCTION: billHistory — search billing records by date range
// ============================================================
void billHistory() {
    clearScreen();

    if (promptYesNo("\n\n DO YOU WANT TO RETURN TO MAIN MENU (Y/N)? ") == 'Y') {
        return;
    }

    clearScreen();
    int   startDay, endDay, startMonth, endMonth;
    float startYear, endYear;
    bool  recordFound = false;
    BillRecord bill;

    cout << "\n ENTER START DATE:";
    cout << "\n\n DATE (DD):   "; cin >> startDay;
    cout << "\n MONTH (MM):  "; cin >> startMonth;
    cout << "\n YEAR (YYYY): "; cin >> startYear;

    cout << "\n\n ENTER END DATE:";
    cout << "\n\n DATE (DD):   "; cin >> endDay;
    cout << "\n MONTH (MM):  "; cin >> endMonth;
    cout << "\n YEAR (YYYY): "; cin >> endYear;

    clearScreen();
    cout << "\n BILLING HISTORY:\n";

    ifstream billFile(BILL_FILE, ios::in);
    while (billFile.read((char*)&bill, sizeof(bill))) {
        int itemsToSkip = bill.getItemCount();
        billFile.seekg(billFile.tellg() + streamoff(itemsToSkip * sizeof(Item)));
        if (bill.getYear()  >= startYear  && bill.getYear()  <= endYear  &&
            bill.getMonth() >= startMonth && bill.getMonth() <= endMonth &&
            bill.getDay()   >= startDay   && bill.getDay()   <= endDay) {
            recordFound = true;
            bill.display();
            cout << "\n\n NET: Rs." << bill.getNetAmount() << "/-";
        }
    }
    billFile.close();

    if (!recordFound) {
        cout << "\n\n NO BILLING RECORDS FOUND FOR THE GIVEN DATE RANGE.";
    }
    waitForKey();
}

// ============================================================
// FUNCTION: searchDetails — find records by bill no or customer ID
// ============================================================
void searchDetails() {
    clearScreen();

    cout << "\n\n SEARCH DETAILS BY:";
    cout << "\n\n\n 1. BILL NUMBER.";
    cout << "\n\n 2. CUSTOMER ID.";
    cout << "\n\n 3. RETURN TO MAIN MENU.";
    cout << "\n\n\n ENTER YOUR OPTION: ";
    int searchType;
    cin >> searchType;

    clearScreen();
    bool       recordFound = false;
    BillRecord bill;
    Customer   customer;
    Item       item;
    long double totalAmount = 0;

    switch (searchType) {
    case 1: {
        double billNumber;
        cout << "\n\n ENTER BILL NUMBER: ";
        cin >> billNumber;

        ifstream billFile(BILL_FILE, ios::in);
        while (billFile.read((char*)&bill, sizeof(bill))) {
            if (billNumber == bill.getBillNumber()) {
                bill.display();
                recordFound = true;
                printTableHeader();
                totalAmount = 0;
                for (int i = 0; i < bill.getItemCount(); i++) {
                    billFile.read((char*)&item, sizeof(Item));
                    printItemRow(i, item, totalAmount);
                }
                cout << "\n        |                |                |           |           |      ";
                printTableDivider();
                cout << "\n                                      TOTAL:              Rs."
                     << bill.getNetAmount() << "/-";
                printTableDivider();
                waitForKey();
                break;
            } else {
                int itemsToSkip = bill.getItemCount();
                if (itemsToSkip > 0) {
                    billFile.seekg(billFile.tellg() + streamoff(itemsToSkip * sizeof(Item)));
                }
            }
        }
        billFile.close();

        if (!recordFound) {
            cout << "\n\n NO RECORDS FOUND.";
        }
        break;
    }

    case 2: {
        double customerId;
        cout << "\n\n ENTER CUSTOMER ID: ";
        cin >> customerId;

        ifstream customerFile(CUSTOMER_FILE, ios::in);
        while (customerFile.read((char*)&customer, sizeof(customer))) {
            if (customerId == customer.getId()) {
                customer.display();
                recordFound = true;
                break;
            }
        }
        customerFile.close();

        if (!recordFound) {
            cout << "\n\n NO RECORDS FOUND.";
        } else {
            cout << "\n\n\n PURCHASE HISTORY:";
            ifstream billFile(BILL_FILE, ios::in);
            while (billFile.read((char*)&bill, sizeof(bill))) {
                if (customerId == bill.getCustomerId()) {
                    bill.display();
                    cout << "\n\n NET: Rs." << bill.getNetAmount() << "/-";
                }
                int itemsToSkip = bill.getItemCount();
                if (itemsToSkip > 0) {
                    billFile.seekg(billFile.tellg() + streamoff(itemsToSkip * sizeof(Item)));
                }
            }
            billFile.close();
        }
        break;
    }

    case 3:
        return;

    default:
        cout << "\n\n INVALID ENTRY.";
    }

    waitForKey();
}

// ============================================================
// FUNCTION: editCustomer — modify an existing customer's details
// ============================================================
void editCustomer() {
    clearScreen();

    if (promptYesNo("\n\n DO YOU WANT TO RETURN TO MAIN MENU (Y/N)? ") == 'Y') {
        return;
    }

    clearScreen();
    double   customerId;
    Customer customer;
    bool     recordFound = false;

    ifstream customerIn(CUSTOMER_FILE, ios::in);
    ofstream tempOut(TEMP_FILE, ios::out);

    cout << "\n\n ENTER THE CUSTOMER ID: ";
    cin >> customerId;

    while (customerIn.read((char*)&customer, sizeof(customer))) {
        if (customer.getId() == customerId && !recordFound) {
            cout << "\n\n ENTER THE NEW DETAILS:";
            customer.inputModify();
            recordFound = true;
        }
        tempOut.write((char*)&customer, sizeof(customer));
    }

    customerIn.close();
    tempOut.close();
    remove(CUSTOMER_FILE);
    rename(TEMP_FILE, CUSTOMER_FILE);

    if (!recordFound) {
        cout << "\n\n CUSTOMER ID NOT FOUND.";
        waitForKey();
    }
}

// ============================================================
// FUNCTION: searchStockDetails — view stock info for a product
// ============================================================
void searchStockDetails() {
    clearScreen();

    if (promptYesNo("\n\n DO YOU WANT TO RETURN TO MAIN MENU (Y/N)? ") == 'Y') {
        return;
    }

    clearScreen();
    Item inventory[MAX_STOCK_ITEMS];
    int  inventoryCount = 0;

    ifstream itemsFile(ITEMS_FILE, ios::in);
    if (!itemsFile) {
        cout << "\n\n ERROR: Unable to open items file.";
        waitForKey();
        return;
    }

    while (inventoryCount < MAX_STOCK_ITEMS &&
           itemsFile.read((char*)&inventory[inventoryCount], sizeof(Item))) {
        inventoryCount++;
    }
    itemsFile.close();

    if (inventoryCount == 0) {
        cout << "\n\n NO ITEMS IN INVENTORY.";
        waitForKey();
        return;
    }

    Item uniqueBrands[MAX_CART_ITEMS];
    int  uniqueBrandCount = 0;

    int selectedIdx = selectItemFromInventory(inventory, inventoryCount,
                                              uniqueBrands, uniqueBrandCount);
    if (selectedIdx >= 0) {
        inventory[selectedIdx].display();
        cout << "\n\n Press any key to continue...";
        waitForKey();
    } else {
        cout << "\n\n ITEM NOT FOUND.";
        waitForKey();
    }
}

// ============================================================
// FUNCTION: deletePassword — remove password protection
// ============================================================
void deletePassword() {
    PasswordRecord storedPass;
    char           inputPassword[PASSWORD_LEN + 1];

    ifstream passFile(PASSWORD_FILE, ios::in);
    passFile.read((char*)&storedPass, sizeof(PasswordRecord));
    passFile.close();
    storedPass.nullTerminate();

    cout << "\n\n ENTER THE CURRENT PASSWORD: ";
    readMaskedPassword(inputPassword, PASSWORD_LEN);

    if (strcmp(inputPassword, storedPass.getPassword()) == 0) {
        if (promptYesNo("\n\n\n CONFIRM REMOVE PASSWORD (Y/N)? ") == 'Y') {
            remove(PASSWORD_FILE);
            cout << "\n\n PASSWORD REMOVED.";
        }
    } else {
        cout << "\n\n INCORRECT PASSWORD.";
    }
}

// ============================================================
// FUNCTION: passwordSettings — create / change / remove password
// ============================================================
void passwordSettings() {
    clearScreen();

    PasswordRecord storedPass, newPass;
    char           password1[PASSWORD_LEN + 1];
    char           password2[PASSWORD_LEN + 1];

    ifstream passFileIn(PASSWORD_FILE, ios::in);
    passFileIn.read((char*)&storedPass, sizeof(PasswordRecord));
    passFileIn.close();
    storedPass.nullTerminate();

    bool hasPassword = (strcmp(storedPass.getPassword(), "") != 0);

    if (!hasPassword) {
        cout << "\n\n 1. CREATE NEW PASSWORD.";
        cout << "\n\n 2. RETURN TO MAIN MENU.";
    } else {
        cout << "\n\n 1. CHANGE PASSWORD.";
        cout << "\n\n 2. REMOVE PASSWORD.";
        cout << "\n\n 3. RETURN TO MAIN MENU.";
    }
    cout << "\n\n\n ENTER YOUR OPTION: ";
    int selection;
    cin >> selection;
    clearScreen();

    switch (selection) {
    case 1:
        if (!hasPassword) {
            // Create new password
            remove(PASSWORD_FILE);
            ofstream passFileOut(PASSWORD_FILE, ios::out);

            cout << "\n\n ENTER NEW PASSWORD (up to " << PASSWORD_LEN << " characters): ";
            readMaskedPassword(password1, PASSWORD_LEN);
            cout << "\n\n CONFIRM PASSWORD: ";
            readMaskedPassword(password2, PASSWORD_LEN);

            if (strcmp(password1, password2) == 0) {
                newPass.setPassword(password1);
                passFileOut.write((char*)&newPass, sizeof(PasswordRecord));
                cout << "\n\n PASSWORD CREATED.";
            } else {
                cout << "\n\n PASSWORDS DO NOT MATCH. PASSWORD NOT CREATED.";
            }
            passFileOut.close();
        } else {
            // Change existing password — verify current first
            cout << "\n\n ENTER THE CURRENT PASSWORD: ";
            readMaskedPassword(password1, PASSWORD_LEN);

            if (strcmp(password1, storedPass.getPassword()) != 0) {
                cout << "\n\n INCORRECT CURRENT PASSWORD.";
                waitForKey();
                break;
            }

            cout << "\n\n\n ENTER NEW PASSWORD (up to " << PASSWORD_LEN << " characters): ";
            readMaskedPassword(password1, PASSWORD_LEN);
            cout << "\n\n CONFIRM NEW PASSWORD: ";
            readMaskedPassword(password2, PASSWORD_LEN);

            if (strcmp(password1, password2) == 0) {
                newPass.setPassword(password1);
                newPass.nullTerminate();
                ofstream tempOut(TEMP_FILE, ios::out);
                tempOut.write((char*)&newPass, sizeof(PasswordRecord));
                tempOut.close();
                remove(PASSWORD_FILE);
                rename(TEMP_FILE, PASSWORD_FILE);
                cout << "\n\n PASSWORD CHANGED.";
            } else {
                cout << "\n\n PASSWORDS DO NOT MATCH. PASSWORD NOT CHANGED.";
            }
        }
        break;

    case 2:
        if (!hasPassword) {
            return;
        } else {
            deletePassword();
            return;
        }

    case 3:
        if (hasPassword) {
            return;
        } else {
            cout << "\n\n INVALID ENTRY.";
        }
        break;

    default:
        cout << "\n\n INVALID ENTRY.";
        cout << "\n\n Press any key...";
    }

    waitForKey();
    clearScreen();
}

// ============================================================
// FUNCTION: checkPassword — authenticate user at startup
// Returns 1 if authenticated, 0 if too many failed attempts
// ============================================================
int checkPassword() {
    PasswordRecord storedPass;
    int  attemptsLeft    = MAX_LOGIN_ATTEMPTS;
    bool isAuthenticated = false;
    char inputPassword[PASSWORD_LEN + 1];

    ifstream passFile(PASSWORD_FILE, ios::in);
    passFile.read((char*)&storedPass, sizeof(PasswordRecord));
    passFile.close();
    storedPass.nullTerminate();

    // No password set — allow access
    if (strcmp(storedPass.getPassword(), "") == 0) {
        return 1;
    }

    do {
        clearScreen();
        cout << "\n YOU HAVE " << attemptsLeft << " ATTEMPT(S) LEFT.";
        attemptsLeft--;
        cout << "\n\n ENTER PASSWORD (up to " << PASSWORD_LEN << " characters): ";
        readMaskedPassword(inputPassword, PASSWORD_LEN);

        if (strcmp(inputPassword, storedPass.getPassword()) == 0) {
            isAuthenticated = true;
        }
    } while (attemptsLeft > 0 && !isAuthenticated);

    return isAuthenticated ? 1 : 0;
}

// ============================================================
// FUNCTION: showWelcomeScreen — brief startup animation
// ============================================================
void showWelcomeScreen() {
    const char* welcomeText = "WELCOME TO THE PHONE SHOP BILLING SYSTEM";
    clearScreen();
    cout << "\n\n\n\n\n\n\n\n\t\t\t";
    for (int i = 0; welcomeText[i] != '\0'; i++) {
        cout << welcomeText[i] << flush;
        sleepMs(40);
    }
    sleepMs(1000);
}

// ============================================================
// MAIN — program entry point
// ============================================================
int main() {
    clearScreen();

    if (!isInitialized) {
        int authResult = checkPassword();
        if (authResult == 0) {
            cout << "\n\n AUTHENTICATION FAILED: TOO MANY INCORRECT ATTEMPTS.";
            cout << "\n\n PROGRAM TERMINATED. Press any key...";
            waitForKey();
            return 1;
        }

        clearScreen();
        cout << "\n\t\t\t LOADING";
        for (int i = 0; i < 10; i++) {
            cout << "." << flush;
            sleepMs(100);
        }

        showWelcomeScreen();

        clearScreen();
        cout << "\n\n\n WELCOME TO THE SMARTPHONE SHOP BILLING SYSTEM";
        cout << "\n ----------------------------------------------";
        cout << "\n\n AVAILABLE FEATURES:";
        cout << "\n\n 1. BILL ITEMS.";
        cout << "\n\n 2. MANAGE INVENTORY.";
        cout << "\n\n 3. EDIT CUSTOMER DETAILS.";
        cout << "\n\n 4. SEARCH BILLING HISTORY BY DATE.";
        cout << "\n\n 5. SEARCH DETAILS BY BILL NUMBER OR CUSTOMER ID.";
        cout << "\n\n 6. VIEW STOCK DETAILS.";
        cout << "\n\n 7. PASSWORD SETTINGS.";
        cout << "\n\n\n Press any key to continue...";
        waitForKey();
        isInitialized = true;
    }

    while (true) {
        clearScreen();
        cout << "\n\n\n\t\t\t\t MAIN MENU";
        cout << "\n\t\t\t\t =========";
        cout << "\n\n\n\n\n 1. BILL ITEMS.";
        cout << "\n\n 2. MANAGE INVENTORY.";
        cout << "\n\n 3. EDIT CUSTOMER DETAILS.";
        cout << "\n\n 4. SEARCH BILLING HISTORY BY DATE.";
        cout << "\n\n 5. SEARCH DETAILS BY BILL NUMBER OR CUSTOMER ID.";
        cout << "\n\n 6. VIEW STOCK DETAILS.";
        cout << "\n\n 7. PASSWORD SETTINGS.";
        cout << "\n\n 8. EXIT.";
        cout << "\n\n\n ENTER YOUR OPTION: ";
        int menuChoice;
        cin >> menuChoice;

        switch (menuChoice) {
        case 1: billing();            break;
        case 2: stock();              break;
        case 3: editCustomer();       break;
        case 4: billHistory();        break;
        case 5: searchDetails();      break;
        case 6: searchStockDetails(); break;
        case 7: passwordSettings();   break;
        case 8:
            if (promptYesNo("\n\n\n ARE YOU SURE YOU WANT TO EXIT (Y/N)? ") == 'Y') {
                clearScreen();
                cout << "\n\n\n\t\t SAVING AND EXITING";
                for (int i = 0; i < 5; i++) {
                    cout << "." << flush;
                    sleepMs(200);
                }
                clearScreen();
                return 0;
            }
            break;
        default:
            cout << "\n\n INVALID ENTRY.";
            sleepMs(1000);
        }
    }

    return 0;
}
