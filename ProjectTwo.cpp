// ProjectTwo.cpp
// Advising Assistance Program for ABCU
// Author: Carla Nemley
// CS 300 – Project Two

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <limits>
#include <cctype>

using namespace std;

// -----------------------------
// Course structure
// I created this struct to store all the information for a single course.
// Each course has a course number, a name, and a list of prerequisite course numbers.
// -----------------------------
struct Course {
    string number;
    string name;
    vector<string> prerequisites;
};

// -----------------------------
// Convert string to uppercase
// I added this helper so the user can type course numbers in any case
// and the program will still find them correctly.
// -----------------------------
string toUpperCase(string text) {
    for (char& c : text) {
        c = toupper(static_cast<unsigned char>(c));
    }
    return text;
}

// -----------------------------
// Hash Table Implementation
// I chose a hash table because in Project One I determined it had the
// best average-case performance for searching courses by course number.
// I implemented chaining using linked lists to handle collisions.
// -----------------------------
class HashTable {
private:
    struct Node {
        Course course;
        Node* next;

        Node(const Course& c) {
            course = c;
            next = nullptr;
        }
    };

    vector<Node*> table;
    size_t capacity;

    // Hash function based on characters in the course number.
    // I multiply by 31 to reduce collisions.
    size_t hashFunction(const string& key) const {
        unsigned int hash = 0;
        for (char c : key) {
            hash = hash * 31 + toupper(static_cast<unsigned char>(c));
        }
        return hash % capacity;
    }

public:
    // Constructor initializes the table with a fixed size.
    HashTable(size_t size = 29) {
        capacity = size;
        table.resize(capacity, nullptr);
    }

    // Destructor clears all dynamically allocated memory.
    ~HashTable() {
        clear();
    }

    // Clears the entire hash table.
    void clear() {
        for (size_t i = 0; i < capacity; i++) {
            Node* current = table[i];
            while (current != nullptr) {
                Node* temp = current;
                current = current->next;
                delete temp;
            }
            table[i] = nullptr;
        }
    }

    // Insert a course into the hash table.
    // If the course already exists, I replace it.
    void insert(const Course& course) {
        size_t index = hashFunction(course.number);
        Node* current = table[index];

        while (current != nullptr) {
            if (current->course.number == course.number) {
                current->course = course;
                return;
            }
            current = current->next;
        }

        Node* newNode = new Node(course);
        newNode->next = table[index];
        table[index] = newNode;
    }

    // Search for a course by course number.
    // Returns a pointer to the course or nullptr if not found.
    Course* search(string courseNumber) {
        courseNumber = toUpperCase(courseNumber);
        size_t index = hashFunction(courseNumber);

        Node* current = table[index];
        while (current != nullptr) {
            if (current->course.number == courseNumber) {
                return &current->course;
            }
            current = current->next;
        }
        return nullptr;
    }

    // Returns all courses stored in the table.
    vector<Course> getAllCourses() const {
        vector<Course> courses;
        for (size_t i = 0; i < capacity; i++) {
            Node* current = table[i];
            while (current != nullptr) {
                courses.push_back(current->course);
                current = current->next;
            }
        }
        return courses;
    }
};

