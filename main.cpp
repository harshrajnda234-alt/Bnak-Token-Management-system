// ============================================================================
//  BANK TOKEN MANAGEMENT SYSTEM
//  DSA course project - a hand-written Queue (linked list, no STL <queue>)
// ----------------------------------------------------------------------------
//  Compile : g++ -std=c++11 main.cpp -o bank
//  Run     : ./bank            (on Windows: bank.exe)
// ----------------------------------------------------------------------------
//  IDEA OF THE PROGRAM
//  A bank gives every arriving customer a token (a small numbered slip). The
//  bank then serves customers strictly in the order the tokens were issued:
//  the FIRST customer to arrive is the FIRST one served. This rule is called
//  FIFO (First In, First Out), and a QUEUE is the data structure that follows
//  exactly this rule. So the waiting line of customers is our queue.
//
//  Instead of <queue> from the standard library, the queue below is written
//  by hand with a singly linked list: every customer is a Node, and the nodes
//  are chained together from front (first in line) to rear (last in line).
// ============================================================================

#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cstddef>

// ----------------------------------------------------------------------------
//  1. SERVICE TYPES
//     Each service the bank offers gets a number so the user can pick one
//     from the menu. SERVICE_UNKNOWN means "the user typed something invalid".
// ----------------------------------------------------------------------------
enum ServiceType {
    SERVICE_UNKNOWN         = 0,
    SERVICE_DEPOSIT         = 1,
    SERVICE_WITHDRAWAL      = 2,
    SERVICE_ACCOUNT_OPENING = 3,
    SERVICE_LOAN_ENQUIRY    = 4
};

// Turn a ServiceType into readable text (used in every display).
std::string serviceToText(ServiceType service) {
    switch (service) {
    case SERVICE_DEPOSIT:         return "Deposit";
    case SERVICE_WITHDRAWAL:      return "Withdrawal";
    case SERVICE_ACCOUNT_OPENING: return "Account Opening";
    case SERVICE_LOAN_ENQUIRY:    return "Loan Enquiry";
    default:                      return "Unknown";
    }
}

// Turn the user's menu number into a ServiceType.
// Any number outside 1..4 becomes SERVICE_UNKNOWN so the caller can re-ask.
ServiceType serviceFromChoice(int choice) {
    switch (choice) {
    case 1: return SERVICE_DEPOSIT;
    case 2: return SERVICE_WITHDRAWAL;
    case 3: return SERVICE_ACCOUNT_OPENING;
    case 4: return SERVICE_LOAN_ENQUIRY;
    default: return SERVICE_UNKNOWN;
    }
}

// ----------------------------------------------------------------------------
//  2. SMALL INPUT / OUTPUT HELPERS
// ----------------------------------------------------------------------------

// Remove spaces and the Windows line-ending character '\r' from both ends.
std::string trim(const std::string& text) {
    const std::string whitespace = " \t\r\n";
    std::size_t first = text.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return "";                       // the string was only whitespace
    }
    std::size_t last = text.find_last_not_of(whitespace);
    return text.substr(first, last - first + 1);
}

