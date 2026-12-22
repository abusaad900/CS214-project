#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

struct Spot {
    string id;
    string zone;
    int row;
    int distance;
    bool occupied;
};

class HashTable {
private:
    struct Node {
        Spot data;
        Node* next;
        Node(const Spot& s) : data(s), next(nullptr) {}
    };

    static const int TABLE_SIZE = 101;
    Node* buckets[TABLE_SIZE];

    int hashFunction(const string& key) const {
        unsigned long hash = 0;
        for (char c : key) {
            hash = hash * 31 + static_cast<unsigned char>(c);
        }
        return static_cast<int>(hash % TABLE_SIZE);
    }

public:
    HashTable() {
        for (int i = 0; i < TABLE_SIZE; i++) {
            buckets[i] = nullptr;
        }
    }

    ~HashTable() {
        clear();
    }

    void clear() {
        for (int i = 0; i < TABLE_SIZE; i++) {
            Node* curr = buckets[i];
            while (curr != nullptr) {
                Node* temp = curr;
                curr = curr->next;
                delete temp;
            }
            buckets[i] = nullptr;
        }
    }

    bool insert(const Spot& s) {
        if (search(s.id) != nullptr) {
            return false;
        }
        int index = hashFunction(s.id);
        Node* newNode = new Node(s);
        newNode->next = buckets[index];
        buckets[index] = newNode;
        return true;
    }

    Spot* search(const string& id) const {
        int index = hashFunction(id);
        Node* curr = buckets[index];
        while (curr != nullptr) {
            if (curr->data.id == id) {
                return &curr->data;
            }
            curr = curr->next;
        }
        return nullptr;
    }

    bool remove(const string& id) {
        int index = hashFunction(id);
        Node* curr = buckets[index];
        Node* prev = nullptr;

        while (curr != nullptr) {
            if (curr->data.id == id) {
                if (prev == nullptr) {
                    buckets[index] = curr->next;
                } else {
                    prev->next = curr->next;
                }
                delete curr;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    vector<Spot> getAllSpots() const {
        vector<Spot> all;
        for (int i = 0; i < TABLE_SIZE; i++) {
            Node* curr = buckets[i];
            while (curr != nullptr) {
                all.push_back(curr->data);
                curr = curr->next;
            }
        }
        return all;
    }

    bool isEmpty() const {
        for (int i = 0; i < TABLE_SIZE; i++) {
            if (buckets[i] != nullptr) return false;
        }
        return true;
    }
};

class MinHeap {
private:
    vector<Spot> heap;

    void heapifyUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (heap[index].distance < heap[parent].distance) {
                swap(heap[index], heap[parent]);
                index = parent;
            } else {
                break;
            }
        }
    }

    void heapifyDown(int index) {
        int size = static_cast<int>(heap.size());
        while (true) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int smallest = index;

            if (left < size && heap[left].distance < heap[smallest].distance) {
                smallest = left;
            }
            if (right < size && heap[right].distance < heap[smallest].distance) {
                smallest = right;
            }
            if (smallest != index) {
                swap(heap[index], heap[smallest]);
                index = smallest;
            } else {
                break;
            }
        }
    }

public:
    void clear() {
        heap.clear();
    }

    bool isEmpty() const {
        return heap.empty();
    }

    void push(const Spot& s) {
        heap.push_back(s);
        heapifyUp(static_cast<int>(heap.size()) - 1);
    }

    bool popMin(Spot& outSpot) {
        if (heap.empty()) return false;
        outSpot = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty()) {
            heapifyDown(0);
        }
        return true;
    }
};

class WaitingQueue {
private:
    struct Node {
        string carInfo;
        Node* next;
        Node(const string& info) : carInfo(info), next(nullptr) {}
    };

    Node* frontPtr;
    Node* rearPtr;
    int count;

public:
    WaitingQueue() : frontPtr(nullptr), rearPtr(nullptr), count(0) {}

    ~WaitingQueue() {
        while (!isEmpty()) {
            string temp;
            dequeue(temp);
        }
    }

    bool isEmpty() const {
        return frontPtr == nullptr;
    }

    int size() const {
        return count;
    }

    void enqueue(const string& carInfo) {
        Node* newNode = new Node(carInfo);
        if (rearPtr == nullptr) {
            frontPtr = rearPtr = newNode;
        } else {
            rearPtr->next = newNode;
            rearPtr = newNode;
        }
        count++;
    }

    bool dequeue(string& outCarInfo) {
        if (isEmpty()) return false;
        Node* temp = frontPtr;
        outCarInfo = temp->carInfo;
        frontPtr = frontPtr->next;
        if (frontPtr == nullptr) {
            rearPtr = nullptr;
        }
        delete temp;
        count--;
        return true;
    }

    void print() const {
        if (isEmpty()) {
            cout << "Waiting queue is empty.\n";
            return;
        }
        cout << "Waiting Queue (" << count << " car(s)):\n";
        Node* curr = frontPtr;
        int pos = 1;
        while (curr != nullptr) {
            cout << "  " << pos++ << ". " << curr->carInfo << "\n";
            curr = curr->next;
        }
    }
};

