#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable: 4996)  // Disable sscanf warning
#include <iostream>
#include <string>
#include <iomanip>
#include <limits>
#include <ctime>
#include <vector>
#include <sstream>
#include <map>
#include <fstream>  //file operations
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>

#ifdef _WIN32
#include <windows.h>
#undef max
#undef min
#else
#include <unistd.h>
#endif

using namespace std;

/*code untuk color*/
#ifdef _WIN32
   // Wcolor codes
void setColor(int color) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, color);
}

void resetColor() {
    setColor(7); // Default gray
}

#else
#define RESET   "\033[0m"
#define BLACK   "\033[30m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define WHITE   "\033[37m"
#define BOLD    "\033[1m"

void setColor(string color) {
    cout << color;
}

void resetColor() {
    cout << RESET;
}
#endif

void setColorCode(int code) {
#ifdef _WIN32
    switch (code) {
    case 1: setColor(4); break;    // Red
    case 2: setColor(2); break;    // Green
    case 3: setColor(6); break;    // Yellow
    case 4: setColor(1); break;    // Blue
    case 5: setColor(5); break;    // Magenta
    case 6: setColor(3); break;    // Cyan
    case 7: setColor(7); break;    // White
    case 8: setColor(15); break;   // Bright White
    default: resetColor(); break;
    }
#else
    switch (code) {
    case 1: setColor(RED); break;
    case 2: setColor(GREEN); break;
    case 3: setColor(YELLOW); break;
    case 4: setColor(BLUE); break;
    case 5: setColor(MAGENTA); break;
    case 6: setColor(CYAN); break;
    case 7: setColor(WHITE); break;
    case 8: setColor(BOLD); break;
    default: resetColor(); break;
    }
#endif
}

/*
   CONSTANTS AND CONFIGURATION
*/
const double TNB_RATE = 0.50; // RM per kWh

// Different booking fees for each house type
const double BOOKING_FEES[] = { 300.00, 800.00, 1000.00, 500.00, 350.00 }; // Basic, Luxury, Villa, Deluxe, Terrace

// Houses available 
string houses[] = {
    "House 1: Unit Basic (3 Bedrooms/2 Bathrooms)",
    "House 2: Unit Luxury (5 Bedrooms/3 Bathrooms)",
    "House 3: Unit Villa (5 Bedrooms/3 Bathrooms)",
    "House 4: Unit Deluxe (3 Bedrooms/2 Bathrooms)",
    "House 5: Unit Terrace (3 Bedrooms/2 Bathrooms)"
};

const string HOUSE_TYPES[] = { "Basic", "Luxury", "Villa", "Deluxe", "Terrace" };

const int HOUSE_COUNT = 5;

// House types and features
enum HouseType { TYPE_BASIC, TYPE_LUXURY, TYPE_VILLA, TYPE_DELUXE, TYPE_TERRACE };
HouseType houseTypes[] = {
    TYPE_BASIC,    // House 1
    TYPE_LUXURY,   // House 2
    TYPE_VILLA,    // House 3
    TYPE_DELUXE,   // House 4
    TYPE_TERRACE   // House 5
};

// House features description
string houseFeatures[] = {
    "3 Bedrooms, 2 Bathrooms, Living Room, Dinner Hall, Kitchen, Balcony, Backyard",
    "5 Bedrooms, 3 Bathrooms, Living Room, Dinner Hall, Kitchen, Balcony, Backyard, Pool, Garage",
    "5 Bedrooms, 3 Bathrooms, Living Room, Dinner Hall, Kitchen, Balcony, Backyard, Pool, Garage, Hut",
    "3 Bedrooms, 2 Bathrooms, Living Room, Dinner Hall, Kitchen, Balcony, Backyard, Pool",
    "3 Bedrooms, 2 Bathrooms, Living Room, Dinner Hall, Kitchen, Balcony, Backyard"
};

// Month names
string monthNames[] = { "JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
                      "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER" };

// Payment status
enum PaymentStatus { PENDING, PAID, CANCELLED, REFUNDED };
string paymentStatusStr[] = { "Pending", "Paid", "Cancelled", "Refunded" };

/*
   FUNCTION PROTOTYPES
*/
void clearScreen();
void printHeader(const string& title, int color = 6);
void printSubHeader(const string& title, int color = 3);
void printSuccess(const string& message);
void printError(const string& message);
void printWarning(const string& message);
void printInfo(const string& message);
int getChoice(int min, int max);
string getTimestamp();
string getCurrentDate();
string convertDate(string dmy);
string addDaysToDate(string startDate, int days);
sql::Connection* connectDB();
void registerAdmin(sql::Connection* con);
int loginAdmin(sql::Connection* con);
void setupHouseAppliances(sql::Connection* con);
void setupSingleHouse(sql::Connection* con, int houseID);
void setupAllHouses(sql::Connection* con);
void addNewAppliance(sql::Connection* con);
void addApplianceToDB(sql::Connection* con, int houseID, string name, int wattage, bool is24Hour, string room, string category);
void registerGuest(sql::Connection* con);
bool isHouseAvailable(sql::Connection* con, int houseID, string checkIn, string checkOut);
void guestLogin(sql::Connection* con);
void logHouseApplianceUsage(sql::Connection* con, int guestID, string guestName);
void logPersonalApplianceUsage(sql::Connection* con, int guestID, string guestName);
void viewGuestSummary(sql::Connection* con, int guestID);
void viewAdminEnergyReport(sql::Connection* con);
void exportEnergyReportToExcel(sql::Connection* con);
void compareWithTNB(sql::Connection* con);
void compareWithTNBPerHouse(sql::Connection* con);
void deleteGuest(sql::Connection* con);
void adminMenu(sql::Connection* con, int adminID);
void viewAllHouses(sql::Connection* con);
void viewHouseOccupancy(sql::Connection* con);
void viewMonthlyOccupancy(sql::Connection* con);
double minutesToHours(int minutes);
void updateGuestInfo(sql::Connection* con);
void manageBookingPayments(sql::Connection* con);
void processBookingRefund(sql::Connection* con);
void generateReferenceNumber(string& refNum);
void updateGuestRecord(sql::Connection* con, int guestID);
void updateGuestPaymentStatus(sql::Connection* con, int guestID);
void insertPaymentRecord(sql::Connection* con, int guestID, double amount, string status, string refNum);
void displayPaymentManagementMenu(sql::Connection* con);
void viewPaymentDetails(sql::Connection* con);
void setupLuxuryHouse(sql::Connection* con, int houseID);
void setupBasicHouse(sql::Connection* con, int houseID);
void setupVillaHouse(sql::Connection* con, int houseID);
void setupDeluxeHouse(sql::Connection* con, int houseID);
void guestManagementMenu(sql::Connection* con);
void houseManagementMenu(sql::Connection* con);
void reportsMenu(sql::Connection* con);

/*
   UTILITY FUNCTIONS WITH COLORS
*/

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void printHeader(const string& title, int color) {
    cout << "\n";
    setColorCode(color);

    // Calculate the length for box
    int titleLength = title.length();
    int boxWidth = titleLength + 10;  

    //  top border
    cout << "+";
    for (int i = 0; i < boxWidth; i++) {
        cout << "-";
    }
    cout << "+\n";

    // title line with padding
    int leftPadding = (boxWidth - titleLength) / 2;
    int rightPadding = boxWidth - titleLength - leftPadding;

    cout << "|";
    for (int i = 0; i < leftPadding; i++) cout << " ";
    cout << title;
    for (int i = 0; i < rightPadding; i++) cout << " ";
    cout << "|\n";

    // Print bottom border
    cout << "+";
    for (int i = 0; i < boxWidth; i++) {
        cout << "-";
    }
    cout << "+\n";

    resetColor();
}

void printSubHeader(const string& title, int color) {
    cout << "\n";
    setColorCode(color);

    int titleLength = title.length();
    int boxWidth = titleLength + 4;  // Add padding

    // Print top border
    for (int i = 0; i < boxWidth; i++) {
        cout << "-";
    }
    cout << "\n";

    // Print title
    cout << " " << title << " \n";

    // Print bottom border
    for (int i = 0; i < boxWidth; i++) {
        cout << "-";
    }
    cout << "\n";

    resetColor();
}

void printSuccess(const string& message) {
    setColorCode(2); // Green
    cout << "SUCCESS: " << message << endl;
    resetColor();
}

void printError(const string& message) {
    setColorCode(1); // Red
    cout << "ERROR: " << message << endl;
    resetColor();
}

void printWarning(const string& message) {
    setColorCode(3); // Yellow
    cout << "WARNING: " << message << endl;
    resetColor();
}

void printInfo(const string& message) {
    setColorCode(6); // Cyan
    cout << "INFO: " << message << endl;
    resetColor();
}

int getChoice(int min, int max) {
    int c;
    while (true) {
        setColorCode(3); // Yellow
        cout << "\nChoice [" << min << "-" << max << "]: ";
        setColorCode(7); // White
        string input;
        getline(cin, input);

        // convert to integer
        stringstream ss(input);
        if (ss >> c) {
            //invalid
            char leftover;
            if (ss >> leftover) {
                printError("Invalid input. Please enter a number only.");
                continue;
            }

            if (c >= min && c <= max) {
                return c;
            }
        }

        printError("Invalid input. Please enter a number between " + to_string(min) + " and " + to_string(max) + ".");
    }
}

string getCurrentDate() {
    time_t now = time(0);
    tm newtime;

#ifdef _WIN32
    localtime_s(&newtime, &now);
#else
    localtime_r(&now, &newtime);
#endif

    char buffer[11];
    strftime(buffer, sizeof(buffer), "%d-%m-%Y", &newtime);
    return string(buffer);
}

string getTimestamp() {
    time_t now = time(0);
    tm newtime;

#ifdef _WIN32
    localtime_s(&newtime, &now);
#else
    localtime_r(&now, &newtime);
#endif

    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y%m%d_%H%M%S", &newtime);
    return string(buffer);
}

string convertDate(string dmy) {
    if (dmy.length() < 10) return dmy;
    string dd = dmy.substr(0, 2);
    string mm = dmy.substr(3, 2);
    string yyyy = dmy.substr(6, 4);
    return yyyy + "-" + mm + "-" + dd;
}

string addDaysToDate(string startDate, int days) {
    int day, month, year;
    char dash1, dash2;
    stringstream ss(startDate);

    if (!(ss >> day >> dash1 >> month >> dash2 >> year) || dash1 != '-' || dash2 != '-') {
        return startDate;
    }

    struct tm timeinfo = {};
    timeinfo.tm_mday = day;
    timeinfo.tm_mon = month - 1;
    timeinfo.tm_year = year - 1900;
    timeinfo.tm_isdst = -1;

    time_t time_val = mktime(&timeinfo);
    if (time_val == -1) return startDate;

    time_val += days * 24 * 60 * 60;

    tm newtime;
#ifdef _WIN32
    localtime_s(&newtime, &time_val);
#else
    localtime_r(&time_val, &newtime);
#endif

    char buffer[11];
    strftime(buffer, sizeof(buffer), "%d-%m-%Y", &newtime);
    return string(buffer);
}

double minutesToHours(int minutes) {
    return minutes / 60.0;
}

void generateReferenceNumber(string& refNum) {
    time_t now = time(0);
    tm newtime;

#ifdef _WIN32
    localtime_s(&newtime, &now);
#else
    localtime_r(&now, &newtime);
#endif

    char buffer[20];
    strftime(buffer, sizeof(buffer), "REF%Y%m%d", &newtime);

    srand(static_cast<unsigned int>(time(0)));
    int randomNum = 1000 + rand() % 9000;

    refNum = string(buffer) + to_string(randomNum);
}

/*
   DATABASE CONNECTION
*/

sql::Connection* connectDB() {
    try {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        sql::Connection* con = driver->connect("tcp://127.0.0.1:3307", "root", "");
        con->setSchema("energy_db");

        clearScreen();
        printHeader("ENERGY CONSUMPTION MONITORING SYSTEM", 2);
        printSuccess("Database connected successfully.\n");

        return con;
    }
    catch (sql::SQLException& e) {
        printError("Database connection failed: " + string(e.what()));
        printError("Make sure MySQL is running and the database exists.\n");
        cout << "Press Enter to exit...";
        cin.get();
        exit(1);
    }
}

/*
   ADMIN AUTHENTICATION
*/

void registerAdmin(sql::Connection* con) {
    clearScreen();
    printHeader("ADMIN REGISTRATION", 4);

    string user, pass, phone;

    cout << "Username: ";
    setColorCode(7);
    getline(cin, user);
    resetColor();

    cout << "Password: ";
    setColorCode(7);
    getline(cin, pass);
    resetColor();

    bool validPhone = false;
    do {
        clearScreen();
        printHeader("ADMIN REGISTRATION", 4);

        setColorCode(7);
        cout << "Username: " << user << endl;
        cout << "Password: " << string(pass.length(), '*') << endl;

        cout << "\nPhone No: ";
        setColorCode(7);
        getline(cin, phone);
        resetColor();

        validPhone = true;
        for (char c : phone) {
            if (!isdigit(c)) {
                validPhone = false;
                break;
            }
        }

        if (!validPhone) {
            printError("\nInvalid phone number");
            cout << "\nPress Enter to try again...";
            cin.ignore();
            cin.get();
        }

    } while (!validPhone);

    //  confirmation
    clearScreen();
    printHeader("ADMIN REGISTRATION", 4);

    setColorCode(7);
    cout << "Username: " << user << endl;
    cout << "Password: " << string(pass.length(), '*') << endl;
    cout << "Phone No: " << phone << endl;

    cout << "\nConfirm registration? (1=Yes, 2=No): ";
    int confirm = getChoice(1, 2);

    if (confirm != 1) {
        printWarning("Registration cancelled.");
        return;
    }

    try {
        auto ps = con->prepareStatement(
            "INSERT INTO admin (Username, Password, PhoneNo) VALUES (?, ?, ?)");
        ps->setString(1, user);
        ps->setString(2, pass);
        ps->setString(3, phone);
        ps->execute();
        printSuccess("Admin registered successfully.\n");
    }
    catch (sql::SQLException& e) {
        printError("Registration failed: " + string(e.what()));
    }
}

int loginAdmin(sql::Connection* con) {
    clearScreen();
    printHeader("ADMIN LOGIN", 4);

    string username, password;
    cout << "Username: ";
    setColorCode(7);
    getline(cin, username); 
    resetColor();

    cout << "Password: ";
    setColorCode(7);
    getline(cin, password); 
    resetColor();

    try {
        auto ps = con->prepareStatement(
            "SELECT AdminID FROM admin WHERE Username=? AND Password=?");
        ps->setString(1, username);
        ps->setString(2, password);
        auto rs = ps->executeQuery();

        if (rs->next()) {
            printSuccess("Login successful!\n");
            return rs->getInt("AdminID");
        }

        printError("Invalid username or password.\n");

        cout << "\n1. Try again\n";
        cout << "2. Return to Main Menu\n";
        cout << "Choice: ";
        int choice = getChoice(1, 2);  //  handles input properly

        if (choice == 1) {
            return loginAdmin(con);
        }

    }
    catch (sql::SQLException& e) {
        printError("Login error: " + string(e.what()));
    }

    return -1;
}

/*
   HOUSE AVAILABILITY CHECK
*/

bool isHouseAvailable(sql::Connection* con, int houseID, string checkIn, string checkOut) {
    try {
        auto ps = con->prepareStatement(
            "SELECT COUNT(*) as count FROM guest "
            "WHERE HouseID = ? AND "
            "((CheckIn <= ? AND CheckOut >= ?) OR "
            "(CheckIn <= ? AND CheckOut >= ?) OR "
            "(CheckIn >= ? AND CheckOut <= ?))");

        ps->setInt(1, houseID);
        ps->setString(2, convertDate(checkOut));
        ps->setString(3, convertDate(checkIn));
        ps->setString(4, convertDate(checkIn));
        ps->setString(5, convertDate(checkOut));
        ps->setString(6, convertDate(checkIn));
        ps->setString(7, convertDate(checkOut));

        auto rs = ps->executeQuery();
        rs->next();

        return rs->getInt("count") == 0;
    }
    catch (sql::SQLException& e) {
        printError("Error checking house availability: " + string(e.what()));
        return false;
    }
}

/*
   HOUSE MANAGEMENT
*/

void viewAllHouses(sql::Connection* con) {
    int choice;

    do {
        clearScreen();
        printHeader("HOUSE INFORMATION", 4);

        try {
            cout << "\n";
            setColorCode(3);
            cout << "+==========================================================+\n";
            cout << "|                     AVAILABLE HOUSES                     |\n";
            cout << "+==========================================================+\n";
            resetColor();

            for (int i = 0; i < HOUSE_COUNT; i++) {
                setColorCode(6);
                cout << "\n" << i + 1 << ". " << houses[i] << "\n";
                setColorCode(7);
                cout << "   Type: " << HOUSE_TYPES[i] << "\n";
                cout << "   Features: " << houseFeatures[i] << "\n";
                setColorCode(2);
                cout << "   Booking Fee: RM " << fixed << setprecision(2) << BOOKING_FEES[i] << "\n";
                resetColor();
            }

            setColorCode(3);
            cout << "\n" << HOUSE_COUNT + 1 << ". Back to Admin Menu\n";
            resetColor();

            cout << "\nSelect option: ";
            choice = getChoice(1, HOUSE_COUNT + 1);

            if (choice == HOUSE_COUNT + 1) {
                return;
            }

            clearScreen();
            printHeader("HOUSE " + to_string(choice) + " APPLIANCE DETAILS", 4);

            setColorCode(6);
            cout << houses[choice - 1] << "\n";
            resetColor();

            setColorCode(7);
            cout << "Type: " << HOUSE_TYPES[choice - 1] << "\n";
            cout << "Features: " << houseFeatures[choice - 1] << "\n";
            setColorCode(2);
            cout << "Booking Fee: RM " << fixed << setprecision(2) << BOOKING_FEES[choice - 1] << "\n\n";
            resetColor();

            try {
                auto stmt = con->createStatement();
                string query = "SELECT Room, ApplianceName, Wattage, Is24Hour, Category FROM static_appliance "
                    "WHERE HouseID = " + to_string(choice) + " ORDER BY Room, ApplianceName";

                auto rs = stmt->executeQuery(query);

                string currentRoom = "";
                int totalAppliances = 0;
                int total24Hour = 0;

                while (rs->next()) {
                    totalAppliances++;
                    string room = rs->getString("Room");
                    if (room != currentRoom) {
                        currentRoom = room;
                        setColorCode(6);
                        cout << currentRoom << ":\n";
                        cout << string(currentRoom.length(), '-') << endl;
                        resetColor();
                    }

                    setColorCode(7);
                    cout << "  * " << rs->getString("ApplianceName")
                        << " (" << rs->getInt("Wattage") << "W, "
                        << rs->getString("Category") << ") - ";

                    if (rs->getBoolean("Is24Hour")) {
                        setColorCode(2);
                        cout << "24 HOURS\n";
                        total24Hour++;
                    }
                    else {
                        setColorCode(3);
                        cout << "CUSTOM HOURS\n";
                    }
                    resetColor();
                }

                if (totalAppliances == 0) {
                    setColorCode(3);
                    cout << "No appliances set up yet.\n";
                    resetColor();
                }
                else {
                    setColorCode(6);
                    cout << "\n" << string(60, '=') << endl;
                    cout << "HOUSE STATISTICS:\n";
                    resetColor();

                    setColorCode(7);
                    cout << "Total Appliances: " << totalAppliances << endl;
                    cout << "24-Hour Appliances: " << total24Hour << endl;
                    cout << "Custom Hour Appliances: " << (totalAppliances - total24Hour) << endl;

                    auto statStmt = con->createStatement();
                    auto statRs = statStmt->executeQuery(
                        "SELECT SUM(Wattage) as TotalWattage FROM static_appliance "
                        "WHERE HouseID = " + to_string(choice));

                    if (statRs->next()) {
                        cout << "Total Wattage: " << statRs->getInt("TotalWattage") << "W\n";
                    }
                }
            }
            catch (sql::SQLException& e) {
                printError("Error loading appliance data: " + string(e.what()));
            }

            cout << "\n1. View another house\n";
            cout << "2. Back to Admin Menu\n";
            cout << "Choice: ";
            int subChoice = getChoice(1, 2);

            if (subChoice == 2) {
                return;
            }

        }
        catch (sql::SQLException& e) {
            printError("Error: " + string(e.what()));
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
        }

    } while (true);
}