// -----------------------------
// Trim whitespace from both ends of a string.
// I use this to clean up CSV tokens before storing them.
// -----------------------------
string trim(const string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// -----------------------------
// Load courses from CSV file.
// This function reads each line, parses the course number, name,
// and prerequisites, and inserts the course into the hash table.
// I also added a validation step to warn if a prerequisite doesn't exist.
// -----------------------------
bool loadCourses(const string& fileName, HashTable& table) {
    ifstream file(fileName);

    if (!file.is_open()) {
        cout << "Error: Could not open file \"" << fileName << "\"." << endl;
        return false;
    }

    table.clear();
    string line;

    while (getline(file, line)) {
        if (line.empty()) continue;

        stringstream ss(line);
        string token;
        Course course;

        getline(ss, token, ',');
        course.number = toUpperCase(trim(token));

        getline(ss, token, ',');
        course.name = trim(token);

        // Read prerequisites
        while (getline(ss, token, ',')) {
            token = toUpperCase(trim(token));
            if (!token.empty()) {
                course.prerequisites.push_back(token);
            }
        }

        table.insert(course);
    }

    file.close();

    // Validate prerequisites
    vector<Course> courses = table.getAllCourses();
    for (const Course& c : courses) {
        for (const string& prereq : c.prerequisites) {
            if (table.search(prereq) == nullptr) {
                cout << "Warning: prerequisite " << prereq
                    << " for " << c.number << " was not found." << endl;
            }
        }
    }

    cout << "Courses loaded successfully." << endl;
    return true;
}

// -----------------------------
// Print all courses in sorted order.
// I sort by course number so the output matches the project requirements.
// -----------------------------
void printAllCourses(HashTable& table) {
    vector<Course> courses = table.getAllCourses();

    if (courses.empty()) {
        cout << "No courses loaded." << endl;
        return;
    }

    sort(courses.begin(), courses.end(),
        [](const Course& a, const Course& b) {
            return a.number < b.number;
        });

    cout << "\nCourse List\n-----------" << endl;
    for (const Course& course : courses) {
        cout << course.number << ", " << course.name << endl;
    }
    cout << endl;
}

// -----------------------------
// Print a single course and its prerequisites.
// I also print the prerequisite titles by looking them up in the hash table.
// -----------------------------
void printCourseInfo(HashTable& table, string courseNumber) {
    courseNumber = toUpperCase(trim(courseNumber));
    Course* course = table.search(courseNumber);

    if (course == nullptr) {
        cout << "Course not found." << endl;
        return;
    }

    cout << "\n" << course->number << ", " << course->name << endl;

    if (course->prerequisites.empty()) {
        cout << "Prerequisites: None" << endl;
        return;
    }

    cout << "Prerequisites:" << endl;
    for (const string& prereq : course->prerequisites) {
        Course* prereqCourse = table.search(prereq);
        if (prereqCourse != nullptr) {
            cout << "  " << prereqCourse->number << ", " << prereqCourse->name << endl;
        }
        else {
            cout << "  " << prereq << " (course not found)" << endl;
        }
    }
    cout << endl;
}

// -----------------------------
// Display menu options.
// -----------------------------
void displayMenu() {
    cout << "\n==============================\n";
    cout << " ABCU Advising Assistance Program\n";
    cout << "==============================\n";
    cout << "1. Load Data Structure\n";
    cout << "2. Print Course List\n";
    cout << "3. Print Course\n";
    cout << "9. Exit\n";
    cout << "==============================\n";
    cout << "Enter choice: ";
}

// -----------------------------
// Main program loop.
// I check for invalid input and make sure the user loads the data
// before trying to print courses.
// -----------------------------
int main() {
    HashTable courseTable;
    bool dataLoaded = false;
    int choice = 0;

    while (choice != 9) {
        displayMenu();

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input." << endl;
            continue;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
        case 1: {
            string fileName;
            cout << "Enter file name: ";
            getline(cin, fileName);
            dataLoaded = loadCourses(fileName, courseTable);
            break;
        }

        case 2:
            if (!dataLoaded) {
                cout << "Please load the data structure first." << endl;
            }
            else {
                printAllCourses(courseTable);
            }
            break;

        case 3:
            if (!dataLoaded) {
                cout << "Please load the data structure first." << endl;
            }
            else {
                string courseNumber;
                cout << "Enter course number: ";
                getline(cin, courseNumber);
                printCourseInfo(courseTable, courseNumber);
            }
            break;

        case 9:
            cout << "\nThank you for using the ABCU Advising Assistance Program!" << endl;
            break;

        default:
            cout << "Invalid choice." << endl;
        }
    }

    return 0;
}