class ParkingSystem {
private:
    HashTable table;
    MinHeap availableHeap;
    WaitingQueue waitingQueue;
    string filename;

    bool getNearestAvailableSpot(Spot& result) {
        Spot candidate;
        while (availableHeap.popMin(candidate)) {
            Spot* realSpot = table.search(candidate.id);
            if (realSpot != nullptr &&
                !realSpot->occupied &&
                realSpot->distance == candidate.distance) {
                result = *realSpot;
                return true;
            }
        }
        return false;
    }

  void loadDefaultSpots() {
        vector<Spot> defaults = {
            {"A1", "A", 1, 10, false},
            {"A4", "A", 1, 25, false},
            {"A8", "A", 2, 45, false},
            {"B3", "B", 1, 18, false},
            {"B6", "B", 2, 32, false},
            {"B7", "B", 2, 38, false},
            {"C2", "C", 1, 15, false}
        };
        for (const Spot& s : defaults) {
            table.insert(s);
            if (!s.occupied) {
                availableHeap.push(s);
            }
        }
        saveToFile();
    }

    static void printSpotRow(const Spot& s) {
        cout << left
             << setw(8)  << s.id
             << setw(8)  << s.zone
             << setw(6)  << s.row
             << setw(14) << (to_string(s.distance) + " m")
             << (s.occupied ? "Occupied" : "Available")
             << "\n";
    }

public:
    ParkingSystem(const string& file = "parking_data.txt") : filename(file) {
        loadFromFile();
    }

    void loadFromFile() {
        table.clear();
        availableHeap.clear();

        ifstream fin(filename);
        if (!fin.is_open()) {
            loadDefaultSpots();
            return;
        }

        string line;
        int loadedCount = 0;
        while (getline(fin, line)) {
            if (line.empty()) continue;

            stringstream ss(line);
            string id, zone, rowStr, distStr, occStr;

            if (getline(ss, id, ',') &&
                getline(ss, zone, ',') &&
                getline(ss, rowStr, ',') &&
                getline(ss, distStr, ',') &&
                getline(ss, occStr, ',')) {
                Spot s;
                s.id = id;
                s.zone = zone;
                s.row = stoi(rowStr);
                s.distance = stoi(distStr);
                s.occupied = (occStr == "1");

                table.insert(s);
                if (!s.occupied) {
                    availableHeap.push(s);
                }
                loadedCount++;
            }
        }
        fin.close();

        if (loadedCount == 0) {
            loadDefaultSpots();
        }
    }

    void saveToFile() const {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cout << "Error: Could not save data to " << filename << "\n";
            return;
        }

        vector<Spot> all = table.getAllSpots();
        for (const Spot& s : all) {
            fout << s.id << ","
                 << s.zone << ","
                 << s.row << ","
                 << s.distance << ","
                 << (s.occupied ? 1 : 0) << "\n";
        }
        fout.close();
    }

    void findNearestSpot() {
        Spot nearest;
        if (!getNearestAvailableSpot(nearest)) {
            cout << "\nParking lot is FULL! No available spots right now.\n";
            cout << "Would you like to join the waiting queue? (y/n): ";
            char choice;
            cin >> choice;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (choice == 'y' || choice == 'Y') {
                string carInfo;
                cout << "Enter driver name or plate number: ";
                getline(cin, carInfo);
                if (!carInfo.empty()) {
                    waitingQueue.enqueue(carInfo);
                    cout << "Added '" << carInfo << "' to the waiting queue (Position: "
                         << waitingQueue.size() << ").\n";
                }
            }
            return;
        }

        Spot* realSpot = table.search(nearest.id);
        realSpot->occupied = true;
        saveToFile();

        cout << "\n>>> Nearest Available Spot Assigned <<<\n";
        cout << "Zone " << realSpot->zone
             << ", Row " << realSpot->row
             << ", Spot " << realSpot->id
             << " (" << realSpot->distance << " m from entrance)\n";
        cout << "Status updated to: Occupied\n";
    }

    void releaseSpot(const string& id) {
        Spot* s = table.search(id);
        if (s == nullptr) {
            cout << "Spot ID '" << id << "' not found.\n";
            return;
        }
        if (!s->occupied) {
            cout << "Spot '" << id << "' is already available.\n";
            return;
        }

        if (!waitingQueue.isEmpty()) {
            string nextCar;
            waitingQueue.dequeue(nextCar);
            s->occupied = true;
            saveToFile();
            cout << "Spot '" << id << "' vacated and immediately assigned to waiting car: "
                 << nextCar << "\n";
        } else {
            s->occupied = false;
            availableHeap.push(*s);
            saveToFile();
            cout << "Spot '" << id << "' is now Available.\n";
        }
    }

    void addSpot(const Spot& s) {
        if (!table.insert(s)) {
            cout << "Error: Spot ID '" << s.id << "' already exists.\n";
            return;
        }
        if (!s.occupied) {
            availableHeap.push(s);
        }
        saveToFile();
        cout << "Spot '" << s.id << "' added successfully.\n";
    }

    void editSpot(const string& id, const string& newZone, int newRow, int newDist, bool newOccupied) {
        Spot* s = table.search(id);
        if (s == nullptr) {
            cout << "Spot ID '" << id << "' not found.\n";
            return;
        }

        s->zone = newZone;
        s->row = newRow;
        s->distance = newDist;
        s->occupied = newOccupied;

        if (!s->occupied) {
            availableHeap.push(*s);
        }
        saveToFile();
        cout << "Spot '" << id << "' updated successfully.\n";
    }

    void deleteSpot(const string& id) {
        if (!table.remove(id)) {
            cout << "Spot ID '" << id << "' not found.\n";
            return;
        }
        saveToFile();
        cout << "Spot '" << id << "' deleted successfully.\n";
    }

    void searchSpot(const string& id) const {
        Spot* s = table.search(id);
        if (s == nullptr) {
            cout << "Spot ID '" << id << "' not found.\n";
            return;
        }
        cout << "\nSpot Found:\n";
        cout << left
             << setw(8)  << "ID"
             << setw(8)  << "Zone"
             << setw(6)  << "Row"
             << setw(14) << "Distance"
             << "Status\n";
        printSpotRow(*s);
    }

    void printSpots(int filter) const {
        vector<Spot> all = table.getAllSpots();
        if (all.empty()) {
            cout << "No parking spots in the system.\n";
            return;
        }

        cout << "\n" << left
             << setw(8)  << "ID"
             << setw(8)  << "Zone"
             << setw(6)  << "Row"
             << setw(14) << "Distance"
             << "Status\n";
        cout << string(48, '-') << "\n";

        int printed = 0;
        for (const Spot& s : all) {
            if (filter == 2 && s.occupied) continue;
            if (filter == 3 && !s.occupied) continue;
            printSpotRow(s);
            printed++;
        }

        if (printed == 0) {
            cout << "No matching spots found.\n";
        }
        cout << "Total shown: " << printed << "\n";
    }

    void printWaitingQueue() const {
        cout << "\n";
        waitingQueue.print();
    }
};