void viewHouseOccupancy(sql::Connection* con) {
    int choice;

    do {
        clearScreen();
        printHeader("VIEW HOUSE DETAILS", 4);

        try {
            cout << "\n";
            setColorCode(3);
            cout << "+==========================================================+\n";
            cout << "|                   SELECT HOUSE TO VIEW                   |\n";
            cout << "+==========================================================+\n";
            resetColor();

            for (int i = 0; i < HOUSE_COUNT; i++) {
                setColorCode(6);
                cout << "\n" << i + 1 << ". House " << (i + 1) << ": " << HOUSE_TYPES[i] << "\n";
                resetColor();
            }

            setColorCode(3);
            cout << "\n0. Back to Admin Menu\n";
            resetColor();

            cout << "\nSelect house: ";
            int houseChoice = getChoice(0, HOUSE_COUNT);

            if (houseChoice == 0) {
                return;
            }

            clearScreen();
            printHeader("HOUSE " + to_string(houseChoice) + " DETAILS", 4);

            setColorCode(6);
            cout << houses[houseChoice - 1] << "\n";
            resetColor();

            setColorCode(7);
            cout << "Type: " << HOUSE_TYPES[houseChoice - 1] << "\n";
            cout << "Features: " << houseFeatures[houseChoice - 1] << "\n";
            setColorCode(2);
            cout << "Booking Fee: RM " << fixed << setprecision(2) << BOOKING_FEES[houseChoice - 1] << "\n\n";
            resetColor();

            setColorCode(3);
            cout << "CURRENT/FUTURE GUESTS:\n";
            cout << string(22, '-') << endl;
            resetColor();

            auto guestStmt = con->prepareStatement(
                "SELECT g.GuestID, g.GuestName, g.ICNumber, g.PhoneNo, g.CarPlate, "
                "DATE_FORMAT(g.CheckIn, '%d-%m-%Y') as CheckIn, "
                "DATE_FORMAT(g.CheckOut, '%d-%m-%Y') as CheckOut, "
                "g.StayDays, "
                "p.PaymentStatus, p.BookingFee, p.BookingRefund, "
                "DATE_FORMAT(p.PaymentDate, '%d-%m-%Y') as PaymentDate, "
                "p.ReferenceNumber "
                "FROM guest g "
                "LEFT JOIN payment p ON g.GuestID = p.GuestID "
                "WHERE g.HouseID = ? AND g.CheckOut >= CURDATE() "
                "ORDER BY g.CheckIn");

            guestStmt->setInt(1, houseChoice);
            auto guestRs = guestStmt->executeQuery();

            bool hasGuests = false;
            while (guestRs->next()) {
                hasGuests = true;

                setColorCode(6);
                cout << "\nGuest Details:\n";
                cout << string(40, '-') << endl;
                resetColor();

                setColorCode(7);
                cout << "Guest ID: " << guestRs->getInt("GuestID") << endl;
                cout << "Name: " << guestRs->getString("GuestName") << endl;
                cout << "IC Number: " << guestRs->getString("ICNumber") << endl;
                cout << "Phone: " << guestRs->getString("PhoneNo") << endl;
                cout << "Car Plate: " << guestRs->getString("CarPlate") << endl;
                cout << "Check-in: " << guestRs->getString("CheckIn") << endl;
                cout << "Check-out: " << guestRs->getString("CheckOut") << endl;
                cout << "Stay Duration: " << guestRs->getInt("StayDays") << " night\n";

                string paymentStatus = guestRs->getString("PaymentStatus");
                if (!paymentStatus.empty()) {
                    cout << "Payment Status: ";
                    if (paymentStatus == "Paid") setColorCode(2);
                    else if (paymentStatus == "Pending") setColorCode(3);
                    else if (paymentStatus == "Cancelled" || paymentStatus == "Refunded") setColorCode(1);
                    cout << paymentStatus << endl;
                    resetColor();

                    cout << "Booking Fee: RM " << fixed << setprecision(2) << guestRs->getDouble("BookingFee") << endl;
                    if (guestRs->getDouble("BookingRefund") > 0) {
                        setColorCode(1);
                        cout << "Booking Refund: RM " << fixed << setprecision(2) << guestRs->getDouble("BookingRefund") << endl;
                        resetColor();
                    }
                    cout << "Payment Date: " << guestRs->getString("PaymentDate") << endl;
                    cout << "Reference No: " << guestRs->getString("ReferenceNumber") << endl;
                }
                else {
                    setColorCode(3);
                    cout << "Payment Status: Not Paid\n";
                    resetColor();
                }
            }

            if (!hasGuests) {
                setColorCode(3);
                cout << "\nNo current or upcoming guests in this house.\n";
                resetColor();
            }

            cout << "\n1. View another house\n";
            cout << "2. Back to Admin Menu\n";
            cout << "Choice: ";
            int nextChoice = getChoice(1, 2);

            if (nextChoice == 1) {
                continue;
            }
            else {
                return;
            }

        }
        catch (sql::SQLException& e) {
            printError("Error: " + string(e.what()));
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
        }

    } while (true);
}

/*
   MONTHLY OCCUPANCY FUNCTION
*/

void viewMonthlyOccupancy(sql::Connection* con) {
    int choice;
    int currentYear = 2026;
    int currentMonth = 1;

    do {
        clearScreen();
        printHeader("MONTHLY OCCUPANCY", 4);

        string currentMonthName = monthNames[currentMonth - 1];

        setColorCode(6);
        cout << "Month: " << currentMonthName << " " << currentYear << "\n";
        cout << string(40, '=') << "\n\n";
        resetColor();

        try {
            auto ps = con->prepareStatement(
                "SELECT g.HouseID, g.GuestID, g.GuestName, "
                "DATE_FORMAT(g.CheckIn, '%d') as CheckInDay, "
                "DATE_FORMAT(g.CheckOut, '%d') as CheckOutDay, "
                "p.PaymentStatus "
                "FROM guest g "
                "LEFT JOIN payment p ON g.GuestID = p.GuestID "
                "WHERE YEAR(g.CheckIn) = ? AND MONTH(g.CheckIn) = ? "
                "ORDER BY g.HouseID, g.CheckIn");

            ps->setInt(1, currentYear);
            ps->setInt(2, currentMonth);
            auto rs = ps->executeQuery();

            map<int, vector<string>> houseBookings;

            while (rs->next()) {
                int houseID = rs->getInt("HouseID");
                string guestName = rs->getString("GuestName");
                string checkInDay = rs->getString("CheckInDay");
                string checkOutDay = rs->getString("CheckOutDay");
                int guestID = rs->getInt("GuestID");
                string paymentStatus = rs->getString("PaymentStatus");

                string bookingInfo = "[" + checkInDay + "-" + checkOutDay + " "
                    + currentMonthName.substr(0, 3) + "] "
                    + guestName + " (ID: " + to_string(guestID) + ") - "
                    + (paymentStatus.empty() ? "Not Paid" : paymentStatus);

                houseBookings[houseID].push_back(bookingInfo);
            }

            bool hasBookings = false;
            for (int houseID = 1; houseID <= HOUSE_COUNT; houseID++) {
                if (houseBookings.find(houseID) != houseBookings.end()) {
                    hasBookings = true;
                    setColorCode(6);
                    cout << houses[houseID - 1] << "\n";
                    cout << string(houses[houseID - 1].length(), '-') << "\n";
                    resetColor();

                    for (const string& booking : houseBookings[houseID]) {
                        setColorCode(7);
                        cout << "  * " << booking << "\n";
                        resetColor();
                    }
                    cout << "\n";
                }
            }

            if (!hasBookings) {
                setColorCode(3);
                cout << "NO BOOKING FOR " << currentMonthName << " " << currentYear << "\n\n";
                resetColor();
            }

        }
        catch (sql::SQLException& e) {
            printError("Error: " + string(e.what()));
        }

        setColorCode(3);
        cout << string(40, '=') << "\n";
        cout << "1. Next Month\n";
        cout << "2. Previous Month\n";
        cout << "3. Back to Admin Menu\n";
        resetColor();

        cout << "Choice: ";
        choice = getChoice(1, 3);

        switch (choice) {
        case 1:
            currentMonth++;
            if (currentMonth > 12) {
                currentMonth = 1;
                currentYear++;
            }
            break;
        case 2:
            currentMonth--;
            if (currentMonth < 1) {
                currentMonth = 12;
                currentYear--;
            }
            break;
        case 3:
            return;
        }

    } while (true);
}

/* 
   APPLIANCE MANAGEMENT - 24HOUR SYSTEM
*/

void addApplianceToDB(sql::Connection* con, int houseID, string name, int wattage, bool is24Hour, string room, string category) {
    try {
        auto ps = con->prepareStatement(
            "INSERT INTO static_appliance (HouseID, ApplianceName, Wattage, Is24Hour, Room, Category) "
            "VALUES (?, ?, ?, ?, ?, ?)");
        ps->setInt(1, houseID);
        ps->setString(2, name);
        ps->setInt(3, wattage);
        ps->setBoolean(4, is24Hour);
        ps->setString(5, room);
        ps->setString(6, category);
        ps->execute();

        //success message
        setColorCode(2);
        cout << "  Added: " << name << " (" << wattage << "W)";
        if (is24Hour) {
            cout << " - 24 HOURS";
        }
        else {
            cout << " - CUSTOM HOURS";
        }
        cout << endl;
        resetColor();
    }
    catch (sql::SQLException& e) {
        // Handle duplicate entry
        if (string(e.what()).find("Duplicate") != string::npos) {
            setColorCode(3);
            cout << "  Already exists: " << name << " (" << room << ")" << endl;
            resetColor();
        }
        else {
            if (string(e.what()).find("foreign key constraint") != string::npos) {
                printError("Foreign key constraint error. House " + to_string(houseID) + " doesn't exist in guest table.");
                printError("This is a schema issue. Please run the corrected SQL schema first.");
            }
            else {
                printError("Error adding appliance: " + string(e.what()));
            }
            throw; //stop the setup process
        }
    }
}
/*
   LUXURY HOUSE SETUP
*/

void setupLuxuryHouse(sql::Connection* con, int houseID) {
    clearScreen();
    printHeader("SETTING UP LUXURY HOUSE (5 Bedrooms/3 Bathrooms)", 4);

    cout << "\n";
    setColorCode(6);
    cout << "HOUSE TYPE: Luxury (AC in bedrooms, Water heaters in bathrooms)\n";
    cout << string(60, '=') << endl;
    resetColor();

    int total24Hour = 0;
    int totalCustom = 0;

    try {
        // Bedroom 1-5 
        for (int i = 1; i <= 5; i++) {
            string room = "Bedroom " + to_string(i);
            setColorCode(6);
            cout << "\nSetting up " << room << "...\n";
            resetColor();

            // Ceiling Fan  
            addApplianceToDB(con, houseID, "Ceiling Fan", 75, true, room, "Cooling");

            // Lighting 
            addApplianceToDB(con, houseID, "Lighting", 60, true, room, "Lighting");

            // Air Conditioner 
            addApplianceToDB(con, houseID, "Air Conditioner", 1500, true, room, "Cooling");

            total24Hour += 3;
        }

        // Bathrooms 1-3
        for (int i = 1; i <= 3; i++) {
            string room = "Bathroom " + to_string(i);
            setColorCode(6);
            cout << "\nSetting up " << room << "...\n";
            resetColor();

            // Lighting 
            addApplianceToDB(con, houseID, "Lighting", 30, false, room, "Lighting");

            // Water Heater 
            addApplianceToDB(con, houseID, "Water Heater", 4000, false, room, "Heating");

            totalCustom += 2;
        }

        // Living Room
        setColorCode(6);
        cout << "\nSetting up Living Room...\n";
        resetColor();

        // Television 
        addApplianceToDB(con, houseID, "Television", 150, false, "Living Room", "Entertainment");

        // Air Conditioner
        addApplianceToDB(con, houseID, "Air Conditioner", 1500, true, "Living Room", "Cooling");

        // Ceiling Fan 
        addApplianceToDB(con, houseID, "Ceiling Fan", 150, true, "Living Room", "Cooling");

        // Lighting 
        addApplianceToDB(con, houseID, "Lighting", 90, true, "Living Room", "Lighting");

        total24Hour += 3;
        totalCustom += 1;

        // Dinner Hall
        setColorCode(6);
        cout << "\nSetting up Dinner Hall...\n";
        resetColor();

        // Ceiling Fan 
        addApplianceToDB(con, houseID, "Ceiling Fan", 75, true, "Dinner Hall", "Cooling");

        // Lighting 
        addApplianceToDB(con, houseID, "Lighting", 90, false, "Dinner Hall", "Lighting");

        // Chandeliers 
        addApplianceToDB(con, houseID, "Chandeliers", 120, false, "Dinner Hall", "Lighting");

        total24Hour += 1;
        totalCustom += 2;

        // Kitchen
        setColorCode(6);
        cout << "\nSetting up Kitchen...\n";
        resetColor();

        // Refrigerator
        addApplianceToDB(con, houseID, "Refrigerator", 200, true, "Kitchen", "Kitchen");

        // Electric Stove 
        addApplianceToDB(con, houseID, "Electric Stove", 2000, false, "Kitchen", "Kitchen");

        // Ceiling Fan 
        addApplianceToDB(con, houseID, "Ceiling Fan", 75, true, "Kitchen", "Cooling");

        // Lighting
        addApplianceToDB(con, houseID, "Lighting", 90, true, "Kitchen", "Lighting");

        // Washing Machine
        addApplianceToDB(con, houseID, "Washing Machine", 500, false, "Kitchen", "Laundry");

        total24Hour += 3;
        totalCustom += 2;

        // Outdoor Areas
        vector<pair<string, string>> outdoorAreas = {
            {"Balcony", "Outdoor Lighting (30W) - CUSTOM HOURS"},
            {"Backyard", "Outdoor Lighting (30W) - CUSTOM HOURS"},
            {"Pool", "Pool Pump (500W) - CUSTOM HOURS"},
            {"Pool", "Pool Light (100W) - CUSTOM HOURS"},
            {"Garage", "Garage Light (100W) - CUSTOM HOURS"},
            {"Hut", "Hut Fan (75W) - CUSTOM HOURS"},
            {"Hut", "Hut Lighting (30W) - CUSTOM HOURS"}
        };

        string currentRoom = "";
        for (const auto& area : outdoorAreas) {
            if (area.first != currentRoom) {
                currentRoom = area.first;
                setColorCode(6);
                cout << "\nSetting up " << currentRoom << "...\n";
                resetColor();
            }

            string applianceName;
            int wattage;
            bool is24Hour = false;
            string category;

            if (area.second.find("Outdoor Lighting") != string::npos) {
                applianceName = "Outdoor Lighting";
                wattage = 30;
                category = "Lighting";
            }
            else if (area.second.find("Pool Pump") != string::npos) {
                applianceName = "Pool Pump";
                wattage = 500;
                category = "Maintenance";
            }
            else if (area.second.find("Pool Light") != string::npos) {
                applianceName = "Pool Light";
                wattage = 100;
                category = "Lighting";
            }
            else if (area.second.find("Garage Light") != string::npos) {
                applianceName = "Garage Light";
                wattage = 100;
                category = "Lighting";
            }
            else if (area.second.find("Hut Fan") != string::npos) {
                applianceName = "Hut Fan";
                wattage = 75;
                category = "Cooling";
            }
            else if (area.second.find("Hut Lighting") != string::npos) {
                applianceName = "Hut Lighting";
                wattage = 30;
                category = "Lighting";
            }

            addApplianceToDB(con, houseID, applianceName, wattage, is24Hour, currentRoom, category);
            totalCustom++;
        }

        setColorCode(6);
        cout << "\n" << string(60, '=') << endl;
        cout << "SUMMARY:\n";
        cout << string(60, '=') << endl;
        resetColor();

        setColorCode(7);
        cout << "24 HOUR APPLIANCE: " << total24Hour << " items\n";
        cout << "  (Bedroom + Living Room + Kitchen items + all ceiling fans)\n\n";

        cout << "CUSTOM HOURS: " << totalCustom << " items\n";
        cout << "  (Bathroom, Outdoor, Entertainment, Special items)\n\n";

        cout << "TOTAL APPLIANCES: " << (total24Hour + totalCustom) << " items\n\n";

        setColorCode(3);
        cout << "OPTION: Guests can set ANY custom appliance to 24 hours during logging\n";
        resetColor();

        printSuccess("Luxury house setup completed successfully!");

    }
    catch (sql::SQLException& e) {
        printError("Fatal error setting up luxury house: " + string(e.what()));
        printError("Please run the corrected SQL schema first.");

        // Ask user what to do
        cout << "\nOptions:\n";
        cout << "1. Try again (after fixing database)\n";
        cout << "2. Skip this house\n";
        cout << "Choice: ";
        int choice = getChoice(1, 2);

        if (choice == 1) {
            // Clear the screen and try again
            clearScreen();
            setupLuxuryHouse(con, houseID);
        }
    }
}
/*
   BASIC HOUSE SETUP 
 */

void setupBasicHouse(sql::Connection* con, int houseID) {
    clearScreen();
    printHeader("SETTING UP BASIC HOUSE (3 Bedrooms/2 Bathrooms)", 4);

    cout << "\n";
    setColorCode(6);
    cout << "HOUSE TYPE: Basic (No AC in bedrooms, No water heaters)\n";
    cout << string(60, '=') << endl;
    resetColor();

    int total24Hour = 0;
    int totalCustom = 0;

    // Bedroom 1-3
    for (int i = 1; i <= 3; i++) {
        string room = "Bedroom " + to_string(i);
        setColorCode(6);
        cout << "\nSetting up " << room << "...\n";
        resetColor();

        // Ceiling Fan - 24 hours
        addApplianceToDB(con, houseID, "Ceiling Fan", 75, true, room, "Cooling");
        setColorCode(7);
        cout << "  * Ceiling Fan (75W) - 24 HOURS\n";

        // Lighting - 24 hours
        addApplianceToDB(con, houseID, "Lighting", 60, true, room, "Lighting");
        cout << "  * Lighting (60W) - 24 HOURS\n";

        total24Hour += 2;
    }

    // Bathrooms 1-2
    for (int i = 1; i <= 2; i++) {
        string room = "Bathroom " + to_string(i);
        setColorCode(6);
        cout << "\nSetting up " << room << "...\n";
        resetColor();

        // Lighting - CUSTOM HOURS
        addApplianceToDB(con, houseID, "Lighting", 30, false, room, "Lighting");
        setColorCode(7);
        cout << "  * Lighting (30W) - CUSTOM HOURS\n";

        totalCustom += 1;
    }

    // Living Room 
    setColorCode(6);
    cout << "\nSetting up Living Room...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Television", 150, false, "Living Room", "Entertainment");
    setColorCode(7);
    cout << "  * Television (150W) - CUSTOM HOURS\n";

    addApplianceToDB(con, houseID, "Air Conditioner", 1500, true, "Living Room", "Cooling");
    cout << "  * Air Conditioner (1500W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Ceiling Fan", 150, true, "Living Room", "Cooling");
    cout << "  * Ceiling Fan (150W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Lighting", 90, true, "Living Room", "Lighting");
    cout << "  * Lighting (90W) - 24 HOURS\n";

    total24Hour += 3;
    totalCustom += 1;

    // Dinner Hall
    setColorCode(6);
    cout << "\nSetting up Dinner Hall...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Ceiling Fan", 75, true, "Dinner Hall", "Cooling");
    setColorCode(7);
    cout << "  * Ceiling Fan (75W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Lighting", 90, false, "Dinner Hall", "Lighting");
    cout << "  * Lighting (90W) - CUSTOM HOURS\n";

    total24Hour += 1;
    totalCustom += 1;

    // Kitchen
    setColorCode(6);
    cout << "\nSetting up Kitchen...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Refrigerator", 200, true, "Kitchen", "Kitchen");
    setColorCode(7);
    cout << "  * Refrigerator (200W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Electric Stove", 2000, false, "Kitchen", "Kitchen");
    cout << "  * Electric Stove (2000W) - CUSTOM HOURS\n";

    addApplianceToDB(con, houseID, "Ceiling Fan", 75, true, "Kitchen", "Cooling");
    cout << "  * Ceiling Fan (75W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Lighting", 90, true, "Kitchen", "Lighting");
    cout << "  * Lighting (90W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Washing Machine", 500, false, "Kitchen", "Laundry");
    cout << "  * Washing Machine (500W) - CUSTOM HOURS\n";

    total24Hour += 3;
    totalCustom += 2;

    // Outdoor Areas
    setColorCode(6);
    cout << "\nSetting up Balcony...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Outdoor Lighting", 30, false, "Balcony", "Lighting");
    setColorCode(7);
    cout << "  * Outdoor Lighting (30W) - CUSTOM HOURS\n";
    totalCustom++;

    setColorCode(6);
    cout << "\nSetting up Backyard...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Outdoor Lighting", 30, false, "Backyard", "Lighting");
    setColorCode(7);
    cout << "  * Outdoor Lighting (30W) - CUSTOM HOURS\n";
    totalCustom++;

    // Summary
    setColorCode(6);
    cout << "\n" << string(60, '=') << endl;
    cout << "SUMMARY:\n";
    cout << string(60, '=') << endl;
    resetColor();

    setColorCode(7);
    cout << "• 24-HOUR ITEMS: " << total24Hour << " items\n";
    cout << "• CUSTOM HOURS: " << totalCustom << " items\n";
    cout << "• TOTAL APPLIANCES: " << (total24Hour + totalCustom) << " items\n\n";

    setColorCode(3);
    cout << "NOTE: Basic house has NO AC in bedrooms, NO water heaters, NO pool/garage/hut\n";
    resetColor();
}