// Convert a whole number to text. (Written by hand with ostringstream so the
// code also builds on older compilers that do not have std::to_string.)
std::string intToString(int value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

// The current clock time as "HH:MM:SS", used as the customer's arrival time.
std::string currentTimeString() {
    std::time_t now = std::time(0);
    std::tm* local = std::localtime(&now);
    char buffer[16];
    if (local != 0 && std::strftime(buffer, sizeof(buffer), "%H:%M:%S", local) > 0) {
        return std::string(buffer);
    }
    return "--:--:--";
}

// Shorten text that is too long for a table column, adding "..." at the end.
std::string fitWidth(const std::string& text, std::size_t width) {
    if (text.size() <= width) {
        return text;
    }
    if (width <= 3) {
        return text.substr(0, width);
    }
    return text.substr(0, width - 3) + "...";
}

// Token numbers are shown with a "T" so they look like real bank tokens: T1.
std::string tokenLabel(int tokenNumber) {
    return "T" + intToString(tokenNumber);
}

// Read one full line of text. Returns false only if the input stream closed
// (for example the user pressed Ctrl+Z / Ctrl+D), so the program can stop.
bool readLine(const std::string& prompt, std::string& outText) {
    std::cout << prompt;
    std::cout.flush();
    if (!std::getline(std::cin, outText)) {
        return false;
    }
    outText = trim(outText);
    return true;
}

// Read a whole number, re-asking until the user types one.
// This is what makes "abc" or "5x" in the menu an invalid input instead of a
// silent crash or an endless loop.
bool readInt(const std::string& prompt, int& outValue) {
    while (true) {
        std::string line;
        if (!readLine(prompt, line)) {
            return false;                 // input stream closed
        }
        if (line.empty()) {
            std::cout << "  ! Please type a number.\n";
            continue;
        }

        std::istringstream parser(line);
        int value = 0;
        char extra = '\0';
        // Read a number, then make sure nothing else is left on the line.
        if ((parser >> value) && !(parser >> extra)) {
            outValue = value;
            return true;
        }
        std::cout << "  ! \"" << line << "\" is not a valid number. Try again.\n";
    }
}

// ----------------------------------------------------------------------------
//  3. THE DATA: one customer, and one node of the linked list
// ----------------------------------------------------------------------------
struct Customer {
    int         tokenNumber;   // auto-incremented: 1, 2, 3, ...
    std::string name;          // customer's name
    ServiceType service;       // what the customer came for
    std::string arrivalTime;   // time the token was issued, "HH:MM:SS"
};

// A node is one link of the queue chain. It stores one customer plus a
// pointer to the next node. The last node's next is NULL (0).
struct Node {
    Customer data;
    Node*    next;
};

// ----------------------------------------------------------------------------
//  4. THE QUEUE  (singly linked list, FIFO)
//
//     frontPtr -> [T1] -> [T2] -> [T3] <- rearPtr
//                  ^ first             ^ last
//
//     enqueue adds at the REAR  (new customer joins the end of the line)
//     dequeue removes from the FRONT (customer at the counter is served first)
// ----------------------------------------------------------------------------
class Queue {
public:
    Queue() : frontPtr(0), rearPtr(0), itemCount(0) {}

    // Free every node so the program does not leak memory when it ends.
    ~Queue() {
        clear();
    }

    // Add a customer at the rear of the queue.
    void enqueue(const Customer& customer) {
        Node* newNode = new Node;
        newNode->data = customer;
        newNode->next = 0;

        if (rearPtr == 0) {
            // Queue was empty: the new node is both front and rear.
            frontPtr = newNode;
        } else {
            // Link the old rear to the new node.
            rearPtr->next = newNode;
        }
        rearPtr = newNode;                  // the new node is now the rear
        ++itemCount;
    }

    // Remove the customer at the front. Returns false if the queue is empty.
    // The removed customer is copied into "removed" so the caller can show it.
    bool dequeue(Customer& removed) {
        if (frontPtr == 0) {
            return false;                   // nothing to serve
        }
        Node* oldest = frontPtr;
        removed = oldest->data;
        frontPtr = oldest->next;
        if (frontPtr == 0) {
            rearPtr = 0;                    // queue became empty
        }
        delete oldest;                      // free the served node
        --itemCount;
        return true;
    }

    // Look at the front customer without removing anyone.
    // Returns false if the queue is empty.
    bool peek(Customer& frontCustomer) const {
        if (frontPtr == 0) {
            return false;
        }
        frontCustomer = frontPtr->data;
        return true;
    }

    // True when nobody is waiting.
    bool isEmpty() const {
        return frontPtr == 0;
    }

    // How many customers are waiting.
    int size() const {
        return itemCount;
    }

    // Read-only access to the first node, used for displaying and searching
    // the whole queue without changing it. Returns 0 when the queue is empty.
    const Node* getFrontNode() const {
        return frontPtr;
    }

    // Remove every node (used by the destructor).
    void clear() {
        while (frontPtr != 0) {
            Node* doomed = frontPtr;
            frontPtr = frontPtr->next;
            delete doomed;
        }
        rearPtr = 0;
        itemCount = 0;
    }

private:
    Node* frontPtr;   // first in line  (served next)
    Node* rearPtr;    // last in line   (newest arrival)
    int   itemCount;  // number of waiting customers

    // Copying a queue would copy only the head pointer and then free the same
    // nodes twice, so copying is switched off on purpose.
    Queue(const Queue&);
    Queue& operator=(const Queue&);
};

// ----------------------------------------------------------------------------
//  5. THE TOKEN SYSTEM  (all the menu actions live here)
// ----------------------------------------------------------------------------
class TokenSystem {
public:
    TokenSystem() : lastIssuedToken(0), servedCount(0) {}

    // Main menu loop. Returns when the user picks Exit (or input closes).
    void run() {
        int choice = 0;
        do {
            printMenu();
            if (!readInt("Enter your choice (1-6): ", choice)) {
                std::cout << "\nInput closed. Exiting.\n";
                return;
            }
            switch (choice) {
            case 1: generateToken();              break;
            case 2: serveNextCustomer();          break;
            case 3: displayWaitingCustomers();    break;
            case 4: displayStatus();              break;
            case 5: searchCustomer();             break;
            case 6: std::cout << "\nExiting the token counter...\n"; break;
            default:
                std::cout << "\n  ! Invalid menu choice. Please enter a number from 1 to 6.\n";
            }
        } while (choice != 6);
    }

private:
    Queue waitingQueue;     // the line of waiting customers
    int   lastIssuedToken;  // highest token number given out so far
    int   servedCount;      // how many customers have been served

    // ---- menu shown on every loop -----------------------------------------
    void printMenu() const {
        std::cout << "\n"
                  << "=====================================================\n"
                  << "            BANK TOKEN MANAGEMENT SYSTEM\n"
                  << "=====================================================\n"
                  << "  1. Generate a new token\n"
                  << "  2. Serve next customer\n"
                  << "  3. Display all waiting customers\n"
                  << "  4. Display pending tokens and next token\n"
                  << "  5. Search customer position by token number\n"
                  << "  6. Exit\n"
                  << "-----------------------------------------------------\n";
    }

    // ---- (1) GENERATE A NEW TOKEN -----------------------------------------
    void generateToken() {
        std::cout << "\n--- Generate New Token ---\n";

        // Empty names are rejected, so a customer always has a name.
        std::string name;
        while (true) {
            if (!readLine("Customer name: ", name)) {
                std::cout << "\nInput closed.\n";
                return;
            }
            if (!name.empty()) {
                break;
            }
            std::cout << "  ! Name cannot be empty. Please type the customer's name.\n";
        }

        // Keep asking until the service is one of the four valid types.
        ServiceType service = SERVICE_UNKNOWN;
        while (service == SERVICE_UNKNOWN) {
            std::cout << "Service type:\n"
                      << "  1) Deposit\n"
                      << "  2) Withdrawal\n"
                      << "  3) Account Opening\n"
                      << "  4) Loan Enquiry\n";
            int choice = 0;
            if (!readInt("Choose service (1-4): ", choice)) {
                std::cout << "\nInput closed.\n";
                return;
            }
            service = serviceFromChoice(choice);
            if (service == SERVICE_UNKNOWN) {
                std::cout << "  ! Invalid service type. Please choose 1, 2, 3 or 4.\n";
            }
        }

        // Build the customer record, then join the back of the queue.
        Customer customer;
        customer.tokenNumber = ++lastIssuedToken;   // auto-increment from 1
        customer.name        = name;
        customer.service     = service;
        customer.arrivalTime = currentTimeString();

        waitingQueue.enqueue(customer);

        std::cout << "\n  Token issued : " << tokenLabel(customer.tokenNumber) << "\n"
                  << "  Customer     : " << customer.name << "\n"
                  << "  Service      : " << serviceToText(customer.service) << "\n"
                  << "  Arrived at   : " << customer.arrivalTime << "\n"
                  << "  Position     : " << waitingQueue.size()
                  << " of " << waitingQueue.size() << " in the queue\n";
    }

    // ---- (2) SERVE THE NEXT CUSTOMER --------------------------------------
    void serveNextCustomer() {
        std::cout << "\n--- Serve Next Customer ---\n";

        // Edge case: nothing to serve.
        if (waitingQueue.isEmpty()) {
            std::cout << "  There is no customer waiting in the queue right now.\n";
            return;
        }

        Customer served;
        if (!waitingQueue.dequeue(served)) {   // safety check (should not happen)
            std::cout << "  Could not serve a customer. The queue is empty.\n";
            return;
        }

        ++servedCount;
        std::cout << "  Now serving  : " << tokenLabel(served.tokenNumber) << "\n"
                  << "  Customer     : " << served.name << "\n"
                  << "  Service      : " << serviceToText(served.service) << "\n"
                  << "  Arrived at   : " << served.arrivalTime << "\n"
                  << "  Still waiting: " << waitingQueue.size() << " customer(s)\n";
    }

    // ---- (3) DISPLAY EVERY WAITING CUSTOMER (front to rear) ---------------
    void displayWaitingCustomers() const {
        std::cout << "\n--- Waiting Customers (front of the line first) ---\n";

        if (waitingQueue.isEmpty()) {
            std::cout << "  The queue is empty. No customers are waiting.\n";
            return;
        }

        std::cout << std::left
                  << std::setw(7)  << "Token"
                  << std::setw(22) << "Name"
                  << std::setw(18) << "Service"
                  << "Arrived\n"
                  << std::string(56, '-') << "\n";

        // Walk the linked list from front to rear without removing anyone.
        for (const Node* current = waitingQueue.getFrontNode();
             current != 0;
             current = current->next) {
            std::cout << std::left
                      << std::setw(7)  << tokenLabel(current->data.tokenNumber)
                      << std::setw(22) << fitWidth(current->data.name, 21)
                      << std::setw(18) << serviceToText(current->data.service)
                      << current->data.arrivalTime << "\n";
        }

        std::cout << std::string(56, '-') << "\n"
                  << "  Total waiting: " << waitingQueue.size() << "\n";
    }

    // ---- (4) PENDING COUNT, TOTALS AND THE NEXT TOKEN ---------------------
    void displayStatus() const {
        std::cout << "\n--- Token Counter Status ---\n";
        std::cout << "  Total tokens issued  : " << lastIssuedToken << "\n"
                  << "  Customers served     : " << servedCount << "\n"
                  << "  Customers pending    : " << waitingQueue.size() << "\n";

        Customer next;
        if (waitingQueue.peek(next)) {
            std::cout << "  Next token to serve  : " << tokenLabel(next.tokenNumber)
                      << " (" << next.name << " - " << serviceToText(next.service) << ")\n";
        } else {
            std::cout << "  Next token to serve  : none (the queue is empty)\n";
        }
    }

    // ---- (5) SEARCH A TOKEN'S POSITION IN THE QUEUE -----------------------
    void searchCustomer() const {
        std::cout << "\n--- Search Token ---\n";

        int tokenNumber = 0;
        if (!readInt("Enter token number (digits only, e.g. 3 for T3): ", tokenNumber)) {
            std::cout << "\nInput closed.\n";
            return;
        }

        if (tokenNumber <= 0 || tokenNumber > lastIssuedToken) {
            std::cout << "  Token T" << tokenNumber << " has not been issued yet.\n";
            return;
        }

        // Count positions from the front: 1 = next customer to be served.
        int position = 0;
        for (const Node* current = waitingQueue.getFrontNode();
             current != 0;
             current = current->next) {
            ++position;
            if (current->data.tokenNumber == tokenNumber) {
                std::cout << "  Token " << tokenLabel(tokenNumber) << " is at position "
                          << position << " of " << waitingQueue.size() << " in the queue.\n"
                          << "  Customer : " << current->data.name << "\n"
                          << "  Service  : " << serviceToText(current->data.service) << "\n"
                          << "  Arrived  : " << current->data.arrivalTime << "\n";
                if (position == 1) {
                    std::cout << "  This customer is next to be served.\n";
                } else {
                    std::cout << "  " << (position - 1)
                              << " customer(s) will be served before this one.\n";
                }
                return;
            }
        }

        // The token exists but is no longer in the queue, so it was served.
        std::cout << "  Token " << tokenLabel(tokenNumber)
                  << " is not waiting in the queue (that customer was already served).\n";
    }
};

// ----------------------------------------------------------------------------
//  6. PROGRAM ENTRY POINT
// ----------------------------------------------------------------------------
int main() {
    std::cout << "Welcome to the Bank Token Management System.\n";

    TokenSystem system;
    system.run();

    std::cout << "Thank you for using the Bank Token Management System. Goodbye!\n";
    return 0;
}

/* ============================================================================
   HOW THE QUEUE WORKS (FIFO)  -  viva notes
   ----------------------------------------------------------------------------
   FIFO = First In, First Out: the customer who arrived first is served first.
   The queue keeps two pointers:
       frontPtr -> the oldest node (the person at the counter right now)
       rearPtr  -> the newest node (the end of the line)

   enqueue  : create a node, attach it after rearPtr (or make it front and rear
              if the queue was empty), then move rearPtr to the new node.
   dequeue  : copy front node's customer out, move frontPtr to the next node,
              delete the old front node. If frontPtr becomes NULL the queue is
              empty, so rearPtr is reset to NULL as well.
   peek     : read frontPtr->data without changing the list.

   TIME COMPLEXITY (n = customers waiting)
       enqueue        O(1)   rearPtr means no traversal
       dequeue        O(1)   frontPtr means no traversal
       peek           O(1)
       isEmpty        O(1)
       size           O(1)   itemCount is kept up to date
       display / search  O(n)  the whole list is walked once
   SPACE COMPLEXITY: O(n) - one Node per waiting customer.
   ============================================================================ */