int readInt(const string& prompt, int minVal = 0) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= minVal) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "Invalid input. Please enter a number >= " << minVal << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readLine(const string& prompt) {
    string input;
    while (true) {
        cout << prompt;
        getline(cin, input);
        if (!input.empty()) return input;
        cout << "Input cannot be empty. Try again.\n";
    }
}

int main() {
    ParkingSystem system("parking_data.txt");
    int choice;

    while (true) {
        cout << "\n========================================\n";
        cout << "     SMART PARKING MANAGEMENT SYSTEM    \n";
        cout << "========================================\n";
        cout << "1. Find me a spot (Nearest Available)\n";
        cout << "2. Release a spot (Car leaves)\n";
        cout << "3. Add a new spot\n";
        cout << "4. Edit a spot\n";
        cout << "5. Delete a spot\n";
        cout << "6. Search spot by ID\n";
        cout << "7. Print spots (All / Available / Occupied)\n";
        cout << "8. Show waiting queue\n";
        cout << "9. Exit (Save & Close)\n";
        cout << "----------------------------------------\n";

        choice = readInt("Choose an option (1-9): ", 1);

        if (choice == 1) {
            system.findNearestSpot();
        }
        else if (choice == 2) {
            string id = readLine("Enter Spot ID to release: ");
            system.releaseSpot(id);
        }
        else if (choice == 3) {
            Spot s;
            s.id = readLine("Enter Spot ID (e.g. A103): ");
            s.zone = readLine("Enter Zone (e.g. A, B, C): ");
            s.row = readInt("Enter Row number: ", 1);
            s.distance = readInt("Enter Distance from entrance (meters): ", 1);
            int occ = readInt("Status (0 = Available, 1 = Occupied): ", 0);
            s.occupied = (occ == 1);
            system.addSpot(s);
        }
        else if (choice == 4) {
            string id = readLine("Enter Spot ID to edit: ");
            string newZone = readLine("Enter new Zone: ");
            int newRow = readInt("Enter new Row number: ", 1);
            int newDist = readInt("Enter new Distance (meters): ", 1);
            int occ = readInt("New Status (0 = Available, 1 = Occupied): ", 0);
            system.editSpot(id, newZone, newRow, newDist, occ == 1);
        }
        else if (choice == 5) {
            string id = readLine("Enter Spot ID to delete: ");
            system.deleteSpot(id);
        }
        else if (choice == 6) {
            string id = readLine("Enter Spot ID to search: ");
            system.searchSpot(id);
        }
        else if (choice == 7) {
            cout << "  1. All spots\n";
            cout << "  2. Available spots only\n";
            cout << "  3. Occupied spots only\n";
            int filter = readInt("Choose print option (1-3): ", 1);
            if (filter > 3) filter = 1;
            system.printSpots(filter);
        }
        else if (choice == 8) {
            system.printWaitingQueue();
        }
        else if (choice == 9) {
            system.saveToFile();
            cout << "Data saved to parking_data.txt. Goodbye!\n";
            break;
        }
        else {
            cout << "Please choose a valid option between 1 and 9.\n";
        }
    }

    return 0;
}