/* 
   VILLA HOUSE SETUP
*/

void setupVillaHouse(sql::Connection* con, int houseID) {
    clearScreen();
    printHeader("SETTING UP VILLA HOUSE (5 Bedrooms/3 Bathrooms + Hut)", 4);

    cout << "\n";
    setColorCode(6);
    cout << "HOUSE TYPE: Villa (AC in bedrooms, Water heaters in bathrooms + Hut)\n";
    cout << string(60, '=') << endl;
    resetColor();

    setupLuxuryHouse(con, houseID);
    setColorCode(3);
    cout << "\nNOTE: Villa includes Hut with fan and lighting (custom hours)\n";
    resetColor();
}

/* 
   DELUXE HOUSE SETUP (3 Bedrooms/2 Bathrooms + Pool)
 */

void setupDeluxeHouse(sql::Connection* con, int houseID) {
    clearScreen();
    printHeader("SETTING UP DELUXE HOUSE (3 Bedrooms/2 Bathrooms + Pool)", 4);

    cout << "\n";
    setColorCode(6);
    cout << "HOUSE TYPE: Deluxe (No AC in bedrooms, No water heaters, Has Pool)\n";
    cout << string(60, '=') << endl;
    resetColor();

    int total24Hour = 0;
    int totalCustom = 0;

    // Bedroom 1-3 
    for (int i = 1; i <= 3; i++) {
        string room = "Bedroom " + to_string(i);
        setColorCode(6);
        cout << "\nSetting up " << room << "...\n";
        resetColor();

        addApplianceToDB(con, houseID, "Ceiling Fan", 75, true, room, "Cooling");
        setColorCode(7);
        cout << "  * Ceiling Fan (75W) - 24 HOURS\n";

        addApplianceToDB(con, houseID, "Lighting", 60, true, room, "Lighting");
        cout << "  * Lighting (60W) - 24 HOURS\n";

        total24Hour += 2;
    }

    // Bathrooms 1-2 
    for (int i = 1; i <= 2; i++) {
        string room = "Bathroom " + to_string(i);
        setColorCode(6);
        cout << "\nSetting up " << room << "...\n";
        resetColor();

        addApplianceToDB(con, houseID, "Lighting", 30, false, room, "Lighting");
        setColorCode(7);
        cout << "  * Lighting (30W) - CUSTOM HOURS\n";

        totalCustom += 1;
    }

    // Living Room 
    setColorCode(6);
    cout << "\nSetting up Living Room...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Television", 150, false, "Living Room", "Entertainment");
    setColorCode(7);
    cout << "  * Television (150W) - CUSTOM HOURS\n";

    addApplianceToDB(con, houseID, "Air Conditioner", 1500, true, "Living Room", "Cooling");
    cout << "  * Air Conditioner (1500W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Ceiling Fan", 150, true, "Living Room", "Cooling");
    cout << "  * Ceiling Fan (150W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Lighting", 90, true, "Living Room", "Lighting");
    cout << "  * Lighting (90W) - 24 HOURS\n";

    total24Hour += 3;
    totalCustom += 1;

    // Dinner Hall 
    setColorCode(6);
    cout << "\nSetting up Dinner Hall...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Ceiling Fan", 75, true, "Dinner Hall", "Cooling");
    setColorCode(7);
    cout << "  * Ceiling Fan (75W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Lighting", 90, false, "Dinner Hall", "Lighting");
    cout << "  * Lighting (90W) - CUSTOM HOURS\n";

    addApplianceToDB(con, houseID, "Chandeliers", 120, false, "Dinner Hall", "Lighting");
    cout << "  * Chandeliers (120W) - CUSTOM HOURS\n";

    total24Hour += 1;
    totalCustom += 2;

    // Kitchen
    setColorCode(6);
    cout << "\nSetting up Kitchen...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Refrigerator", 200, true, "Kitchen", "Kitchen");
    setColorCode(7);
    cout << "  * Refrigerator (200W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Electric Stove", 2000, false, "Kitchen", "Kitchen");
    cout << "  * Electric Stove (2000W) - CUSTOM HOURS\n";

    addApplianceToDB(con, houseID, "Ceiling Fan", 75, true, "Kitchen", "Cooling");
    cout << "  * Ceiling Fan (75W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Lighting", 90, true, "Kitchen", "Lighting");
    cout << "  * Lighting (90W) - 24 HOURS\n";

    addApplianceToDB(con, houseID, "Washing Machine", 500, false, "Kitchen", "Laundry");
    cout << "  * Washing Machine (500W) - CUSTOM HOURS\n";

    total24Hour += 3;
    totalCustom += 2;

    // Outdoor Areas (Balcony, Backyard, Pool)
    setColorCode(6);
    cout << "\nSetting up Balcony...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Outdoor Lighting", 30, false, "Balcony", "Lighting");
    setColorCode(7);
    cout << "  * Outdoor Lighting (30W) - CUSTOM HOURS\n";
    totalCustom++;

    setColorCode(6);
    cout << "\nSetting up Backyard...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Outdoor Lighting", 30, false, "Backyard", "Lighting");
    setColorCode(7);
    cout << "  * Outdoor Lighting (30W) - CUSTOM HOURS\n";
    totalCustom++;

    setColorCode(6);
    cout << "\nSetting up Pool...\n";
    resetColor();

    addApplianceToDB(con, houseID, "Pool Pump", 500, false, "Pool", "Maintenance");
    setColorCode(7);
    cout << "  * Pool Pump (500W) - CUSTOM HOURS\n";

    addApplianceToDB(con, houseID, "Pool Light", 100, false, "Pool", "Lighting");
    cout << "  * Pool Light (100W) - CUSTOM HOURS\n";
    totalCustom += 2;

    // Summary
    setColorCode(6);
    cout << "\n" << string(60, '=') << endl;
    cout << "SUMMARY:\n";
    cout << string(60, '=') << endl;
    resetColor();

    setColorCode(7);
    cout << "• 24-HOUR ITEMS: " << total24Hour << " items\n";
    cout << "• CUSTOM HOURS: " << totalCustom << " items\n";
    cout << "• TOTAL APPLIANCES: " << (total24Hour + totalCustom) << " items\n\n";

    setColorCode(3);
    cout << "NOTE: Deluxe house has NO AC in bedrooms, NO water heaters, but HAS Pool\n";
    resetColor();
}

/* TERRACE HOUSE SETUP (3 Bedrooms/2 Bathrooms)*/

void setupTerraceHouse(sql::Connection* con, int houseID) {
    clearScreen();
    printHeader("SETTING UP TERRACE HOUSE (3 Bedrooms/2 Bathrooms)", 4);

    cout << "\n";
    setColorCode(6);
    cout << "HOUSE TYPE: Terrace (Similar to Basic)\n";
    cout << string(60, '=') << endl;
    resetColor();

    setupBasicHouse(con, houseID);

    setColorCode(3);
    cout << "\nNOTE: Terrace house is similar to Basic house\n";
    resetColor();
}

/* SINGLE HOUSE SETUP FUNCTION*/

void setupSingleHouse(sql::Connection* con, int houseID) {
    try {
        auto checkStmt = con->prepareStatement(
            "SELECT COUNT(*) as count FROM guest WHERE HouseID = ?");
        checkStmt->setInt(1, houseID);
        auto checkRs = checkStmt->executeQuery();
        checkRs->next();

        if (checkRs->getInt("count") == 0) {
            printInfo("Creating temporary guest record for house setup...");
            auto dummyStmt = con->prepareStatement(
                "INSERT INTO guest (GuestName, ICNumber, PhoneNo, CarPlate, HouseID, CheckIn, CheckOut, StayDays) "
                "VALUES ('TEMP_SETUP', '000000000000', '0000000000', 'TEMP000', ?, CURDATE(), CURDATE(), 1)");
            dummyStmt->setInt(1, houseID);
            dummyStmt->execute();

            printSuccess("Temporary guest created for house setup.");
        }
    }
    catch (sql::SQLException& e) {
    }

    // Clear existing appliances first
    try {
        auto clearStmt = con->prepareStatement("DELETE FROM static_appliance WHERE HouseID = ?");
        clearStmt->setInt(1, houseID);
        clearStmt->execute();
        printSuccess("Cleared existing appliances for this house.\n");
    }
    catch (sql::SQLException& e) {
    }

    // Setup based on house type
    switch (houseTypes[houseID - 1]) {
    case TYPE_BASIC:
        setupBasicHouse(con, houseID);
        break;
    case TYPE_LUXURY:
        setupLuxuryHouse(con, houseID);
        break;
    case TYPE_VILLA:
        setupVillaHouse(con, houseID);
        break;
    case TYPE_DELUXE:
        setupDeluxeHouse(con, houseID);
        break;
    case TYPE_TERRACE:
        setupTerraceHouse(con, houseID);
        break;
    }

    cout << "\nPress Enter to continue...";
    cin.ignore();
    cin.get();
}

/* SETUP ALL HOUSES*/

void setupAllHouses(sql::Connection* con) {
    clearScreen();
    printHeader("SETUP APPLIANCES FOR ALL HOUSES", 4);

    printWarning("This will setup appliances for all 5 houses.");
    printWarning("WARNING: This may overwrite existing appliances!\n");

    cout << "Do you want to continue? (1=Yes, 2=No): ";
    int confirm = getChoice(1, 2);

    if (confirm != 1) {
        return;
    }

    setColorCode(6);
    cout << "\nStarting setup for all houses...\n";
    cout << string(50, '=') << endl;
    resetColor();

    for (int i = 1; i <= HOUSE_COUNT; i++) {
        clearScreen();
        printHeader("SETTING UP HOUSE " + to_string(i), 4);
        setupSingleHouse(con, i);

        if (i < HOUSE_COUNT) {
            cout << "\nPress Enter to continue to next house...";
            cin.ignore();
            cin.get();
        }
    }

    clearScreen();
    setColorCode(6);
    cout << "\n" << string(50, '=') << endl;
    cout << "ALL HOUSES SETUP COMPLETED!\n";
    cout << string(50, '=') << endl;
    resetColor();

    printSuccess("All 5 houses now have their appliances configured with 24-hour system.\n");
    cout << "\nPress Enter to return to menu...";
    cin.ignore();
    cin.get();
}

/*HOUSE APPLIANCES SETUP MENU */

void setupHouseAppliances(sql::Connection* con) {
    int choice;

    do {
        clearScreen();
        printHeader("SETUP HOUSE APPLIANCES - HOUSE SELECTION", 4);

        setColorCode(3);
        cout << "Select which house to set up appliances for:\n";
        cout << string(50, '=') << endl;
        resetColor();

        try {
            for (int i = 0; i < HOUSE_COUNT; i++) {
                auto checkStmt = con->createStatement();
                auto rs = checkStmt->executeQuery(
                    "SELECT COUNT(*) as count FROM static_appliance "
                    "WHERE HouseID = " + to_string(i + 1));

                rs->next();
                int applianceCount = rs->getInt("count");

                setColorCode(6);
                cout << i + 1 << ". " << houses[i] << "\n";
                resetColor();

                setColorCode(7);
                cout << "   Features: " << houseFeatures[i] << "\n";
                cout << "   Status: ";

                if (applianceCount > 0) {
                    setColorCode(2);
                    cout << "Already has " << applianceCount << " appliances\n";
                }
                else {
                    setColorCode(3);
                    cout << "Not configured yet\n";
                }
                resetColor();
                cout << endl;
            }

            setColorCode(3);
            cout << "6. Setup ALL Houses\n";
            cout << "7. Back to Admin Menu\n";
            cout << string(50, '=') << endl;
            resetColor();

            choice = getChoice(1, 7);

            if (choice == 7) {
                return;
            }

            if (choice == 6) {
                setupAllHouses(con);
                continue;
            }

            setupSingleHouse(con, choice);

        }
        catch (sql::SQLException& e) {
            printError("Error: " + string(e.what()));
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
        }

    } while (true);
}

/* ADD NEW APPLIANCE this is 24 Hours */

void addNewAppliance(sql::Connection* con) {
    clearScreen();
    printHeader("ADD NEW APPLIANCE TO HOUSE", 4);

    cout << "\n";
    setColorCode(3);
    cout << "Select House to add appliance to:\n";
    resetColor();

    for (int i = 0; i < HOUSE_COUNT; i++) {
        setColorCode(6);
        cout << i + 1 << ". " << houses[i] << endl;
        resetColor();

        setColorCode(7);
        cout << "   " << houseFeatures[i] << "\n\n";
        resetColor();
    }

    setColorCode(3);
    cout << HOUSE_COUNT + 1 << ". Back to Admin Menu\n";
    resetColor();

    int houseChoice = getChoice(1, HOUSE_COUNT + 1);

    if (houseChoice == HOUSE_COUNT + 1) {
        return;
    }

    string applianceName;
    int wattage;
    string room, category;

    cout << "\nEnter appliance name: ";
    setColorCode(7);
    getline(cin, applianceName);
    resetColor();

    cout << "Enter wattage (W): ";
    setColorCode(7);
    cin >> wattage;
    cin.ignore();
    resetColor();

    vector<string> rooms;
    switch (houseTypes[houseChoice - 1]) {
    case TYPE_BASIC:
        rooms = { "Bedroom 1", "Bedroom 2", "Bedroom 3",
                "Bathroom 1", "Bathroom 2",
                "Living Room", "Dinner Hall", "Kitchen",
                "Balcony", "Backyard" };
        break;

    case TYPE_LUXURY:
        rooms = { "Bedroom 1", "Bedroom 2", "Bedroom 3", "Bedroom 4", "Bedroom 5",
                "Bathroom 1", "Bathroom 2", "Bathroom 3",
                "Living Room", "Dinner Hall", "Kitchen",
                "Balcony", "Backyard", "Pool", "Garage" };
        break;

    case TYPE_VILLA:
        rooms = { "Bedroom 1", "Bedroom 2", "Bedroom 3", "Bedroom 4", "Bedroom 5",
                "Bathroom 1", "Bathroom 2", "Bathroom 3",
                "Living Room", "Dinner Hall", "Kitchen",
                "Balcony", "Backyard", "Pool", "Garage", "Hut" };
        break;

    case TYPE_DELUXE:
        rooms = { "Bedroom 1", "Bedroom 2", "Bedroom 3",
                "Bathroom 1", "Bathroom 2",
                "Living Room", "Dinner Hall", "Kitchen",
                "Balcony", "Backyard", "Pool" };
        break;

    case TYPE_TERRACE:
        rooms = { "Bedroom 1", "Bedroom 2", "Bedroom 3",
                "Bathroom 1", "Bathroom 2",
                "Living Room", "Dinner Hall", "Kitchen",
                "Balcony", "Backyard" };
        break;
    }

    setColorCode(3);
    cout << "\nSelect room for appliance:\n";
    resetColor();

    for (size_t i = 0; i < rooms.size(); i++) {
        setColorCode(7);
        cout << i + 1 << ". " << rooms[i] << endl;
        resetColor();
    }

    setColorCode(7);
    cout << rooms.size() + 1 << ". All Rooms\n";
    cout << rooms.size() + 2 << ". Custom Room\n";
    cout << rooms.size() + 3 << ". Cancel\n";
    resetColor();

    int roomChoice = getChoice(1, static_cast<int>(rooms.size() + 3));

    if (roomChoice == static_cast<int>(rooms.size() + 3)) {
        return;
    }
    else if (roomChoice <= static_cast<int>(rooms.size())) {
        room = rooms[roomChoice - 1];
    }
    else if (roomChoice == static_cast<int>(rooms.size() + 1)) {
        room = "All";
    }
    else {
        cout << "Enter custom room name: ";
        setColorCode(7);
        getline(cin, room);
        resetColor();
    }

    setColorCode(3);
    cout << "\nSelect appliance type:\n";
    resetColor();

    setColorCode(7);
    cout << "1. 24-HOUR Appliance (Auto-calculated as 24 hours)\n";
    cout << "2. Custom Hours Appliance (Guest enters hours)\n";
    cout << "3. Cancel\n";
    resetColor();

    cout << "Choice: ";
    int typeChoice = getChoice(1, 3);

    if (typeChoice == 3) {
        return;
    }

    bool is24Hour = (typeChoice == 1);

    setColorCode(3);
    cout << "\nSelect appliance category:\n";
    resetColor();

    setColorCode(7);
    cout << "1. Kitchen\n";
    cout << "2. Cooling\n";
    cout << "3. Heating\n";
    cout << "4. Lighting\n";
    cout << "5. Entertainment\n";
    cout << "6. Laundry\n";
    cout << "7. Cleaning\n";
    cout << "8. Personal Care\n";
    cout << "9. Maintenance\n";
    cout << "10. Convenience\n";
    cout << "11. Other\n";
    cout << "12. Cancel\n";
    resetColor();

    cout << "Choice: ";
    int catChoice = getChoice(1, 12);

    if (catChoice == 12) {
        return;
    }

    switch (catChoice) {
    case 1: category = "Kitchen"; break;
    case 2: category = "Cooling"; break;
    case 3: category = "Heating"; break;
    case 4: category = "Lighting"; break;
    case 5: category = "Entertainment"; break;
    case 6: category = "Laundry"; break;
    case 7: category = "Cleaning"; break;
    case 8: category = "Personal Care"; break;
    case 9: category = "Maintenance"; break;
    case 10: category = "Convenience"; break;
    case 11: category = "Other"; break;
    }

    try {
        if (room == "All") {
            for (const string& r : rooms) {
                addApplianceToDB(con, houseChoice, applianceName, wattage, is24Hour, r, category);
            }
            printSuccess("Appliance added to ALL rooms in " + houses[houseChoice - 1] + "!\n");
        }
        else {
            addApplianceToDB(con, houseChoice, applianceName, wattage, is24Hour, room, category);
            printSuccess("Appliance added successfully to " + houses[houseChoice - 1] + " (" + room + ")!\n");
        }

        auto stmt = con->createStatement();
        auto rs = stmt->executeQuery(
            "SELECT COUNT(*) as count FROM static_appliance "
            "WHERE HouseID = " + to_string(houseChoice));

        if (rs->next()) {
            setColorCode(7);
            cout << "Total appliances in this house: " << rs->getInt("count") << "\n";
            resetColor();
        }

        cout << "\n1. Add another appliance\n";
        cout << "2. Back to Admin Menu\n";
        cout << "Choice: ";
        int action = getChoice(1, 2);

        if (action == 1) {
            addNewAppliance(con);
        }

    }
    catch (sql::SQLException& e) {
        printError("Error adding appliance: " + string(e.what()));
        cout << "\nPress Enter to continue...";
        cin.ignore();
        cin.get();
    }
}

/* PAYMENT FUNCTIONS*/

void insertPaymentRecord(sql::Connection* con, int guestID, double amount, string status, string refNum) {
    try {
        // Only set booking fee if status is paid
        double bookingFee = (status == "Paid") ? amount : 0.00;

        auto checkPs = con->prepareStatement(
            "SELECT COUNT(*) as count FROM payment WHERE GuestID = ?");
        checkPs->setInt(1, guestID);
        auto checkRs = checkPs->executeQuery();
        checkRs->next();

        if (checkRs->getInt("count") > 0) {
            // Update existing record
            auto updatePs = con->prepareStatement(
                "UPDATE payment SET BookingFee = ?, PaymentStatus = ?, "
                "PaymentDate = CURDATE(), ReferenceNumber = ? WHERE GuestID = ?");
            updatePs->setDouble(1, bookingFee);
            updatePs->setString(2, status);
            updatePs->setString(3, (status == "Paid") ? refNum : "");
            updatePs->setInt(4, guestID);
            updatePs->execute();
        }
        else {
            // Insert new record
            auto ps = con->prepareStatement(
                "INSERT INTO payment (GuestID, BookingFee, PaymentStatus, PaymentDate, ReferenceNumber) "
                "VALUES (?, ?, ?, CURDATE(), ?)");
            ps->setInt(1, guestID);
            ps->setDouble(2, bookingFee);
            ps->setString(3, status);
            ps->setString(4, (status == "Paid") ? refNum : "");
            ps->execute();
        }
    }
    catch (sql::SQLException& e) {
        throw e;
    }
}

void updateGuestPaymentStatus(sql::Connection* con, int guestID) {
    clearScreen();
    printHeader("UPDATE PAYMENT STATUS", 4);

    try {
        // Check if payment record exists
        auto checkPs = con->prepareStatement(
            "SELECT COUNT(*) as count FROM payment WHERE GuestID = ?");
        checkPs->setInt(1, guestID);
        auto checkRs = checkPs->executeQuery();
        checkRs->next();

        bool hasPaymentRecord = checkRs->getInt("count") > 0;

        // Get guest name and house info
        auto namePs = con->prepareStatement(
            "SELECT g.GuestName, g.HouseID FROM guest g WHERE g.GuestID = ?");
        namePs->setInt(1, guestID);
        auto nameRs = namePs->executeQuery();

        if (!nameRs->next()) {
            printError("Guest ID not found.\n");
            return;
        }

        string guestName = nameRs->getString("GuestName");
        int houseID = nameRs->getInt("HouseID");
        double houseFee = BOOKING_FEES[houseID - 1];

        setColorCode(6);
        cout << "Guest: " << guestName << " (ID: " << guestID << ")\n";
        cout << "House: " << houses[houseID - 1] << "\n";
        cout << "House Fee: RM " << fixed << setprecision(2) << houseFee << "\n";
        resetColor();

        if (hasPaymentRecord) {
            // Get current payment information
            auto ps = con->prepareStatement(
                "SELECT PaymentStatus, BookingFee, BookingRefund, "
                "DATE_FORMAT(PaymentDate, '%d-%m-%Y') as PaymentDate, "
                "ReferenceNumber "
                "FROM payment WHERE GuestID = ?");
            ps->setInt(1, guestID);
            auto rs = ps->executeQuery();

            if (rs->next()) {
                cout << "\nCurrent Payment Status: ";
                string status = rs->getString("PaymentStatus");
                if (status == "Paid") setColorCode(2);
                else if (status == "Pending") setColorCode(3);
                else setColorCode(1);
                cout << status << endl;
                resetColor();

                cout << "Booking Fee: RM " << fixed << setprecision(2) << rs->getDouble("BookingFee") << endl;
                if (rs->getDouble("BookingRefund") > 0) {
                    setColorCode(1);
                    cout << "Booking Refund: RM " << fixed << setprecision(2) << rs->getDouble("BookingRefund") << endl;
                    resetColor();
                }
                cout << "Payment Date: " << rs->getString("PaymentDate") << endl;
                cout << "Reference Number: " << rs->getString("ReferenceNumber") << endl;
            }
        }
        else {
            setColorCode(3);
            cout << "\nCurrent Payment Status: Not Paid\n";
            resetColor();

            setColorCode(7);
            cout << "Booking Fee: RM " << fixed << setprecision(2) << houseFee << " (Pending)\n";
            resetColor();
        }

        setColorCode(3);
        cout << "\nSelect new payment status:\n";
        resetColor();

        setColorCode(7);
        cout << "1. Paid\n";
        cout << "2. Pending\n";
        cout << "3. Cancelled\n";
        cout << "4. Cancel\n";
        resetColor();

        cout << "Choice: ";
        int statusChoice = getChoice(1, 4);

        if (statusChoice == 5) {
            return;
        }

        string newStatus;
        switch (statusChoice) {
        case 1: newStatus = "Paid"; break;
        case 2: newStatus = "Pending"; break;
        case 3: newStatus = "Cancelled"; break;
        }

        string refNum = "";
        if (newStatus == "Paid") {
            generateReferenceNumber(refNum);
        }

        // Update or insert payment record
        double feeAmount = (newStatus == "Paid") ? houseFee : 0.00;

        if (hasPaymentRecord) {
            auto updatePs = con->prepareStatement(
                "UPDATE payment SET PaymentStatus = ?, PaymentDate = CURDATE(), "
                "BookingFee = ? WHERE GuestID = ?");
            updatePs->setString(1, newStatus);
            updatePs->setDouble(2, feeAmount);
            updatePs->setInt(3, guestID);
            updatePs->execute();

            if (newStatus == "Paid") {
                auto refPs = con->prepareStatement(
                    "UPDATE payment SET ReferenceNumber = ? WHERE GuestID = ?");
                refPs->setString(1, refNum);
                refPs->setInt(2, guestID);
                refPs->execute();
            }
        }
        else {
            insertPaymentRecord(con, guestID, feeAmount, newStatus, refNum);
        }

        printSuccess("\nPayment status updated successfully!\n");

        cout << "New Status: ";
        if (newStatus == "Paid") setColorCode(2);
        else if (newStatus == "Pending") setColorCode(3);
        else setColorCode(1);
        cout << newStatus << endl;
        resetColor();

        if (!refNum.empty()) {
            setColorCode(7);
            cout << "Reference Number: " << refNum << endl;
            resetColor();
        }

    }
    catch (sql::SQLException& e) {
        printError("Error updating payment status: " + string(e.what()));
    }
}

void displayPaymentManagementMenu(sql::Connection* con) {
    int choice;

    do {
        clearScreen();
        printHeader("PAYMENT MANAGEMENT", 4);

        setColorCode(3);
        cout << "Select option:\n";
        resetColor();

        setColorCode(7);
        cout << "1. View payment details\n";
        cout << "2. Update payment status\n";
        cout << "3. Process refund\n";
        cout << "4. Back to main payment menu\n";
        resetColor();

        cout << "Choice: ";
        choice = getChoice(1, 4);

        bool showPrompt = true; // Flag to control whether to show prompt

        switch (choice) {
        case 1:
            viewPaymentDetails(con);
            break;
        case 2: {
            cout << "Enter Guest ID (or 0 to cancel): ";
            int guestID;
            cin >> guestID;
            cin.ignore();
            if (guestID == 0) {
                showPrompt = false; // dont show prompt if user cancelled
                break;
            }
            updateGuestPaymentStatus(con, guestID);
            break;
        }
        case 3:
            processBookingRefund(con);
            showPrompt = false;
        case 4:
            return;
        }

        if (showPrompt && choice != 4) {
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
        }

    } while (true);
}

void viewPaymentDetails(sql::Connection* con) {
    clearScreen();
    printHeader("PAYMENT DETAILS", 4);

    try {
        // Query to get all payment details
        auto stmt = con->createStatement();
        auto rs = stmt->executeQuery(
            "SELECT g.GuestID, g.GuestName, g.HouseID, "
            "DATE_FORMAT(g.CheckIn, '%d-%m-%Y') as CheckIn, "
            "COALESCE(p.PaymentStatus, 'Not Paid') as PaymentStatus, "
            "CASE WHEN p.PaymentStatus = 'Paid' THEN COALESCE(p.BookingFee, 0) ELSE 0 END as BookingFee, "
            "COALESCE(p.BookingRefund, 0) as BookingRefund, "
            "DATE_FORMAT(p.PaymentDate, '%d-%m-%Y') as PaymentDate, "
            "p.ReferenceNumber "
            "FROM guest g "
            "LEFT JOIN payment p ON g.GuestID = p.GuestID "
            "ORDER BY g.GuestID");

        setColorCode(3);
        cout << left << setw(8) << "Guest ID"
            << setw(20) << "Guest Name"
            << setw(10) << "House"
            << setw(12) << "Check-in"
            << setw(12) << "Status"
            << setw(12) << "Fee (RM)"
            << setw(12) << "Refund (RM)"
            << setw(15) << "Payment Date" << endl;
        cout << string(101, '-') << endl;
        resetColor();

        double totalFees = 0;
        double totalRefunds = 0;
        int paidCount = 0;
        int pendingCount = 0;
        int cancelledCount = 0;
        int refundedCount = 0;

        while (rs->next()) {
            int guestID = rs->getInt("GuestID");
            string guestName = rs->getString("GuestName");
            int houseID = rs->getInt("HouseID");
            string checkIn = rs->getString("CheckIn");
            string status = rs->getString("PaymentStatus");
            double fee = rs->getDouble("BookingFee");
            double refund = rs->getDouble("BookingRefund");
            string paymentDate = rs->getString("PaymentDate");

            string houseName = "H" + to_string(houseID);

            setColorCode(7);
            cout << left << setw(8) << guestID
                << setw(20) << guestName.substr(0, 19);

            // Color code house based on type
            setColorCode(6);
            cout << setw(10) << houseName;
            resetColor();

            setColorCode(7);
            cout << setw(12) << checkIn;

            // Color code status 
            if (status == "Paid") setColorCode(2);
            else if (status == "Pending") setColorCode(3);
            else if (status == "Cancelled" || status == "Refunded") setColorCode(1);
            else setColorCode(7);

            cout << setw(12) << status;
            resetColor();

            setColorCode(7);
            cout << setw(12) << fixed << setprecision(2) << fee
                << setw(12) << fixed << setprecision(2) << refund
                << setw(15) << paymentDate << endl;
            resetColor();

            // Count by status
            if (status == "Paid") {
                totalFees += fee;
                paidCount++;
            }
            else if (status == "Pending") {
                pendingCount++;
            }
            else if (status == "Cancelled") {
                cancelledCount++;
            }
            else if (status == "Refunded") {
                refundedCount++;
                totalRefunds += refund;
            }
            else { // Not Paid
                pendingCount++;
            }
        }

        setColorCode(3);
        cout << string(101, '=') << endl;
        cout << "PAYMENT SUMMARY:\n";
        resetColor();

        setColorCode(7);
        cout << "Total PAID Guests: " << paidCount << endl;
        cout << "Total PENDING Guests: " << pendingCount << endl;
        cout << "Total CANCELLED Guests: " << cancelledCount << endl;
        cout << "Total REFUNDED Guests: " << refundedCount << endl;
        cout << string(40, '-') << endl;

        setColorCode(2);
        cout << "Total PAID Booking Fees: RM " << fixed << setprecision(2) << totalFees << endl;
        resetColor();

    }
    catch (sql::SQLException& e) {
        printError("Error: " + string(e.what()));
    }
}

/*GUEST MANAGEMENT  */

void registerGuest(sql::Connection* con) {
    clearScreen();
    printHeader("REGISTER NEW GUEST", 2);

    string name, phone, plate, ic;

    // Guest Name - allow any input
    cout << "Guest Name: ";
    setColorCode(7);
    getline(cin, name);
    resetColor();

    // IC Number digits only
    bool validIC = false;
    while (!validIC) {
        cout << "IC Number: ";
        setColorCode(7);
        getline(cin, ic);
        resetColor();

        // Check if IC is all digits
        validIC = true;
        for (char c : ic) {
            if (!isdigit(c)) {
                validIC = false;
                break;
            }
        }

        // Check length (typical IC length is 12 digits)
        if (validIC && (ic.length() != 12)) {
            printWarning("IC Number must be 12 digits.");
            validIC = false;
        }

        if (!validIC) {
            printError("Invalid IC Number. Please enter numbers only 12 digits.");
        }
    }

    // Phone Number digits only
    bool validPhone = false;
    while (!validPhone) {
        cout << "Phone Number: ";
        setColorCode(7);
        getline(cin, phone);
        resetColor();

        // Check if phone is all digits
        validPhone = true;
        for (char c : phone) {
            if (!isdigit(c)) {
                validPhone = false;
                break;
            }
        }

        // Check length (minimum 9 digits, maximum 15 digits)
        if (validPhone && (phone.length() < 9 || phone.length() > 15)) {
            printWarning("Phone number should be 9 to 15 digits.");
            validPhone = false;
        }

        if (!validPhone) {
            printError("Invalid Phone Number. Please enter numbers only 9-15 digits.");
        }
    }

    // Car Plate - allow any input (can include letters and numbers)
    cout << "Car Plate: ";
    setColorCode(7);
    getline(cin, plate);
    resetColor();

    setColorCode(3);
    cout << "\nSELECT HOUSE:\n";
    cout << string(30, '-') << endl;
    resetColor();

    for (int i = 0; i < HOUSE_COUNT; i++) {
        setColorCode(6);
        cout << i + 1 << ". " << houses[i] << "\n";
        resetColor();

        setColorCode(7);
        cout << "   Type: " << HOUSE_TYPES[i] << "\n";
        cout << "   Features: " << houseFeatures[i] << "\n";
        setColorCode(2);
        cout << "   Booking Fee: RM " << fixed << setprecision(2) << BOOKING_FEES[i] << "\n\n";
        resetColor();
    }

    setColorCode(3);
    cout << HOUSE_COUNT + 1 << ". Cancel Registration\n";
    resetColor();

    int houseChoice = getChoice(1, HOUSE_COUNT + 1);

    if (houseChoice == HOUSE_COUNT + 1) {
        printWarning("Registration cancelled.");
        return;
    }

    double houseFee = BOOKING_FEES[houseChoice - 1];

    string in = getCurrentDate();
    cout << "\nCheck-in Date (DD-MM-YYYY) [" << in << "]: ";
    string tempIn;
    setColorCode(7);
    getline(cin, tempIn);
    resetColor();

    if (!tempIn.empty()) {
        bool validDate = true;
        if (tempIn.length() != 10) {
            validDate = false;
        }
        else if (tempIn[2] != '-' || tempIn[5] != '-') {
            validDate = false;
        }
        else {
            // Check if all parts are digits
            for (int i = 0; i < 10; i++) {
                if (i == 2 || i == 5) continue; 
                if (!isdigit(tempIn[i])) {
                    validDate = false;
                    break;
                }
            }
        }

        if (validDate) {
            in = tempIn;
        }
        else {
            printWarning("Invalid date format. Using today date instead.");
        }
    }

    setColorCode(3);
    cout << "\nSelect Stay Duration (nights):\n";
    cout << string(30, '-') << endl;
    resetColor();

    setColorCode(7);
    cout << "1. 1 night\n2. 2 nights\n3. 3 nights\n4. 4 nights\n5. 5 nights\n";
    cout << "6. 6 nights\n7. 7 nights\n8. 14 nights\n9. 30 nights\n";
    cout << "10. Custom duration\n";
    cout << "11. Cancel\n";
    resetColor();

    int durationChoice = getChoice(1, 11);

    if (durationChoice == 11) {
        printWarning("Registration cancelled.");
        return;
    }

    int nights;
    switch (durationChoice) {
    case 1: nights = 1; break;
    case 2: nights = 2; break;
    case 3: nights = 3; break;
    case 4: nights = 4; break;
    case 5: nights = 5; break;
    case 6: nights = 6; break;
    case 7: nights = 7; break;
    case 8: nights = 14; break;
    case 9: nights = 30; break;
    case 10:
        //custom nights input
        bool validNights = false;
        while (!validNights) {
            cout << "Enter custom number of nights: ";
            string nightsInput;
            getline(cin, nightsInput);

            //input is all digits
            validNights = true;
            for (char c : nightsInput) {
                if (!isdigit(c)) {
                    validNights = false;
                    break;
                }
            }

            if (validNights) {
                nights = stoi(nightsInput);
                if (nights < 1) {
                    printError("Number of nights must be at least 1.");
                    validNights = false;
                }
                else if (nights > 365) {
                    printError("Number of nights cannot exceed 365.");
                    validNights = false;
                }
            }
            else {
                printError("Invalid input. Please enter a number.");
            }
        }
        break;
    }

    string out = addDaysToDate(in, nights);

    if (!isHouseAvailable(con, houseChoice, in, out)) {
        printError(houses[houseChoice - 1] + " is already occupied during the selected dates!");
        printError("Please select different dates or choose another house.");
        cout << "\nPress Enter to continue...";
        cin.get();
        return;
    }

    setColorCode(6);
    cout << "\nBOOKING SUMMARY:\n";
    cout << string(30, '-') << endl;
    resetColor();

    setColorCode(7);
    cout << "Check-in: " << in << endl;
    cout << "Stay Duration: " << nights << " nights\n";
    cout << "Check-out: " << out << endl;
    setColorCode(2);
    cout << "Booking Fee: RM " << fixed << setprecision(2) << houseFee << endl;
    resetColor();

    setColorCode(3);
    cout << "\nDo you want to pay booking fee now?\n";
    resetColor();

    setColorCode(7);
    cout << "1. Yes, pay now\n";
    cout << "2. No, pay later\n";
    cout << "3. Cancel registration\n";
    resetColor();

    cout << "Choice: ";
    int paymentChoice = getChoice(1, 3);

    if (paymentChoice == 3) {
        printWarning("Registration cancelled.");
        return;
    }

    string paymentStatus = (paymentChoice == 1) ? "Paid" : "Pending";
    string referenceNumber = "";

    if (paymentChoice == 1) {
        generateReferenceNumber(referenceNumber);
    }

    cout << "\nConfirm registration? (1=Yes, 2=No): ";
    int confirm = getChoice(1, 2);

    if (confirm != 1) {
        printWarning("Registration cancelled.");
        return;
    }

    try {
        auto ps = con->prepareStatement(
            "INSERT INTO guest (GuestName, ICNumber, PhoneNo, CarPlate, HouseID, CheckIn, CheckOut, StayDays) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
        ps->setString(1, name);
        ps->setString(2, ic);
        ps->setString(3, phone);
        ps->setString(4, plate);
        ps->setInt(5, houseChoice);
        ps->setString(6, convertDate(in));
        ps->setString(7, convertDate(out));
        ps->setInt(8, nights);
        ps->execute();

        auto rs = con->createStatement()->executeQuery("SELECT LAST_INSERT_ID() AS id");
        rs->next();
        int guestID = rs->getInt("id");

        if (paymentChoice == 1) {
            insertPaymentRecord(con, guestID, houseFee, "Paid", referenceNumber);
        }

        printSuccess("Guest registered successfully!\n");

        setColorCode(6);
        cout << "+==========================================================+\n";
        cout << "|                   REGISTRATION SUMMARY                   |\n";
        cout << "+==========================================================+\n";
        resetColor();

        setColorCode(7);
        cout << "Guest ID: " << guestID << endl;
        cout << "Guest Name: " << name << endl;
        cout << "IC Number: " << ic << endl;
        cout << "Phone Number: " << phone << endl;
        cout << "Car Plate: " << plate << endl;
        cout << "House: " << houses[houseChoice - 1] << endl;
        cout << "Type: " << HOUSE_TYPES[houseChoice - 1] << endl;
        cout << "Features: " << houseFeatures[houseChoice - 1] << endl;
        cout << "Check-in: " << in << endl;
        cout << "Check-out: " << out << endl;
        cout << "Stay Duration: " << nights << " nights\n";
        setColorCode(2);
        cout << "Booking Fee: RM " << fixed << setprecision(2) << houseFee << endl;
        resetColor();

        cout << "Payment Status: ";
        if (paymentStatus == "Paid") setColorCode(2);
        else setColorCode(3);
        cout << paymentStatus << endl;
        resetColor();

        if (paymentChoice == 1) {
            setColorCode(7);
            cout << "Reference Number: " << referenceNumber << endl;
            cout << "Payment Date: " << getCurrentDate() << endl;
            resetColor();
        }

        setColorCode(6);
        cout << string(60, '=') << endl;
        resetColor();

        cout << "\n1. Register another guest\n";
        cout << "2. Back to Admin Menu\n";
        cout << "Choice: ";
        int nextChoice = getChoice(1, 2);

        if (nextChoice == 1) {
            registerGuest(con);
        }

    }
    catch (sql::SQLException& e) {
        printError("Registration failed: " + string(e.what()));
    }
}

void updateGuestRecord(sql::Connection* con, int guestID) {
    clearScreen();
    printHeader("UPDATE GUEST RECORD", 4);

    try {
        auto ps = con->prepareStatement(
            "SELECT GuestName, ICNumber, PhoneNo, CarPlate, HouseID, "
            "DATE_FORMAT(CheckIn, '%d-%m-%Y') as CheckIn, "
            "DATE_FORMAT(CheckOut, '%d-%m-%Y') as CheckOut "
            "FROM guest WHERE GuestID = ?");
        ps->setInt(1, guestID);
        auto rs = ps->executeQuery();

        if (!rs->next()) {
            printError("Guest ID not found.\n");
            return;
        }

        string currentName = rs->getString("GuestName");
        string currentIC = rs->getString("ICNumber");
        string currentPhone = rs->getString("PhoneNo");
        string currentPlate = rs->getString("CarPlate");
        int currentHouseID = rs->getInt("HouseID");
        string currentCheckIn = rs->getString("CheckIn");
        string currentCheckOut = rs->getString("CheckOut");

        setColorCode(6);
        cout << "\nCURRENT INFORMATION:\n";
        cout << string(30, '-') << endl;
        resetColor();

        setColorCode(7);
        cout << "1. Name: " << currentName << endl;
        cout << "2. IC Number: " << currentIC << endl;
        cout << "3. Phone: " << currentPhone << endl;
        cout << "4. Car Plate: " << currentPlate << endl;
        cout << "5. House: " << houses[currentHouseID - 1] << endl;
        cout << "6. Check-in: " << currentCheckIn << endl;
        cout << "7. Check-out: " << currentCheckOut << endl;

        setColorCode(3);
        cout << "\nWhat would you like to update?\n";
        resetColor();

        setColorCode(7);
        cout << "1. Guest Name\n";
        cout << "2. IC Number\n";
        cout << "3. Phone Number\n";
        cout << "4. Car Plate\n";
        cout << "5. House (Note: Changing house requires availability check)\n";
        cout << "6. Dates (Check-in/Check-out)\n";
        cout << "7. Cancel\n";
        resetColor();

        cout << "Choice: ";
        int choice = getChoice(1, 7);

        if (choice == 7) {
            printWarning("Update cancelled.\n");
            return;
        }

        string newName = currentName;
        string newIC = currentIC;
        string newPhone = currentPhone;
        string newPlate = currentPlate;
        int newHouseID = currentHouseID;
        string newCheckIn = currentCheckIn;
        string newCheckOut = currentCheckOut;

        switch (choice) {
        case 1:
            cout << "Enter new guest name: ";
            setColorCode(7);
            getline(cin, newName);
            resetColor();
            break;
        case 2:
            cout << "Enter new IC number: ";
            setColorCode(7);
            getline(cin, newIC);
            resetColor();
            break;
        case 3:
            cout << "Enter new phone number: ";
            setColorCode(7);
            getline(cin, newPhone);
            resetColor();
            break;
        case 4:
            cout << "Enter new car plate: ";
            setColorCode(7);
            getline(cin, newPlate);
            resetColor();
            break;
        case 5: {
            setColorCode(3);
            cout << "\nSelect new house:\n";
            resetColor();

            for (int i = 0; i < HOUSE_COUNT; i++) {
                setColorCode(6);
                cout << i + 1 << ". " << houses[i] << endl;
                resetColor();
            }
            newHouseID = getChoice(1, HOUSE_COUNT);

            if (!isHouseAvailable(con, newHouseID, currentCheckIn, currentCheckOut)) {
                printError(houses[newHouseID - 1] + " is occupied during the selected dates!");
                return;
            }
            break;
        }
        case 6: {
            cout << "Enter new check-in date (DD-MM-YYYY): ";
            setColorCode(7);
            getline(cin, newCheckIn);
            resetColor();

            cout << "Enter new check-out date (DD-MM-YYYY): ";
            setColorCode(7);
            getline(cin, newCheckOut);
            resetColor();

            if (!isHouseAvailable(con, currentHouseID, newCheckIn, newCheckOut)) {
                printError(houses[currentHouseID - 1] + " is occupied during the new dates!");
                return;
            }
            break;
        }
        }

        cout << "\nConfirm update? (1=Yes, 2=No): ";
        int confirm = getChoice(1, 2);

        if (confirm != 1) {
            printWarning("Update cancelled.\n");
            return;
        }

        auto updatePs = con->prepareStatement(
            "UPDATE guest SET GuestName = ?, ICNumber = ?, PhoneNo = ?, CarPlate = ?, "
            "HouseID = ?, CheckIn = ?, CheckOut = ? WHERE GuestID = ?");
        updatePs->setString(1, newName);
        updatePs->setString(2, newIC);
        updatePs->setString(3, newPhone);
        updatePs->setString(4, newPlate);
        updatePs->setInt(5, newHouseID);
        updatePs->setString(6, convertDate(newCheckIn));
        updatePs->setString(7, convertDate(newCheckOut));
        updatePs->setInt(8, guestID);
        updatePs->execute();

        printSuccess("Guest record updated successfully!\n");

        setColorCode(7);
        cout << "Guest ID: " << guestID << " - " << newName << endl;

        cout << "\n1. Update another field for this guest\n";
        cout << "2. Back to Update Menu\n";
        cout << "Choice: ";
        int nextChoice = getChoice(1, 2);

        if (nextChoice == 1) {
            updateGuestRecord(con, guestID);
        }

    }
    catch (sql::SQLException& e) {
        printError("Error updating guest: " + string(e.what()));
        cout << "\nPress Enter to continue...";
        cin.ignore();
        cin.get();
    }
}

void updateGuestInfo(sql::Connection* con) {
    clearScreen();
    printHeader("UPDATE GUEST INFORMATION", 4);

    try {
        auto stmt = con->createStatement();
        auto rs = stmt->executeQuery(
            "SELECT g.GuestID, g.GuestName, g.HouseID, "
            "DATE_FORMAT(g.CheckIn, '%d-%m-%Y') as CheckIn, "
            "DATE_FORMAT(g.CheckOut, '%d-%m-%Y') as CheckOut, "
            "COALESCE(p.PaymentStatus, 'Not Paid') as PaymentStatus "
            "FROM guest g "
            "LEFT JOIN payment p ON g.GuestID = p.GuestID "
            "ORDER BY g.CheckIn DESC");

        setColorCode(3);
        cout << left << setw(8) << "Guest ID"
            << setw(20) << "Guest Name"
            << setw(10) << "House"
            << setw(12) << "Check-in"
            << setw(12) << "Check-out"
            << setw(15) << "Payment Status" << endl;
        cout << string(77, '-') << endl;
        resetColor();

        bool hasGuests = false;
        while (rs->next()) {
            hasGuests = true;
            int houseID = rs->getInt("HouseID");
            string houseName = (houseID >= 1 && houseID <= HOUSE_COUNT) ?
                "H" + to_string(houseID) : "House " + to_string(houseID);

            setColorCode(7);
            cout << left << setw(8) << rs->getInt("GuestID")
                << setw(20) << rs->getString("GuestName")
                << setw(10) << houseName
                << setw(12) << rs->getString("CheckIn")
                << setw(12) << rs->getString("CheckOut");

            string status = rs->getString("PaymentStatus");
            if (status == "Paid") setColorCode(2);
            else if (status == "Pending" || status == "Not Paid") setColorCode(3);
            else setColorCode(1);

            cout << setw(15) << status << endl;
            resetColor();
        }

        if (!hasGuests) {
            printWarning("No guests found in the system.\n");
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            return;
        }

        cout << "\nEnter Guest ID to update (or 0 to cancel): ";
        int guestID;
        cin >> guestID;
        cin.ignore();

        if (guestID == 0) {
            printWarning("Operation cancelled.\n");
            return;
        }

        auto checkPs = con->prepareStatement(
            "SELECT COUNT(*) as count FROM guest WHERE GuestID = ?");
        checkPs->setInt(1, guestID);
        auto checkRs = checkPs->executeQuery();
        checkRs->next();

        if (checkRs->getInt("count") == 0) {
            printError("Guest ID not found.\n");
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            return;
        }

        setColorCode(3);
        cout << "\nWhat would you like to update for Guest ID " << guestID << "?\n";
        resetColor();

        setColorCode(7);
        cout << "1. Guest Information\n";
        cout << "2. Payment Status\n";
        cout << "3. Cancel\n";
        resetColor();

        cout << "Choice: ";
        int choice = getChoice(1, 3);

        switch (choice) {
        case 1:
            updateGuestRecord(con, guestID);
            break;
        case 2:
            updateGuestPaymentStatus(con, guestID);
            break;
        case 3:
            printWarning("Operation cancelled.\n");
            break;
        }

        cout << "\n1. Update another guest\n";
        cout << "2. Back to Admin Menu\n";
        cout << "Choice: ";
        int nextChoice = getChoice(1, 2);

        if (nextChoice == 1) {
            updateGuestInfo(con);
        }

    }
    catch (sql::SQLException& e) {
        printError("Error: " + string(e.what()));
        cout << "\nPress Enter to continue...";
        cin.ignore();
        cin.get();
    }
}

void manageBookingPayments(sql::Connection* con) {
    displayPaymentManagementMenu(con);
}

void processBookingRefund(sql::Connection* con) {
    int choice;

    do {
        clearScreen();
        printHeader("PROCESS BOOKING REFUND", 4);

        try {
            auto stmt = con->createStatement();
            auto rs = stmt->executeQuery(
                "SELECT g.GuestID, g.GuestName, g.HouseID, "
                "DATE_FORMAT(g.CheckIn, '%d-%m-%Y') as CheckIn, "
                "p.PaymentStatus, "
                "p.BookingRefund, p.ReferenceNumber "
                "FROM guest g "
                "JOIN payment p ON g.GuestID = p.GuestID "
                "WHERE p.PaymentStatus = 'Cancelled' "
                "AND (p.BookingRefund = 0 OR p.BookingRefund IS NULL) "
                "ORDER BY g.CheckIn");

            setColorCode(3);
            cout << "Guests with cancelled bookings:\n";
            cout << string(60, '-') << endl;
            resetColor();

            bool hasEligible = false;
            vector<int> eligibleGuestIDs;

            while (rs->next()) {
                hasEligible = true;
                int guestID = rs->getInt("GuestID");
                eligibleGuestIDs.push_back(guestID);

                setColorCode(6);
                cout << "Guest ID: " << guestID << endl;
                resetColor();

                setColorCode(7);
                cout << "Name: " << rs->getString("GuestName") << endl;
                cout << "House: " << houses[rs->getInt("HouseID") - 1] << endl;
                cout << "Check-in: " << rs->getString("CheckIn") << endl;
                
                // Get original booking fee from house type
                int houseID = rs->getInt("HouseID");
                double originalFee = BOOKING_FEES[houseID - 1];
                cout << "Original Booking Fee: RM " << fixed << setprecision(2) << originalFee << endl;
                
                setColorCode(1);
                cout << "Status: " << rs->getString("PaymentStatus") << endl;
                resetColor();

                setColorCode(3);
                cout << string(40, '-') << endl;
                resetColor();
            }

            if (!hasEligible) {
                printInfo("No guests eligible for refund at this time.\n");
                cout << "\nOptions:\n";
                setColorCode(7);
                cout << "1. Try again\n";
                cout << "2. Go back to Payment Menu\n";
                resetColor();

                cout << "Choice: ";
                int retryChoice = getChoice(1, 2);

                if (retryChoice == 2) {
                    return; // Go back to payment menu
                }
                continue;
            }

            setColorCode(3);
            cout << "\nEnter Guest ID to process refund (or 0 to go back): ";
            resetColor();

            int guestID;
            cin >> guestID;
            cin.ignore();

            if (guestID == 0) {
                return;
            }

            // Find the guest in list
            bool found = false;
            for (int id : eligibleGuestIDs) {
                if (id == guestID) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                printError("Guest ID " + to_string(guestID) + " is not eligible for refund.");
                cout << "\nPress Enter to continue...";
                cin.ignore();
                cin.get();
                continue;
            }

            //guest details
            auto guestPs = con->prepareStatement(
                "SELECT g.GuestName, g.HouseID, g.CheckIn "
                "FROM guest g "
                "JOIN payment p ON g.GuestID = p.GuestID "
                "WHERE g.GuestID = ? AND p.PaymentStatus = 'Cancelled'");
            guestPs->setInt(1, guestID);
            auto guestRs = guestPs->executeQuery();

            if (!guestRs->next()) {
                printError("Guest details not found or not cancelled.");
                continue;
            }

            string guestName = guestRs->getString("GuestName");
            int houseID = guestRs->getInt("HouseID");
            string checkIn = guestRs->getString("CheckIn");
            double bookingFee = BOOKING_FEES[houseID - 1];

            // Display guest info
            clearScreen();
            printHeader("PROCESS REFUND", 4);

            setColorCode(6);
            cout << "Guest: " << guestName << " (ID: " << guestID << ")\n";
            cout << "House: " << houses[houseID - 1] << "\n";
            cout << "Check-in Date: " << checkIn << endl;
            cout << "Original Booking Fee: RM " << fixed << setprecision(2) << bookingFee << endl;
            cout << string(50, '-') << endl;
            resetColor();

            // Refund system
            setColorCode(3);
            cout << "\nSELECT REFUND OPTION:\n";
            resetColor();

            setColorCode(7);
            cout << "1. Full Refund (RM " << fixed << setprecision(2) << bookingFee << ")\n";
            cout << "2. Custom Refund Amount\n";
            cout << "3. No Refund\n";
            resetColor();

            cout << "Choice [1-3]: ";
            int refundChoice = getChoice(1, 3);

            double refundAmount = 0.0;

            if (refundChoice == 1) {
                refundAmount = bookingFee;
            }
            else if (refundChoice == 2) {
                cout << "\nEnter custom refund amount (RM) [0 - " << fixed << setprecision(2) << bookingFee << "]: ";
                cin >> refundAmount;
                cin.ignore();
                
                if (refundAmount < 0 || refundAmount > bookingFee) {
                    printError("Invalid amount! Must be between 0 and " + to_string(bookingFee));
                    refundAmount = 0.0;
                }
            }
            else {
                refundAmount = 0.0;
            }

            // Process refund
            clearScreen();
            printHeader("CONFIRM REFUND", 4);

            if (refundAmount > 0) {
                setColorCode(6);
                cout << "REFUND SUMMARY:\n";
                cout << string(30, '-') << endl;
                resetColor();

                setColorCode(7);
                cout << "Guest: " << guestName << " (ID: " << guestID << ")\n";
                cout << "Original Fee: RM " << fixed << setprecision(2) << bookingFee << endl;
                setColorCode(2);
                cout << "Refund Amount: RM " << fixed << setprecision(2) << refundAmount << endl;
                resetColor();

                cout << "\nConfirm processing this refund? (1=Yes, 2=No): ";
                int confirm = getChoice(1, 2);

                if (confirm == 1) {
                    // Update payment record with refund
                    auto updatePs = con->prepareStatement(
                        "UPDATE payment SET BookingRefund = ?, PaymentStatus = 'Refunded' "
                        "WHERE GuestID = ?");
                    updatePs->setDouble(1, refundAmount);
                    updatePs->setInt(2, guestID);
                    updatePs->execute();

                    printSuccess("\nRefund processed successfully!");
                    cout << "Refund Amount: RM " << fixed << setprecision(2) << refundAmount << endl;
                    cout << "Payment Status updated to: Refunded\n";
                }
                else {
                    printWarning("Refund cancelled.");
                }
            }
            else {
                setColorCode(3);
                cout << "No refund will be issued for this guest.\n";
                resetColor();
            }

            cout << "\n1. Process another refund\n";
            cout << "2. Back to Payment Menu\n";
            cout << "Choice: ";
            int nextChoice = getChoice(1, 2);

            if (nextChoice == 2) {
                return;
            }

        }
        catch (sql::SQLException& e) {
            printError("Error: " + string(e.what()));
            cout << "\nPress Enter to try again...";
            cin.ignore();
            cin.get();
        }

    } while (true);
}

void deleteGuest(sql::Connection* con) {
    clearScreen();
    printHeader("DELETE GUEST RECORD", 4);

    try {
        auto stmt = con->createStatement();
        auto rs = stmt->executeQuery(
            "SELECT g.GuestID, g.GuestName, g.HouseID, "
            "DATE_FORMAT(g.CheckIn, '%d-%m-%Y') as CheckIn, "
            "DATE_FORMAT(g.CheckOut, '%d-%m-%Y') as CheckOut, "
            "g.StayDays, "
            "COALESCE(p.PaymentStatus, 'Not Paid') as PaymentStatus, "
            "p.BookingFee, p.BookingRefund "
            "FROM guest g "
            "LEFT JOIN payment p ON g.GuestID = p.GuestID "
            "ORDER BY g.CheckIn DESC, g.GuestID DESC");

        setColorCode(3);
        cout << left << setw(8) << "Guest ID"
            << setw(20) << "Guest Name"
            << setw(10) << "House"
            << setw(12) << "Check-in"
            << setw(12) << "Check-out"
            << setw(8) << "Nights"
            << setw(15) << "Payment Status" << endl;
        cout << string(85, '-') << endl;
        resetColor();

        bool hasGuests = false;
        while (rs->next()) {
            hasGuests = true;
            int houseID = rs->getInt("HouseID");
            string houseName = (houseID >= 1 && houseID <= HOUSE_COUNT) ?
                "H" + to_string(houseID) : "House " + to_string(houseID);

            setColorCode(7);
            cout << left << setw(8) << rs->getInt("GuestID")
                << setw(20) << rs->getString("GuestName")
                << setw(10) << houseName
                << setw(12) << rs->getString("CheckIn")
                << setw(12) << rs->getString("CheckOut")
                << setw(8) << rs->getInt("StayDays");

            string status = rs->getString("PaymentStatus");
            if (status == "Paid") setColorCode(2);
            else if (status == "Pending" || status == "Not Paid") setColorCode(3);
            else setColorCode(1);

            cout << setw(15) << status << endl;
            resetColor();
        }

        if (!hasGuests) {
            printWarning("No guests found in the system.\n");
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            return;
        }

        cout << "\nEnter Guest ID to delete (or 0 to cancel): ";
        int guestID;
        cin >> guestID;
        cin.ignore();

        if (guestID == 0) {
            printWarning("Operation cancelled.\n");
            return;
        }

        auto checkStmt = con->prepareStatement(
            "SELECT g.GuestName, g.HouseID, "
            "DATE_FORMAT(g.CheckIn, '%d-%m-%Y') as CheckIn, "
            "DATE_FORMAT(g.CheckOut, '%d-%m-%Y') as CheckOut, "
            "p.PaymentStatus, p.BookingFee, p.BookingRefund, "
            "p.ReferenceNumber "
            "FROM guest g "
            "LEFT JOIN payment p ON g.GuestID = p.GuestID "
            "WHERE g.GuestID = ?");
        checkStmt->setInt(1, guestID);
        auto checkRs = checkStmt->executeQuery();

        if (!checkRs->next()) {
            printError("Guest ID " + to_string(guestID) + " not found.");
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            return;
        }

        string guestName = checkRs->getString("GuestName");
        int houseID = checkRs->getInt("HouseID");
        string checkIn = checkRs->getString("CheckIn");
        string checkOut = checkRs->getString("CheckOut");
        string paymentStatus = checkRs->getString("PaymentStatus");
        double bookingFee = checkRs->getDouble("BookingFee");
        double bookingRefund = checkRs->getDouble("BookingRefund");
        string referenceNumber = checkRs->getString("ReferenceNumber");

        setColorCode(6);
        cout << "\nGUEST DETAILS TO DELETE:\n";
        cout << string(30, '-') << endl;
        resetColor();

        setColorCode(7);
        cout << "Guest ID: " << guestID << endl;
        cout << "Name: " << guestName << endl;
        cout << "House: " << houses[houseID - 1] << endl;
        cout << "Check-in: " << checkIn << endl;
        cout << "Check-out: " << checkOut << endl;

        if (!paymentStatus.empty() && paymentStatus != "NULL") {
            cout << "Payment Status: ";
            if (paymentStatus == "Paid") setColorCode(2);
            else if (paymentStatus == "Pending") setColorCode(3);
            else setColorCode(1);
            cout << paymentStatus << endl;
            resetColor();

            cout << "Booking Fee: RM " << fixed << setprecision(2) << bookingFee << endl;
            if (bookingRefund > 0) {
                setColorCode(1);
                cout << "Booking Refund: RM " << fixed << setprecision(2) << bookingRefund << endl;
                resetColor();
            }
            if (!referenceNumber.empty()) {
                cout << "Reference Number: " << referenceNumber << endl;
            }
        }

        printWarning("\nWARNING: This will delete all records for this guest!");
        printWarning("Including energy usage, personal appliances, and payment records.\n");

        cout << "\nAre you sure you want to delete? (1=Yes, 2=No): ";
        int confirm = getChoice(1, 2);

        if (confirm != 1) {
            printWarning("Deletion cancelled.\n");
            return;
        }

        auto deleteStmt = con->prepareStatement(
            "DELETE FROM guest WHERE GuestID = ?");
        deleteStmt->setInt(1, guestID);
        int rowsAffected = deleteStmt->executeUpdate();

        if (rowsAffected > 0) {
            printSuccess("Guest record deleted successfully!\n");
            setColorCode(7);
            cout << "Guest ID: " << guestID << " - " << guestName << endl;
            cout << "All related records have been removed.\n";
            resetColor();
        }
        else {
            printError("Failed to delete guest record.\n");
        }

        cout << "\n1. Delete another guest\n";
        cout << "2. Back to Admin Menu\n";
        cout << "Choice: ";
        int choice = getChoice(1, 2);

        if (choice == 1) {
            deleteGuest(con);
        }

    }
    catch (sql::SQLException& e) {
        printError("Error deleting guest: " + string(e.what()));
        cout << "\nPress Enter to continue...";
        cin.ignore();
        cin.get();
    }
}

/*ENERGY COMPARISON FUNCTIONS */

void compareWithTNBPerHouse(sql::Connection* con) {
    clearScreen();
    printHeader("COMPARE TNB BILL - PER HOUSE", 4);

    setColorCode(3);
    cout << "\nSelect House to compare TNB bill:\n";
    resetColor();

    for (int i = 0; i < HOUSE_COUNT; i++) {
        setColorCode(6);
        cout << i + 1 << ". " << houses[i] << "\n";
        resetColor();

        setColorCode(7);
        cout << "   Features: " << houseFeatures[i] << "\n\n";
        resetColor();
    }

    setColorCode(3);
    cout << HOUSE_COUNT + 1 << ". Compare ALL Houses\n";
    cout << HOUSE_COUNT + 2 << ". Cancel\n";
    resetColor();

    int houseChoice = getChoice(1, HOUSE_COUNT + 2);

    if (houseChoice == HOUSE_COUNT + 2) {
        return;
    }

    string monthYear;
    cout << "\nEnter month and year (MM-YYYY): ";
    setColorCode(7);
    getline(cin, monthYear);
    resetColor();

    cout << "Enter TNB bill amount for ";
    if (houseChoice <= HOUSE_COUNT) {
        cout << houses[houseChoice - 1] << ": RM ";
    }
    else {
        cout << "ALL houses: RM ";
    }
    double tnbBill;
    cin >> tnbBill;
    cin.ignore();

    try {
        if (houseChoice <= HOUSE_COUNT) {
            auto ps = con->prepareStatement(
                "SELECT SUM(au.EnergyKWh) as SystemEnergy, "
                "SUM(au.EnergyKWh * ?) as SystemCost "
                "FROM appliance_usage au "
                "JOIN guest g ON au.GuestID = g.GuestID "
                "WHERE g.HouseID = ? AND DATE_FORMAT(au.UsageDate, '%m-%Y') = ?");
            ps->setDouble(1, TNB_RATE);
            ps->setInt(2, houseChoice);
            ps->setString(3, monthYear);
            auto rs = ps->executeQuery();

            if (rs->next()) {
                double systemEnergy = rs->getDouble("SystemEnergy");
                double systemCost = rs->getDouble("SystemCost");

                setColorCode(6);
                cout << "\n+==========================================================+\n";
                cout << "|         TNB BILL COMPARISON FOR " << setw(19) << left << monthYear << "|\n";
                cout << "|               " << setw(40) << left << houses[houseChoice - 1] << "|\n";
                cout << "+==========================================================+\n\n";
                resetColor();

                setColorCode(7);
                cout << "SYSTEM CALCULATION:\n";
                cout << "Total Energy: " << fixed << setprecision(2) << systemEnergy << " kWh\n";
                cout << "Calculated Cost: RM " << systemCost << " (@" << TNB_RATE << "/kWh)\n\n";

                cout << "ACTUAL TNB BILL:\n";
                cout << "Amount: RM " << tnbBill << "\n\n";

                cout << "COMPARISON:\n";
                double difference = systemCost - tnbBill;
                double percentage = (difference / tnbBill) * 100;

                if (difference > 0) {
                    setColorCode(3);
                    cout << "System calculation is RM " << fixed << setprecision(2) << difference
                        << " HIGHER (" << fixed << setprecision(1) << percentage << "%)\n";
                    setColorCode(7);
                    cout << "Reasons:\n";
                    cout << "- You're entering data by hand\n";
                    cout << "- You might have forgotten to log some appliances\n";
                    cout << "- Your time estimates might not match reality exactly\n";
                }
                else if (difference < 0) {
                    setColorCode(2);
                    cout << "System calculation is RM " << fixed << setprecision(2) << abs(difference)
                        << " LOWER (" << fixed << setprecision(1) << abs(percentage) << "%)\n";
                    cout << "Nice. Your energy usage looks good\n";
                }
                else {
                    setColorCode(2);
                    cout << "PERFECT\n";
                }
            }
            else {
                printError("No energy usage data found for " + houses[houseChoice - 1] + " in " + monthYear);
            }
        }
        else {
            auto ps = con->prepareStatement(
                "SELECT SUM(au.EnergyKWh) as SystemEnergy, "
                "SUM(au.EnergyKWh * ?) as SystemCost "
                "FROM appliance_usage au "
                "WHERE DATE_FORMAT(au.UsageDate, '%m-%Y') = ?");
            ps->setDouble(1, TNB_RATE);
            ps->setString(2, monthYear);
            auto rs = ps->executeQuery();

            if (rs->next()) {
                double systemEnergy = rs->getDouble("SystemEnergy");
                double systemCost = rs->getDouble("SystemCost");

                setColorCode(6);
                cout << "\n+==========================================================+\n";
                cout << "|         TNB BILL COMPARISON FOR " << setw(19) << left << monthYear << "|\n";
                cout << "|                     ALL 5 HOUSES                          |\n";
                cout << "+==========================================================+\n\n";
                resetColor();

                setColorCode(3);
                cout << "ENERGY USAGE BY HOUSE:\n";
                cout << string(30, '=') << endl;
                resetColor();

                auto housePs = con->prepareStatement(
                    "SELECT g.HouseID, SUM(au.EnergyKWh) as HouseEnergy, "
                    "SUM(au.EnergyKWh * ?) as HouseCost "
                    "FROM appliance_usage au "
                    "JOIN guest g ON au.GuestID = g.GuestID "
                    "WHERE DATE_FORMAT(au.UsageDate, '%m-%Y') = ? "
                    "GROUP BY g.HouseID "
                    "ORDER BY g.HouseID");
                housePs->setDouble(1, TNB_RATE);
                housePs->setString(2, monthYear);
                auto houseRs = housePs->executeQuery();

                while (houseRs->next()) {
                    int houseID = houseRs->getInt("HouseID");
                    double houseEnergy = houseRs->getDouble("HouseEnergy");
                    double houseCost = houseRs->getDouble("HouseCost");

                    setColorCode(6);
                    cout << houses[houseID - 1] << ":\n";
                    resetColor();

                    setColorCode(7);
                    cout << "  Energy: " << fixed << setprecision(2) << houseEnergy << " kWh\n";
                    cout << "  Cost: RM " << fixed << setprecision(2) << houseCost << "\n\n";
                }

                setColorCode(7);
                cout << "SYSTEM TOTAL CALCULATION:\n";
                cout << "Total Energy: " << fixed << setprecision(2) << systemEnergy << " kWh\n";
                cout << "Calculated Cost: RM " << systemCost << " (@" << TNB_RATE << "/kWh)\n\n";

                cout << "ACTUAL TNB BILL (ALL HOUSES):\n";
                cout << "Amount: RM " << tnbBill << "\n\n";

                cout << "COMPARISON:\n";
                double difference = systemCost - tnbBill;
                double percentage = (difference / tnbBill) * 100;

                if (difference > 0) {
                    setColorCode(3);
                    cout << "System calculation is RM " << fixed << setprecision(2) << difference
                        << " HIGHER (" << fixed << setprecision(1) << percentage << "%)\n";
                }
                else if (difference < 0) {
                    setColorCode(2);
                    cout << "System calculation is RM " << fixed << setprecision(2) << abs(difference)
                        << " LOWER (" << fixed << setprecision(1) << abs(percentage) << "%)\n";
                }
                else {
                    setColorCode(2);
                    cout << "PERFECT MATCH!\n";
                }
            }
            else {
                printError("No energy usage data found for " + monthYear);
            }
        }

        cout << "\n1. Compare another bill\n";
        cout << "2. Back to Admin Menu\n";
        cout << "Choice: ";
        int choice = getChoice(1, 2);

        if (choice == 1) {
            compareWithTNBPerHouse(con);
        }

    }
    catch (sql::SQLException& e) {
        printError("Error: " + string(e.what()));
        cout << "\nPress Enter to continue...";
        cin.ignore();
        cin.get();
    }
}

void compareWithTNB(sql::Connection* con) {
    int choice;

    do {
        clearScreen();
        printHeader("COMPARE WITH TNB BILL", 4);

        setColorCode(3);
        cout << "Select comparison type:\n";
        cout << string(30, '=') << endl;
        resetColor();

        setColorCode(7);
        cout << "1. Compare TOTAL System vs TNB Bill (All Houses)\n";
        cout << "2. Compare PER HOUSE vs TNB Bill\n";
        cout << "3. Back to Admin Menu\n";
        resetColor();

        cout << "Choice: ";
        choice = getChoice(1, 3);

        switch (choice) {
        case 1: {
            clearScreen();
            printHeader("COMPARE TOTAL SYSTEM WITH TNB BILL", 4);

            cout << "Enter your TNB bill amount (or 0 to cancel): RM ";
            double tnbBill;
            cin >> tnbBill;
            cin.ignore();

            if (tnbBill == 0) {
                continue;
            }

            cout << "Enter month and year (MM-YYYY): ";
            string monthYear;
            setColorCode(7);
            getline(cin, monthYear);
            resetColor();

            try {
                auto ps = con->prepareStatement(
                    "SELECT SUM(au.EnergyKWh) as SystemEnergy, "
                    "SUM(au.EnergyKWh * ?) as SystemCost "
                    "FROM appliance_usage au "
                    "WHERE DATE_FORMAT(au.UsageDate, '%m-%Y') = ?");
                ps->setDouble(1, TNB_RATE);
                ps->setString(2, monthYear);
                auto rs = ps->executeQuery();

                if (rs->next()) {
                    double systemEnergy = rs->getDouble("SystemEnergy");
                    double systemCost = rs->getDouble("SystemCost");

                    setColorCode(6);
                    cout << "\n+==========================================================+\n";
                    cout << "|         COMPARISON FOR " << setw(30) << left << monthYear << "|\n";
                    cout << "+==========================================================+\n\n";
                    resetColor();

                    setColorCode(7);
                    cout << "SYSTEM CALCULATION (ALL HOUSES):\n";
                    cout << "Total Energy: " << fixed << setprecision(2) << systemEnergy << " kWh\n";
                    cout << "Calculated Cost: RM " << systemCost << " (@" << TNB_RATE << "/kWh)\n\n";

                    cout << "YOUR TNB BILL:\n";
                    cout << "Amount: RM " << tnbBill << "\n\n";

                    cout << "COMPARISON:\n";
                    double difference = systemCost - tnbBill;
                    double percentage = (difference / tnbBill) * 100;

                    if (difference > 0) {
                        setColorCode(3);
                        cout << "System is RM " << fixed << setprecision(2) << difference
                            << " higher (" << fixed << setprecision(1) << percentage << "%)\n";
                        setColorCode(7);
                        cout << "Reasons:\n";
                        cout << "- You're entering data by hand\n";
                        cout << "- You might have forgotten to log some appliances\n";
                        cout << "- Your time estimates might not match reality exactly\n";
                    }
                    else if (difference < 0) {
                        setColorCode(2);
                        cout << "System is RM " << fixed << setprecision(2) << abs(difference)
                            << " lower (" << fixed << setprecision(1) << abs(percentage) << "%)\n";
                        cout << "Nice. Your energy usage looks good\n";
                    }
                    else {
                        setColorCode(2);
                        cout << "Perfect\n";
                    }
                }
                else {
                    printError("No data found for " + monthYear);
                }

                cout << "\nPress Enter to continue...";
                cin.ignore();
                cin.get();
            }
            catch (sql::SQLException& e) {
                printError("Error: " + string(e.what()));
                cout << "\nPress Enter to continue...";
                cin.ignore();
                cin.get();
            }
            break;
        }

        case 2:
            compareWithTNBPerHouse(con);
            break;

        case 3:
            return;
        }

    } while (true);
}
// report to excel
void exportEnergyReportToExcel(sql::Connection* con) {
    clearScreen();
    printHeader("EXPORT ENERGY REPORT TO EXCEL", 4);

    try {
        auto stmt = con->createStatement();
        string query =
            "SELECT g.GuestID, g.GuestName, g.HouseID, "
            "DATE_FORMAT(g.CheckIn, '%Y-%m-%d') as CheckIn, "
            "DATE_FORMAT(g.CheckOut, '%Y-%m-%d') as CheckOut, "
            "g.StayDays, "  // Added StayDays
            "COALESCE(p.PaymentStatus, 'Not Paid') as PaymentStatus, "
            "COALESCE(p.BookingFee, 0) as BookingFee, "
            "COALESCE(p.BookingRefund, 0) as BookingRefund, "
            "COALESCE(p.ReferenceNumber, '') as ReferenceNumber, "  // Added ReferenceNumber
            "SUM(CASE WHEN au.ApplianceType = 'HOUSE' THEN COALESCE(au.EnergyKWh, 0) ELSE 0 END) as HouseEnergy, "
            "SUM(CASE WHEN au.ApplianceType = 'PERSONAL' THEN COALESCE(au.EnergyKWh, 0) ELSE 0 END) as PersonalEnergy, "
            "SUM(COALESCE(au.EnergyKWh, 0)) as TotalEnergy "
            "FROM guest g "
            "LEFT JOIN appliance_usage au ON g.GuestID = au.GuestID "
            "LEFT JOIN payment p ON g.GuestID = p.GuestID "
            "GROUP BY g.GuestID, g.GuestName, g.HouseID, g.CheckIn, g.CheckOut, g.StayDays, "
            "p.PaymentStatus, p.BookingFee, p.BookingRefund, p.ReferenceNumber "
            "ORDER BY TotalEnergy DESC";

        auto rs = stmt->executeQuery(query);

        string timestamp = getTimestamp();
        string filename = "Energy_Report_" + timestamp + ".csv";

        ofstream csvFile(filename);

        if (!csvFile.is_open()) {
            printError("Could not create file " + filename);
            cout << "Press Enter to continue...";
            cin.ignore();
            cin.get();
            return;
        }

        // Add Excel compatibility
        csvFile << "\xEF\xBB\xBF";
        csvFile << "GuestID,GuestName,House,CheckIn,CheckOut,StayDays,PaymentStatus,"
            << "BookingFee,BookingRefund,ReferenceNumber,"  // Added referenceNumber
            << "HouseEnergy(kWh),PersonalEnergy(kWh),TotalEnergy(kWh),TotalCost(RM)\n";

        int recordCount = 0;
        double grandTotalEnergy = 0;
        double grandTotalCost = 0;

        while (rs->next()) {
            recordCount++;

            int guestID = rs->getInt(1);  // GuestID
            string guestName = rs->getString(2);  // GuestName
            int houseID = rs->getInt(3);  // HouseID
            string checkIn = rs->getString(4);  // CheckIn
            string checkOut = rs->getString(5);  // CheckOut
            int stayDays = rs->getInt(6);  // StayDays
            string paymentStatus = rs->getString(7);  // PaymentStatus
            double bookingFee = rs->getDouble(8);  // BookingFee
            double bookingRefund = rs->getDouble(9);  // BookingRefund
            string referenceNumber = rs->getString(10);  // ReferenceNumber
            double houseEnergy = rs->getDouble(11);  // HouseEnergy
            double personalEnergy = rs->getDouble(12);  // PersonalEnergy
            double totalEnergy = rs->getDouble(13);  // TotalEnergy
            double totalCost = totalEnergy * TNB_RATE;
            grandTotalEnergy += totalEnergy;
            grandTotalCost += totalCost;

            string escapedName = guestName;
            size_t quotePos = escapedName.find('"');
            if (quotePos != string::npos) {
                escapedName.insert(quotePos, "\"");
                escapedName += "\"";
            }

            //Excel date format
            csvFile << guestID << ","
                << "\"" << escapedName << "\","
                << "House " << houseID << ","
                << checkIn << ","
                << checkOut << ","
                << stayDays << ","
                << paymentStatus << ","
                << fixed << setprecision(2) << bookingFee << ","
                << fixed << setprecision(2) << bookingRefund << ","
                << referenceNumber << ","
                << fixed << setprecision(2) << houseEnergy << ","
                << fixed << setprecision(2) << personalEnergy << ","
                << fixed << setprecision(2) << totalEnergy << ","
                << fixed << setprecision(2) << totalCost << "\n";
        }

        // summary
        csvFile << "\nSUMMARY\n";
        csvFile << "Total Guests," << recordCount << "\n";
        csvFile << "Grand Total Energy (kWh),," << fixed << setprecision(2) << grandTotalEnergy << "\n";
        csvFile << "Grand Total Cost (RM),," << fixed << setprecision(2) << grandTotalCost << "\n";
        csvFile << "Average Energy per Guest (kWh),,"
            << fixed << setprecision(2) << (recordCount > 0 ? grandTotalEnergy / recordCount : 0) << "\n";
        csvFile << "Average Cost per Guest (RM),,"
            << fixed << setprecision(2) << (recordCount > 0 ? grandTotalCost / recordCount : 0) << "\n";

        csvFile << "\nMETADATA\n";
        csvFile << "Generated on," << getCurrentDate() << "\n";
        csvFile << "Electricity Rate (RM/kWh)," << TNB_RATE << "\n";
        csvFile << "Total Houses," << HOUSE_COUNT << "\n";

        csvFile.close();

        printSuccess("Energy report exported to " + filename + "\n");

        setColorCode(6);
        cout << "+==========================================================+\n";
        cout << "|                      EXPORT SUMMARY                      |\n";
        cout << "+==========================================================+\n";
        resetColor();

        setColorCode(7);
        cout << "Records Exported: " << recordCount << "\n";
        cout << "Total Energy: " << fixed << setprecision(2) << grandTotalEnergy << " kWh\n";
        cout << "Total Cost: RM " << fixed << setprecision(2) << grandTotalCost << "\n";
        cout << "File Location: " << filename << "\n";

        setColorCode(6);
        cout << string(60, '=') << endl;
        resetColor();

        if (recordCount > 0) {
            setColorCode(3);
            cout << "\nSample of exported data (first 5 records):\n";
            cout << string(100, '-') << endl;
            resetColor();

            setColorCode(7);
            cout << left << setw(8) << "GuestID" << setw(20) << "Guest Name"
                << setw(10) << "House" << setw(12) << "CheckIn" << setw(12) << "CheckOut"
                << setw(12) << "Energy(kWh)" << setw(12) << "Cost(RM)" << endl;

            // execute query for preview
            auto previewStmt = con->createStatement();
            auto previewRs = previewStmt->executeQuery(query);

            int previewCount = 0;
            while (previewRs->next() && previewCount < 5) {
                previewCount++;
                int guestID = previewRs->getInt("GuestID");
                string guestName = previewRs->getString("GuestName");
                int houseID = previewRs->getInt("HouseID");
                string checkIn = previewRs->getString("CheckIn");
                string checkOut = previewRs->getString("CheckOut");
                double totalEnergy = previewRs->getDouble("TotalEnergy");
                double totalCost = totalEnergy * TNB_RATE;

                cout << left << setw(8) << guestID
                    << setw(20) << guestName.substr(0, 19)
                    << setw(10) << "House " + to_string(houseID)
                    << setw(12) << checkIn
                    << setw(12) << checkOut
                    << setw(12) << fixed << setprecision(2) << totalEnergy
                    << setw(12) << fixed << setprecision(2) << totalCost << endl;
            }

            delete previewRs;
            delete previewStmt;

            if (recordCount > 5) {
                setColorCode(3);
                cout << "... and " << (recordCount - 5) << " more records\n";
                resetColor();
            }
        }

        cout << "\nOptions:\n";
        setColorCode(7);
        cout << "1. Export another report\n";
        cout << "2. View report on screen\n";
        cout << "3. Back to Admin Menu\n";
        resetColor();

        cout << "Choice: ";
        int choice = getChoice(1, 3);

        if (choice == 1) {
            exportEnergyReportToExcel(con);
        }
        else if (choice == 2) {
            viewAdminEnergyReport(con);
        }

        delete rs;
        delete stmt;

    }
    catch (sql::SQLException& e) {
        printError("Error exporting report: " + string(e.what()));
        cout << "\nPress Enter to continue...";
        cin.ignore();
        cin.get();
    }
}

void viewAdminEnergyReport(sql::Connection* con) {
    int choice;

    do {
        clearScreen();
        printHeader("ADMIN ENERGY REPORT - ALL GUESTS", 4);

        setColorCode(3);
        cout << "Select action:\n";
        resetColor();

        setColorCode(7);
        cout << "1. View report on screen\n";
        cout << "2. Export report to Excel\n";
        cout << "3. Back to Admin Menu\n";
        resetColor();

        cout << "Choice: ";
        choice = getChoice(1, 3);

        if (choice == 3) return;

        if (choice == 2) {
            exportEnergyReportToExcel(con);
            continue;
        }

        // Display report code
        try {
            auto stmt = con->createStatement();
            auto rs = stmt->executeQuery(
                "SELECT g.GuestID, g.GuestName, g.HouseID, "
                "g.StayDays, "
                "COALESCE(p.PaymentStatus, 'Not Paid') as PaymentStatus, "
                "COALESCE(p.BookingFee, 0) as BookingFee, "
                "SUM(CASE WHEN au.ApplianceType = 'HOUSE' THEN au.EnergyKWh ELSE 0 END) as HouseEnergy, "
                "SUM(CASE WHEN au.ApplianceType = 'PERSONAL' THEN au.EnergyKWh ELSE 0 END) as PersonalEnergy, "
                "SUM(au.EnergyKWh) as TotalEnergy "
                "FROM guest g "
                "LEFT JOIN appliance_usage au ON g.GuestID = au.GuestID "
                "LEFT JOIN payment p ON g.GuestID = p.GuestID "
                "GROUP BY g.GuestID, g.GuestName, g.HouseID, g.StayDays, p.PaymentStatus, p.BookingFee "
                "ORDER BY TotalEnergy DESC");

            setColorCode(3);
            cout << "\n" << left << setw(8) << "Guest ID"
                << setw(20) << "Guest Name"
                << setw(10) << "House" 
                << setw(8) << "Nights"
                << setw(12) << "Payment"
                << setw(10) << "Fee(RM)"
                << setw(12) << "House(kWh)"
                << setw(12) << "Personal(kWh)"
                << setw(12) << "Total(kWh)"
                << setw(15) << "Total Cost(RM)" << endl;
            cout << string(131, '-') << endl;
            resetColor();

            double grandTotalEnergy = 0;
            double grandTotalCost = 0;
            bool hasData = false;

            while (rs->next()) {
                hasData = true;
                int houseID = rs->getInt("HouseID");
                string houseName = "H" + to_string(houseID);  //  H1, H2,
                double totalEnergy = rs->getDouble("TotalEnergy");
                double totalCost = totalEnergy * TNB_RATE;
                grandTotalEnergy += totalEnergy;
                grandTotalCost += totalCost;

                setColorCode(7);
                cout << left << setw(8) << rs->getInt("GuestID")
                    << setw(20) << rs->getString("GuestName")
                    << setw(10) << houseName  
                    << setw(8) << rs->getInt("StayDays");

                string status = rs->getString("PaymentStatus");
                if (status == "Paid") setColorCode(2);
                else if (status == "Pending" || status == "Not Paid") setColorCode(3);
                else setColorCode(1);

                cout << setw(12) << status;
                resetColor();

                setColorCode(7);
                cout << setw(10) << fixed << setprecision(2) << rs->getDouble("BookingFee")
                    << setw(12) << fixed << setprecision(2) << rs->getDouble("HouseEnergy")
                    << setw(12) << fixed << setprecision(2) << rs->getDouble("PersonalEnergy")
                    << setw(12) << fixed << setprecision(2) << totalEnergy
                    << setw(15) << fixed << setprecision(2) << totalCost << endl;
            }

            if (!hasData) {
                printInfo("No energy usage data available.\n");
            }
            else {
                setColorCode(3);
                cout << string(131, '=') << endl; 
                cout << right << setw(121) << "GRAND TOTAL: "
                    << fixed << setprecision(2) << grandTotalEnergy << " kWh"
                    << " | RM " << fixed << setprecision(2) << grandTotalCost << endl;
                resetColor();
            }

        }
        catch (sql::SQLException& e) {
            printError("Error: " + string(e.what()));
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            continue;
        }

        cout << "\nOptions:\n";
        setColorCode(7);
        cout << "1. Export this report to Excel\n";
        cout << "2. Back to Report Menu\n";
        resetColor();

        cout << "Choice: ";
        int subChoice = getChoice(1, 2);

        if (subChoice == 1) {
            exportEnergyReportToExcel(con);
        }
    } while (choice != 3);
}

/* GUEST FUNCTIONS WITH IMPROVED NAVIGATION*/

void guestLogin(sql::Connection* con) {
    int mainChoice;

    do {
        clearScreen();
        printHeader("GUEST LOGIN", 2);

        cout << "Enter Guest ID (or 0 to return to main menu): ";
        int guestID;
        cin >> guestID;
        cin.ignore();

        if (guestID == 0) {
            return;
        }

        try {
            // ADD DATE VALIDATION 
            auto checkPs = con->prepareStatement(
                "SELECT GuestName, HouseID, "
                "DATE_FORMAT(CheckIn, '%d-%m-%Y') as CheckIn, "
                "DATE_FORMAT(CheckOut, '%d-%m-%Y') as CheckOut "
                "FROM guest WHERE GuestID = ?");
            checkPs->setInt(1, guestID);
            auto rs = checkPs->executeQuery();

            if (!rs->next()) {
                printError("Guest ID not found.\n");
                cout << "\n1. Try again\n";
                cout << "2. Return to Main Menu\n";
                cout << "Choice: ";
                int errorChoice = getChoice(1, 2);

                if (errorChoice == 2) return;
                continue;
            }

            string guestName = rs->getString("GuestName");
            int houseID = rs->getInt("HouseID");
            string guestCheckIn = rs->getString("CheckIn");
            string guestCheckOut = rs->getString("CheckOut");
            string today = getCurrentDate();

            // Check if before check in
            if (convertDate(today) < convertDate(guestCheckIn)) {
                clearScreen();
                printHeader("GUEST LOGIN ERROR", 1);
                printError("Cannot login before your check-in date!");
                printError("Your check-in: " + guestCheckIn);
                printError("Today's date: " + today);
                cout << "\nPlease login during your stay period.\n";
                cout << "\nPress Enter to continue...";
                cin.ignore();
                cin.get();
                continue;
            }

            // Check if after check out
            if (convertDate(today) > convertDate(guestCheckOut)) {
                clearScreen();
                printHeader("GUEST LOGIN ERROR", 1);
                printError("Cannot login after your check-out date!");
                printError("Your check-out: " + guestCheckOut);
                printError("Today's date: " + today);
                cout << "\nYour stay has ended (" << guestCheckIn << " to " << guestCheckOut << ").\n";
                cout << "Please contact admin if you need assistance.\n";
                cout << "\nPress Enter to continue...";
                cin.ignore();
                cin.get();
                continue;
            }

            clearScreen();
            printHeader("GUEST DASHBOARD", 2);

            setColorCode(6);
            cout << "Welcome, " << guestName << "!\n";
            resetColor();

            setColorCode(7);
            cout << "House: " << houses[houseID - 1] << "\n";
            cout << "Features: " << houseFeatures[houseID - 1] << "\n";
            cout << "Stay Period: " << guestCheckIn << " to " << guestCheckOut << "\n";
            cout << "Today's Date: " << today << "\n\n";
            resetColor();


            int choice;
            do {
                setColorCode(3);
                cout << "What would you like to do?\n";
                resetColor();

                setColorCode(7);
                cout << "1. Log House Appliance Usage\n";
                cout << "2. Log Personal Appliance Usage\n";
                cout << "3. View My Usage Summary\n";
                cout << "4. Logout and Return to Main Menu\n";
                resetColor();

                cout << "Choice: ";
                choice = getChoice(1, 4);

                switch (choice) {
                case 1: {
                    int subChoice;
                    do {
                        logHouseApplianceUsage(con, guestID, guestName);

                        cout << "\n1. Log another house appliance\n";
                        cout << "2. Return to Guest Menu\n";
                        cout << "Choice: ";
                        subChoice = getChoice(1, 2);
                        clearScreen();
                        printHeader("GUEST DASHBOARD", 2);
                        setColorCode(6);
                        cout << "Welcome, " << guestName << "!\n";
                        resetColor();
                    } while (subChoice == 1);
                    break;
                }
                case 2: {
                    int subChoice;
                    do {
                        logPersonalApplianceUsage(con, guestID, guestName);

                        cout << "\n1. Log another personal appliance\n";
                        cout << "2. Return to Guest Menu\n";
                        cout << "Choice: ";
                        subChoice = getChoice(1, 2);
                        clearScreen();
                        printHeader("GUEST DASHBOARD", 2);
                        setColorCode(6);
                        cout << "Welcome, " << guestName << "!\n";
                        resetColor();
                    } while (subChoice == 1);
                    break;
                }
                case 3: {
                    viewGuestSummary(con, guestID);
                    cout << "\n1. Return to Guest Menu\n";
                    cout << "Choice: ";
                    int backChoice = getChoice(1, 1);
                    clearScreen();
                    printHeader("GUEST DASHBOARD", 2);
                    setColorCode(6);
                    cout << "Welcome, " << guestName << "!\n";
                    resetColor();
                    setColorCode(7);
                    cout << "House: " << houses[houseID - 1] << "\n";
                    cout << "Features: " << houseFeatures[houseID - 1] << "\n\n";
                    resetColor();
                    break;
                }
                case 4:
                    setColorCode(6);
                    cout << "\nLogging out...\n";
                    resetColor();
                    break;
                }

            } while (choice != 4);

            return;

        }
        catch (sql::SQLException& e) {
            printError("Error: " + string(e.what()));
            cout << "\nPress Enter to continue...";
            cin.get();
        }

    } while (true);
}

/*LOG HOUSE APPLIANCE USAGE WITH 24-HOUR SYSTEM*/

void logHouseApplianceUsage(sql::Connection* con, int guestID, string guestName) {
    clearScreen();
    printHeader("LOG HOUSE APPLIANCE USAGE", 2);

    try {
        //guests house and dates
        auto guestPs = con->prepareStatement(
            "SELECT HouseID, "
            "DATE_FORMAT(CheckIn, '%d-%m-%Y') as CheckIn, "
            "DATE_FORMAT(CheckOut, '%d-%m-%Y') as CheckOut "
            "FROM guest WHERE GuestID = ?");
        guestPs->setInt(1, guestID);
        auto guestRs = guestPs->executeQuery();

        if (!guestRs->next()) {
            printError("Guest not found.\n");
            return;
        }

        int houseID = guestRs->getInt("HouseID");
        string guestCheckIn = guestRs->getString("CheckIn");
        string guestCheckOut = guestRs->getString("CheckOut");
        string today = getCurrentDate();

        // Check if before check in
        if (convertDate(today) < convertDate(guestCheckIn)) {
            printError("Cannot log usage before your check-in date!");
            printError("Your check-in: " + guestCheckIn);
            printError("Today's date: " + today);
            cout << "\nPlease log usage during your stay.\n";
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            return;
        }

        if (convertDate(today) > convertDate(guestCheckOut)) {
            printError("Cannot log usage after your check-out date!");
            printError("Your check-out: " + guestCheckOut);
            printError("Today's date: " + today);
            cout << "\nYour stay has ended (" << guestCheckIn << " to " << guestCheckOut << ").\n";
            cout << "Please contact admin if you need assistance.\n";
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            return;
        }
        setColorCode(6);
        cout << "Guest: " << guestName << " (ID: " << guestID << ")\n";
        resetColor();

        setColorCode(7);
        cout << "House: " << houses[houseID - 1] << "\n";
        cout << "Stay Period: " << guestCheckIn << " to " << guestCheckOut << "\n";
        cout << "Today's Date: " << today << "\n\n";
        resetColor();

        auto stmt = con->prepareStatement(
            "SELECT sa.ApplianceID, sa.ApplianceName, sa.Wattage, sa.Room, sa.Is24Hour, "
            "COALESCE(gap.is_24hour, 0) as GuestPref24Hour "
            "FROM static_appliance sa "
            "LEFT JOIN guest_appliance_pref gap ON sa.ApplianceID = gap.ApplianceID AND gap.GuestID = ? "
            "WHERE sa.HouseID = ? "
            "ORDER BY sa.Room, sa.ApplianceName");
        stmt->setInt(1, guestID);
        stmt->setInt(2, houseID);
        auto rs = stmt->executeQuery();

        vector<int> applianceIDs;
        vector<string> applianceNames;
        vector<int> wattages;
        vector<string> rooms;
        vector<bool> is24Hours;
        vector<bool> guestPref24Hours;

        while (rs->next()) {
            applianceIDs.push_back(rs->getInt("ApplianceID"));
            applianceNames.push_back(rs->getString("ApplianceName"));
            wattages.push_back(rs->getInt("Wattage"));
            rooms.push_back(rs->getString("Room"));
            is24Hours.push_back(rs->getBoolean("Is24Hour"));
            guestPref24Hours.push_back(rs->getBoolean("GuestPref24Hour"));
        }

        if (applianceIDs.empty()) {
            printError("No house appliances found.\n");
        }

        auto personalStmt = con->prepareStatement(
            "SELECT ApplianceID, ApplianceName, Wattage "
            "FROM personal_appliance "
            "WHERE GuestID = ? "
            "ORDER BY ApplianceName");
        personalStmt->setInt(1, guestID);
        auto personalRs = personalStmt->executeQuery();

        vector<int> personalApplianceIDs;
        vector<string> personalApplianceNames;
        vector<int> personalWattages;

        while (personalRs->next()) {
            personalApplianceIDs.push_back(personalRs->getInt("ApplianceID"));
            personalApplianceNames.push_back(personalRs->getString("ApplianceName"));
            personalWattages.push_back(personalRs->getInt("Wattage"));
        }
        
        string currentRoom = ""; // Display appliance by room
        int itemCount = 0;

        // Show house appliances
        if (!applianceIDs.empty()) {
            cout << "HOUSE APPLIANCES:\n";
            cout << string(25, '=') << endl;

            for (size_t i = 0; i < applianceIDs.size(); i++) {
                if (rooms[i] != currentRoom) {
                    currentRoom = rooms[i];
                    setColorCode(6);
                    cout << "\n" << currentRoom << ":\n";
                    cout << string(currentRoom.length() + 1, '-') << endl;
                    resetColor();
                }

                setColorCode(7);
                cout << "  " << (itemCount + 1) << ". " << applianceNames[i]
                    << " (" << wattages[i] << "W) - ";

                    bool is24Hour = is24Hours[i] || guestPref24Hours[i];
                    if (is24Hour) {
                        setColorCode(2);
                        cout << "24 HOURS";
                        if (guestPref24Hours[i] && !is24Hours[i]) {
                            cout << " (Your Preference)";
                        }
                    }
                    else {
                        setColorCode(3);
                        cout << "CUSTOM HOURS";
                    }
                    cout << "\n";
                    resetColor();
                    itemCount++;
            }
        }
        if (!personalApplianceIDs.empty()) {
            setColorCode(6);
            cout << "\n\nYOUR PERSONAL APPLIANCES:\n";
            cout << string(30, '=') << endl;
            resetColor();

            for (size_t i = 0; i < personalApplianceIDs.size(); i++) {
                setColorCode(7);
                cout << "  " << (itemCount + 1) << ". " << personalApplianceNames[i]
                    << " (" << personalWattages[i] << "W) - ";
                    setColorCode(3);
                    cout << "CUSTOM HOURS (Personal)\n";
                    resetColor();
                    itemCount++;
            }
        }

        if (itemCount == 0) {
            printError("No appliances available to log.\n");
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            return;
        }

        cout << "\nSelect appliance to log (or 0 to cancel): ";
        int choice = getChoice(0, itemCount);

        if (choice == 0) return;

        int selectedIndex = choice - 1;
        int applianceID;
        string applianceName;
        int wattage;
        bool is24Hour = false;
        bool guestPref24Hour = false;
        string room = "";
        bool isPersonalAppliance = false;
        string applianceType = "";


        if (selectedIndex < applianceIDs.size()) {
            //  house appliance
            applianceID = applianceIDs[selectedIndex];
            applianceName = applianceNames[selectedIndex];
            wattage = wattages[selectedIndex];
            is24Hour = is24Hours[selectedIndex];
            guestPref24Hour = guestPref24Hours[selectedIndex];
            room = rooms[selectedIndex];
            isPersonalAppliance = false;
            applianceType = "HOUSE";
        }
        else {
            // personal appliance
            int personalIndex = selectedIndex - applianceIDs.size();
            applianceID = personalApplianceIDs[personalIndex];
            applianceName = personalApplianceNames[personalIndex];
            wattage = personalWattages[personalIndex];
            is24Hour = false; // Personal appliances always custom hours
            guestPref24Hour = false;
            room = "Personal";
            isPersonalAppliance = true;
            applianceType = "PERSONAL";
        }

        clearScreen();
        printHeader("LOG APPLIANCE USAGE", 2);

        setColorCode(6);
        cout << "Appliance: " << applianceName << "\n";
        if (!isPersonalAppliance) {
            cout << "Room: " << room << "\n";
        }
        cout << "Wattage: " << wattage << "W\n";
        cout << "Stay Period: " << guestCheckIn << " to " << guestCheckOut << "\n";
        cout << string(50, '=') << endl;
        resetColor();

        double hours = 0;
        bool setAs24Hour = false;

        if (is24Hour || guestPref24Hour) {
            // Already 24 hour or guest preference
            hours = 24.0;
            setColorCode(2);
            cout << "\nThis is a 24-HOUR appliance.\n";
            if (guestPref24Hour) {
                cout << "You previously set this to 24-hour for your stay.\n";
            }
            cout << "Hours: 24 (automatic)\n";
            resetColor();
        }
        else {
            // Custom hours appliance for user
            setColorCode(3);
            cout << "\nEnter usage time:\n";
            resetColor();

            cout << "1. Enter hours\n";
            cout << "2. Enter minutes\n";
            if (!isPersonalAppliance) {
                cout << "3. Set as 24-hour for my stay\n";
                cout << "4. Cancel\n";
            }
            else {
                cout << "3. Cancel\n";
            }

            int maxChoice = isPersonalAppliance ? 3 : 4;
            int timeChoice = getChoice(1, maxChoice);

            if (timeChoice == maxChoice) return;

            if (!isPersonalAppliance && timeChoice == 3) {
                // Guest chooses to set this appliance as 24 hour
                hours = 24.0;
                setAs24Hour = true;

                // Save guest preference for 24hour
                try {
                    auto prefPs = con->prepareStatement(
                        "INSERT INTO guest_appliance_pref (GuestID, ApplianceID, is_24hour) "
                        "VALUES (?, ?, ?) ON DUPLICATE KEY UPDATE is_24hour = ?");
                    prefPs->setInt(1, guestID);
                    prefPs->setInt(2, applianceID);
                    prefPs->setBoolean(3, true);
                    prefPs->setBoolean(4, true);
                    prefPs->execute();

                    setColorCode(2);
                    cout << "\n? This appliance will be calculated as 24-hour for your entire stay.\n";
                    resetColor();
                }
                catch (sql::SQLException& e) {
                }
            }
            else if (timeChoice == 1) {
                cout << "Enter hours used: ";
                setColorCode(7);
                cin >> hours;
                resetColor();
                cin.ignore();
            }
            else if (timeChoice == 2) {
                int minutes;
                cout << "Enter minutes used: ";
                setColorCode(7);
                cin >> minutes;
                resetColor();
                cin.ignore();
                hours = minutes / 60.0;
            }
        }

        // Calculate energy
        double energy = (wattage * hours) / 1000.0; //complex calculation
        double cost = energy * TNB_RATE;
        string usageDate = today; // Use validated today date

        // Insert usage record
        auto ps = con->prepareStatement(
            "INSERT INTO appliance_usage (GuestID, ApplianceID, HoursUsed, EnergyKWh, UsageDate, ApplianceType) "
            "VALUES (?, ?, ?, ?, ?, ?)");
        ps->setInt(1, guestID);
        ps->setInt(2, applianceID);
        ps->setDouble(3, hours);
        ps->setDouble(4, energy);
        ps->setString(5, convertDate(usageDate));
        ps->setString(6, applianceType);
        ps->execute();

        // summary
        clearScreen();
        printSuccess("Usage logged successfully!\n");

        setColorCode(6);
        cout << "+========================================+\n";
        cout << "|            USAGE SUMMARY               |\n";
        cout << "+========================================+\n";
        resetColor();

        setColorCode(7);
        cout << "Appliance: " << applianceName << "\n";
        if (!isPersonalAppliance) {
            cout << "Room: " << room << "\n";
        }
        cout << "Wattage: " << wattage << "W\n";
        cout << "Stay Period: " << guestCheckIn << " to " << guestCheckOut << "\n";
        cout << "Today's Date: " << usageDate << "\n";
        cout << "Hours Used: " << fixed << setprecision(2) << hours << " hours\n";
        cout << "Energy Consumed: " << fixed << setprecision(2) << energy << " kWh\n";
        setColorCode(2);
        cout << "Estimated Cost: RM " << fixed << setprecision(2) << cost << "\n";
        resetColor();

        setColorCode(7);
        cout << "Type: " << (isPersonalAppliance ? "Personal Appliance" : "House Appliance") << "\n";

        if (is24Hour || setAs24Hour) {
            setColorCode(3);
            cout << "Status: 24-HOUR APPLIANCE\n";
            resetColor();
        }

        cout << "\nPress Enter to continue...";
        cin.ignore();
        cin.get();
    }
    catch (sql::SQLException& e) {
        printError("Error: " + string(e.what()));
        cout << "\nPress Enter to continue...";
        cin.ignore();
        cin.get();
    }
}

void logPersonalApplianceUsage(sql::Connection* con, int guestID, string guestName) {
    clearScreen();
    printHeader("LOG PERSONAL APPLIANCE USAGE", 2);

    try {
        // Add date validation
        auto checkPs = con->prepareStatement(
            "SELECT DATE_FORMAT(CheckIn, '%d-%m-%Y') as CheckIn, "
            "DATE_FORMAT(CheckOut, '%d-%m-%Y') as CheckOut "
            "FROM guest WHERE GuestID = ?");
        checkPs->setInt(1, guestID);
        auto checkRs = checkPs->executeQuery();

        string guestCheckIn = "";
        string guestCheckOut = "";
        if (checkRs->next()) {
            guestCheckIn = checkRs->getString("CheckIn");
            guestCheckOut = checkRs->getString("CheckOut");
            string today = getCurrentDate();

            // Check if before check-in
            if (convertDate(today) < convertDate(guestCheckIn)) {
                printError("Cannot log usage before your check-in date!");
                printError("Your check-in: " + guestCheckIn);
                printError("Today's date: " + today);
                cout << "\nPlease log usage during your stay.\n";
                cout << "\nPress Enter to continue...";
                cin.ignore();
                cin.get();
                return;
            }

            // Check if after check-out
            if (convertDate(today) > convertDate(guestCheckOut)) {
                printError("Cannot log usage after your check-out date!");
                printError("Your check-out: " + guestCheckOut);
                printError("Today's date: " + today);
                cout << "\nYour stay has ended (" << guestCheckIn << " to " << guestCheckOut << ").\n";
                cout << "Please contact admin if you need assistance.\n";
                cout << "\nPress Enter to continue...";
                cin.ignore();
                cin.get();
                return;
            }
        }

        auto guestPs = con->prepareStatement(
            "SELECT HouseID FROM guest WHERE GuestID = ?");
        guestPs->setInt(1, guestID);
        auto guestRs = guestPs->executeQuery();

        if (!guestRs->next()) {
            printError("Guest not found.\n");
            return;
        }

        int houseID = guestRs->getInt("HouseID");

        setColorCode(6);
        cout << "Guest: " << guestName << " (ID: " << guestID << ")\n";
        resetColor();

        setColorCode(7);
        cout << "House: " << houses[houseID - 1] << "\n";
        if (!guestCheckIn.empty()) {
            cout << "Stay Period: " << guestCheckIn << " to " << guestCheckOut << "\n";
        }
        cout << "Today's Date: " << getCurrentDate() << "\n\n";
        resetColor();

        cout << "Enter personal appliance name (or 'cancel' to cancel): ";
        string applianceName;
        setColorCode(7);
        getline(cin, applianceName);
        resetColor();

        if (applianceName == "cancel") {
            return;
        }

        cout << "Enter appliance wattage (W): ";
        int wattage;
        setColorCode(7);
        cin >> wattage;
        resetColor();

        setColorCode(3);
        cout << "\nEnter usage time:\n";
        resetColor();

        setColorCode(7);
        cout << "1. Enter hours\n";
        cout << "2. Enter minutes\n";
        cout << "3. Cancel\n";
        resetColor();

        cout << "Choice: ";
        int timeChoice = getChoice(1, 3);

        if (timeChoice == 3) {
            return;
        }

        double hours = 0;

        if (timeChoice == 1) {
            cout << "Enter hours used: ";
            setColorCode(7);
            cin >> hours;
            resetColor();
            cin.ignore();
        }
        else if (timeChoice == 2) {
            int minutes;
            cout << "Enter minutes used: ";
            setColorCode(7);
            cin >> minutes;
            resetColor();
            cin.ignore();
            hours = minutes / 60.0;
        }

        double energy = (wattage * hours) / 1000.0;
        string usageDate = getCurrentDate();

        // Insert personal appliance
        auto ps1 = con->prepareStatement(
            "INSERT INTO personal_appliance (ApplianceName, Wattage, GuestID) "
            "VALUES (?, ?, ?)");
        ps1->setString(1, applianceName);
        ps1->setInt(2, wattage);
        ps1->setInt(3, guestID);
        ps1->execute();

        auto rs = con->createStatement()->executeQuery("SELECT LAST_INSERT_ID() AS id");
        rs->next();
        int applianceID = rs->getInt("id");

        // Insert usage record
        auto ps2 = con->prepareStatement(
            "INSERT INTO appliance_usage (GuestID, ApplianceID, HoursUsed, EnergyKWh, UsageDate, ApplianceType) "
            "VALUES (?, ?, ?, ?, ?, 'PERSONAL')");
        ps2->setInt(1, guestID);
        ps2->setInt(2, applianceID);
        ps2->setDouble(3, hours);
        ps2->setDouble(4, energy);
        ps2->setString(5, convertDate(usageDate));
        ps2->execute();

        clearScreen();
        printSuccess("Personal appliance usage logged successfully!\n");

        setColorCode(6);
        cout << "+========================================+\n";
        cout << "|        PERSONAL APPLIANCE SUMMARY      |\n";
        cout << "+========================================+\n";
        resetColor();

        setColorCode(7);
        cout << "Appliance: " << applianceName << "\n";
        cout << "Wattage: " << wattage << "W\n";
        cout << "House: " << houses[houseID - 1] << "\n";
        cout << "Stay Period: " << guestCheckIn << " to " << guestCheckOut << "\n";
        cout << "Today's Date: " << usageDate << "\n";
        cout << "Time Used: " << fixed << setprecision(2) << hours << " hours\n";
        cout << "Energy Consumed: " << fixed << setprecision(2) << energy << " kWh\n";
        setColorCode(2);
        cout << "Estimated Cost: RM " << fixed << setprecision(2) << (energy * TNB_RATE) << "\n";
        resetColor();

        setColorCode(7);
        cout << "Type: Personal Appliance\n";
        resetColor();

        cout << "\nPress Enter to continue...";
        cin.ignore();
        cin.get();

    }
    catch (sql::SQLException& e) {
        printError("Error: " + string(e.what()));
    }
}

void viewGuestSummary(sql::Connection* con, int guestID) {
    clearScreen();

    try {
        auto guestPs = con->prepareStatement(
            "SELECT GuestName, HouseID, StayDays, "
            "DATE_FORMAT(CheckIn, '%d-%m-%Y') as CheckIn, "
            "DATE_FORMAT(CheckOut, '%d-%m-%Y') as CheckOut "
            "FROM guest WHERE GuestID = ?");
        guestPs->setInt(1, guestID);
        auto guestRs = guestPs->executeQuery();

        if (!guestRs->next()) {
            printError("Guest not found.\n");
            return;
        }

        string guestName = guestRs->getString("GuestName");
        int houseID = guestRs->getInt("HouseID");
        int stayDays = guestRs->getInt("StayDays");
        string checkIn = guestRs->getString("CheckIn");
        string checkOut = guestRs->getString("CheckOut");

        auto paymentPs = con->prepareStatement(
            "SELECT PaymentStatus, BookingFee, BookingRefund, "
            "DATE_FORMAT(PaymentDate, '%d-%m-%Y') as PaymentDate, "
            "ReferenceNumber "
            "FROM payment WHERE GuestID = ?");
        paymentPs->setInt(1, guestID);
        auto paymentRs = paymentPs->executeQuery();

        printHeader("GUEST SUMMARY", 2);

        setColorCode(6);
        cout << "Guest: " << guestName << " (ID: " << guestID << ")\n";
        resetColor();

        setColorCode(7);
        cout << "House: " << houses[houseID - 1] << "\n";
        cout << "Check-in: " << checkIn << " | Check-out: " << checkOut << "\n";
        cout << "Stay Duration: " << stayDays << " night(s)\n";

        if (paymentRs->next()) {
            setColorCode(6);
            cout << "\nPAYMENT INFORMATION:\n";
            cout << string(40, '-') << endl;
            resetColor();

            string status = paymentRs->getString("PaymentStatus");
            cout << "Status: ";
            if (status == "Paid") setColorCode(2);
            else if (status == "Pending") setColorCode(3);
            else setColorCode(1);
            cout << status << endl;
            resetColor();

            setColorCode(7);
            cout << "Booking Fee: RM " << fixed << setprecision(2) << paymentRs->getDouble("BookingFee") << endl;
            if (paymentRs->getDouble("BookingRefund") > 0) {
                setColorCode(1);
                cout << "Booking Refund: RM " << fixed << setprecision(2) << paymentRs->getDouble("BookingRefund") << endl;
                resetColor();
            }
            cout << "Payment Date: " << paymentRs->getString("PaymentDate") << endl;
            cout << "Reference Number: " << paymentRs->getString("ReferenceNumber") << endl;
        }
        else {
            setColorCode(6);
            cout << "\nPAYMENT INFORMATION:\n";
            cout << string(40, '-') << endl;
            resetColor();

            setColorCode(3);
            cout << "Status: Not Paid\n";
            resetColor();

            setColorCode(7);
            cout << "Booking Fee: RM " << fixed << setprecision(2) << BOOKING_FEES[houseID - 1] << " (Pending)\n";
        }

        setColorCode(6);
        cout << "\nENERGY USAGE SUMMARY:\n";
        cout << string(75, '-') << endl;
        resetColor();

        // Get house appliance usage for guest
        auto housePs = con->prepareStatement(
            "SELECT sa.Room, sa.ApplianceName, sa.Wattage, sa.Is24Hour, "
            "SUM(au.HoursUsed) as TotalHours, "
            "SUM(au.EnergyKWh) as TotalEnergy "
            "FROM appliance_usage au "
            "JOIN static_appliance sa ON au.ApplianceID = sa.ApplianceID "
            "WHERE au.GuestID = ? AND au.ApplianceType = 'HOUSE' "
            "GROUP BY sa.Room, sa.ApplianceName, sa.Wattage, sa.Is24Hour "
            "ORDER BY sa.Room, TotalEnergy DESC");
        housePs->setInt(1, guestID);
        auto houseRs = housePs->executeQuery();

        double houseTotalEnergy = 0;
        double houseTotalCost = 0;
        bool hasHouseUsage = false;
        string currentRoom = "";

        while (houseRs->next()) {
            hasHouseUsage = true;
            string room = houseRs->getString("Room");
            double energy = houseRs->getDouble("TotalEnergy");
            double cost = energy * TNB_RATE;
            houseTotalEnergy += energy;
            houseTotalCost += cost;

            if (room != currentRoom) {
                currentRoom = room;
                setColorCode(6);
                cout << "\n" << room << ":\n";
                cout << string(room.length() + 1, '-') << endl;
                resetColor();
            }

            // formatted strings
            string wattageStr = to_string(houseRs->getInt("Wattage")) + "W";

            stringstream hoursSS;
            hoursSS << fixed << setprecision(1) << houseRs->getDouble("TotalHours");
            string hoursStr = hoursSS.str() + " hrs";

            stringstream energySS;
            energySS << fixed << setprecision(2) << energy;
            string energyStr = energySS.str() + " kWh";

            //proper spacing
            setColorCode(7);
            cout << left << setw(25) << houseRs->getString("ApplianceName")
                << right << setw(6) << wattageStr
                << "      "
                << setw(8) << hoursStr
                << "     "
                << setw(10) << energyStr
                << "     "
                << "RM " << fixed << setprecision(2) << cost;

            // Show 24 hour indicator
            if (houseRs->getBoolean("Is24Hour")) {
                setColorCode(2);
                cout << " (24 HOUR)";
            }
            cout << endl;
            resetColor();
        }

        if (!hasHouseUsage) {
            setColorCode(3);
            cout << "No house appliance usage recorded.\n";
            resetColor();
        }

        setColorCode(6);
        cout << "\n\nPERSONAL APPLIANCES USAGE:\n";
        cout << string(75, '-') << endl;
        resetColor();

        //personal appliance usage for current guest only
        auto personalPs = con->prepareStatement(
            "SELECT pa.ApplianceName, pa.Wattage, "
            "SUM(au.HoursUsed) as TotalHours, "
            "SUM(au.EnergyKWh) as TotalEnergy "
            "FROM appliance_usage au "
            "JOIN personal_appliance pa ON au.ApplianceID = pa.ApplianceID "
            "WHERE au.GuestID = ? AND au.ApplianceType = 'PERSONAL' "
            "GROUP BY pa.ApplianceID, pa.ApplianceName, pa.Wattage "
            "ORDER BY TotalEnergy DESC");
        personalPs->setInt(1, guestID);
        auto personalRs = personalPs->executeQuery();

        double personalTotalEnergy = 0;
        double personalTotalCost = 0;
        bool hasPersonalUsage = false;

        while (personalRs->next()) {
            hasPersonalUsage = true;
            double energy = personalRs->getDouble("TotalEnergy");
            double cost = energy * TNB_RATE;
            personalTotalEnergy += energy;
            personalTotalCost += cost;

            string wattageStr = to_string(personalRs->getInt("Wattage")) + "W";

            stringstream hoursSS;
            hoursSS << fixed << setprecision(1) << personalRs->getDouble("TotalHours");
            string hoursStr = hoursSS.str() + " hrs";

            stringstream energySS;
            energySS << fixed << setprecision(2) << energy;
            string energyStr = energySS.str() + " kWh";

            setColorCode(7);
            cout << left << setw(25) << personalRs->getString("ApplianceName")
                << right << setw(6) << wattageStr
                << "      "
                << setw(8) << hoursStr
                << "     "
                << setw(10) << energyStr
                << "     "
                << "RM " << fixed << setprecision(2) << cost << endl;
        }

        if (!hasPersonalUsage) {
            setColorCode(3);
            cout << "No personal appliance usage recorded.\n";
            resetColor();
        }

        setColorCode(6);
        cout << "\n" << string(75, '=') << endl;
        resetColor();

        double totalEnergy = houseTotalEnergy + personalTotalEnergy;
        double totalCost = houseTotalCost + personalTotalCost;

        setColorCode(7);
        cout << "HOUSE APPLIANCES TOTAL: "
            << fixed << setprecision(2) << houseTotalEnergy << " kWh | "
            << "RM " << houseTotalCost << endl;
        cout << "PERSONAL APPLIANCES TOTAL: "
            << fixed << setprecision(2) << personalTotalEnergy << " kWh | "
            << "RM " << personalTotalCost << endl;

        setColorCode(6);
        cout << string(75, '-') << endl;
        resetColor();

        setColorCode(2);
        cout << "GRAND TOTAL: "
            << fixed << setprecision(2) << totalEnergy << " kWh | "
            << "RM " << totalCost << endl;
        resetColor();

        if (stayDays > 0) {
            double dailyAvg = totalEnergy / stayDays;
            double dailyCost = totalCost / stayDays;

            setColorCode(7);
            cout << "\nAverage per night (" << stayDays << " nights): "
                << fixed << setprecision(2) << dailyAvg << " kWh/night | "
                << "RM " << dailyCost << "/night\n";
            resetColor();
        }

        cout << "\nPress Enter to return to menu...";
        cin.ignore();
        cin.get();

    }
    catch (sql::SQLException& e) {
        printError("Error: " + string(e.what()));
    }
}

/*ADMIN MAIN MENU */

void adminMenu(sql::Connection* con, int adminID) {
    int mainChoice;

    do {
        clearScreen();
        printHeader("ADMIN DASHBOARD", 4);

        setColorCode(6);
        cout << "Logged in as Admin ID: " << adminID << "\n\n";
        resetColor();

        setColorCode(3);
        cout << "SELECT OPTION\n";
        cout << string(13, '=') << endl;
        resetColor();

        setColorCode(2);
        cout << "1. HOUSE MANAGEMENT\n";
        cout << "2. GUEST MANAGEMENT\n";
        cout << "3. REPORTS\n";
        cout << "4. LOGOUT\n";
        resetColor();

        cout << "\n";
        mainChoice = getChoice(1, 4);

        switch (mainChoice) {
        case 1: // House Management
            houseManagementMenu(con);
            break;

        case 2:  // Guest Management 
            guestManagementMenu(con);
            break;

        case 3: // Reports
            reportsMenu(con);
            break;

        case 4: // Logout
            setColorCode(6);
            cout << "Logging out\n";
            resetColor();
            return;
        }

    } while (mainChoice != 4);
}
// GUEST MANAGEMENT SUB-MENU

void guestManagementMenu(sql::Connection* con) {
    int choice;

    do {
        clearScreen();
        printHeader("GUEST MANAGEMENT", 4);

        setColorCode(3);
        cout << "GUEST MANAGEMENT:\n";
        cout << string(30, '-') << endl;
        resetColor();

        setColorCode(7);
        cout << "1. Register New Guest\n";
        cout << "2. Update Guest Information\n";
        cout << "3. Delete Guest Record\n";
        cout << "4. Manage Booking Payments\n";
        cout << "5. View House Details\n";
        cout << "6. Back to Main Menu\n";
        resetColor();

        cout << "\n";
        choice = getChoice(1, 6);

        switch (choice) {
        case 1: registerGuest(con); break;
        case 2: updateGuestInfo(con); break;
        case 3: deleteGuest(con); break;
        case 4: manageBookingPayments(con); break;
        case 5: viewHouseOccupancy(con); break;
        case 6: return; // Back to main menu
        }

        
        if (choice != 6) {
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
        }

    } while (choice != 6);
}

// HOUSE MANAGEMENT 

void houseManagementMenu(sql::Connection* con) {
    int choice;

    do {
        clearScreen();
        printHeader("HOUSE MANAGEMENT", 4);

        setColorCode(3);
        cout << "HOUSE MANAGEMENT:\n";
        cout << string(17, '=') << endl;
        resetColor();

        setColorCode(7);
        cout << "1. View All Houses\n";
        cout << "2. View Monthly Occupancy\n";
        cout << "3. Setup House Appliances\n";
        cout << "4. Add New Appliance to House\n";
        cout << "5. Back to Main Menu\n";
        resetColor();

        cout << "\n";
        choice = getChoice(1, 5);

        switch (choice) {
        case 1: viewAllHouses(con); break;
        case 2: viewMonthlyOccupancy(con); break;
        case 3: setupHouseAppliances(con); break;
        case 4: addNewAppliance(con); break;
        case 5: return; // Back to main menu
        }
    } while (choice != 5);
}


// REPORTS 

void reportsMenu(sql::Connection* con) {
    int choice;

    do {
        clearScreen();
        printHeader("REPORTS & ANALYSIS", 4);

        setColorCode(3);
        cout << "REPORTS & ANALYSIS:\n";
        cout << string(30, '-') << endl;
        resetColor();

        setColorCode(7);
        cout << "1. View/Export Energy Report\n";
        cout << "2. Compare with TNB Bill\n";
        cout << "3. Back to Main Menu\n";
        resetColor();

        cout << "\n";
        choice = getChoice(1, 3);

        switch (choice) {
        case 1: viewAdminEnergyReport(con); break;
        case 2: compareWithTNB(con); break;
        case 3: return; // Back to main menu
        }

        if (choice != 3) {
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
        }

    } while (choice != 3);
}

/* MAIN FUNCTION*/

int main() {
    sql::Connection* con = connectDB();
    int mainChoice;

    do {
        clearScreen();
        printHeader("ENERGY CONSUMPTION MONITORING SYSTEM", 2);

        setColorCode(3);
        cout << "\nMAIN MENU:\n";
        cout << string(10, '=') << endl;
        resetColor();

        setColorCode(7);
        cout << "1. Admin Login\n";
        cout << "2. Guest Login\n";
        cout << "3. Admin Register\n";
        cout << "4. Exit\n";
        resetColor();

        cout << "Choice: ";
        mainChoice = getChoice(1, 4);


        switch (mainChoice) {
        case 1: {
            int adminID = loginAdmin(con);
            if (adminID != -1) {
                adminMenu(con, adminID);
            }
            break;
        }
        case 2: {
            guestLogin(con);
            break;
        }
        case 3: {
            registerAdmin(con);
            break;
        }
        case 4: {
            setColorCode(6);
            cout << "\nThank you for using Energy Consumption Monitoring System\n";
            resetColor();
            break;
        }
        }

    } while (mainChoice != 4);

    delete con;
    return 0;
}
