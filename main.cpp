#include <climits>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

class LinkedList
{
    struct Node
    {
        int value;
        Node* next = nullptr;
        Node* prev = nullptr;
    };

    Node* head = nullptr;
    Node* tail = nullptr;
    int count = 0;
    int type;

    bool isDouble() const { return type == 2 || type == 4; }
    bool isRing() const { return type == 3 || type == 4; }

    void openRing()
    {
        if (!head) return;
        tail->next = nullptr;
        head->prev = nullptr;
    }

    void closeRing()
    {
        if (!head || !isRing()) return;
        tail->next = head;
        if (isDouble()) head->prev = tail;
    }

public:
    explicit LinkedList(int type) : type(type) {}
    ~LinkedList() { clear(); }

    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    int getType() const { return type; }

    void add(int value)
    {
        openRing();
        Node* node = new Node{value};
        if (!head)
        {
            head = tail = node;
        }
        else
        {
            tail->next = node;
            if (isDouble()) node->prev = tail;
            tail = node;
        }
        ++count;
        closeRing();
    }

    int remove(int value, bool all)
    {
        openRing();
        int removed = 0;
        Node* before = nullptr;
        Node* current = head;
        while (current)
        {
            Node* after = current->next;
            if (current->value == value && (all || removed == 0))
            {
                if (before) before->next = after;
                else head = after;
                if (after && isDouble()) after->prev = before;
                if (current == tail) tail = before;
                delete current;
                --count;
                ++removed;
            }
            else
            {
                before = current;
            }
            current = after;
        }
        closeRing();
        return removed;
    }

    vector<int> values() const
    {
        vector<int> result;
        Node* current = head;
        for (int i = 0; i < count; ++i)
        {
            result.push_back(current->value);
            current = current->next;
        }
        return result;
    }

    vector<int> find(int value) const
    {
        vector<int> positions;
        vector<int> data = values();
        for (size_t i = 0; i < data.size(); ++i)
            if (data[i] == value)
                positions.push_back(static_cast<int>(i) + 1);
        return positions;
    }

    void print() const
    {
        if (!head)
        {
            cout << "Spisok pust" << endl;
            return;
        }
        string arrow = isDouble() ? " <-> " : " -> ";
        Node* current = head;
        for (int i = 0; i < count; ++i)
        {
            if (i > 0) cout << arrow;
            cout << current->value;
            current = current->next;
        }
        if (isRing())
            cout << arrow << "(nachalo: " << head->value << ")";
        cout << endl;
    }

    void clear()
    {
        openRing();
        while (head)
        {
            Node* after = head->next;
            delete head;
            head = after;
        }
        tail = nullptr;
        count = 0;
    }
};

const vector<string> typeMarks = {">", "<>", ">0", "<>0"};

bool parseInt(const string& text, int& value)
{
    if (text.empty()) return false;
    char* end = nullptr;
    long long number = strtoll(text.c_str(), &end, 10);
    if (*end != '\0' || number < INT_MIN || number > INT_MAX) return false;
    value = static_cast<int>(number);
    return true;
}

bool parseElements(const string& text, vector<int>& result)
{
    result.clear();
    if (text.empty()) return true;
    size_t start = 0;
    while (true)
    {
        size_t comma = text.find(',', start);
        string part = text.substr(start, comma == string::npos ? string::npos : comma - start);
        int value = 0;
        if (!parseInt(part, value)) return false;
        result.push_back(value);
        if (comma == string::npos) return true;
        start = comma + 1;
    }
}

int fail(const string& message)
{
    cerr << "Oshibka: " << message << endl;
    cerr << "Primer: list -t 1 -c 3 -e 5,7,5" << endl;
    return 1;
}

bool readLine(const string& prompt, string& line)
{
    cout << prompt;
    if (!getline(cin, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}

bool readNumber(const string& prompt, int& value)
{
    string line;
    while (readLine(prompt, line))
    {
        if (parseInt(line, value)) return true;
        cout << "Nuzhno celoe chislo" << endl;
    }
    return false;
}

void saveList(const LinkedList& list, const string& fileName)
{
    ofstream file(fileName);
    if (!file)
    {
        cout << "Oshibka: fayl ne otkryt" << endl;
        return;
    }
    file << typeMarks[list.getType() - 1] << '\n';
    vector<int> data = list.values();
    for (size_t i = 0; i < data.size(); ++i)
        file << (i ? "," : "") << data[i];
    file << '\n';
    file.close();
    cout << (file ? "Spisok zapisan" : "Oshibka zapisi") << endl;
}

LinkedList* loadList(const string& fileName)
{
    ifstream file(fileName);
    if (!file) return nullptr;

    string mark, line;
    if (!getline(file, mark)) return nullptr;
    getline(file, line);
    if (!mark.empty() && mark.back() == '\r') mark.pop_back();
    if (!line.empty() && line.back() == '\r') line.pop_back();

    vector<int> data;
    if (!parseElements(line, data)) return nullptr;

    for (size_t i = 0; i < typeMarks.size(); ++i)
    {
        if (mark == typeMarks[i])
        {
            LinkedList* list = new LinkedList(static_cast<int>(i) + 1);
            for (int value : data) list->add(value);
            return list;
        }
    }
    return nullptr;
}

void printMenu()
{
    cout << "\n1 - dobavit element\n"
         << "2 - vyvesti spisok\n"
         << "3 - nayti element\n"
         << "4 - udalit pervoe vhozhdenie\n"
         << "5 - udalit vse vhozhdeniya\n"
         << "6 - udalit spisok\n"
         << "7 - zapisat v fayl\n"
         << "8 - schitat iz fayla\n"
         << "0 - vyhod\n";
}

int main(int argc, char* argv[])
{
    string typeText, countText, elementsText;
    bool hasType = false, hasCount = false, hasElements = false;

    for (int i = 1; i < argc; i += 2)
    {
        string key = argv[i];
        string* target = nullptr;
        bool* seen = nullptr;

        if (key == "-t") { target = &typeText; seen = &hasType; }
        else if (key == "-c") { target = &countText; seen = &hasCount; }
        else if (key == "-e") { target = &elementsText; seen = &hasElements; }
        else return fail("neizvestniy parametr " + key);

        if (*seen) return fail("parametr povtoryaetsya " + key);
        if (i + 1 >= argc) return fail("net znacheniya u " + key);
        *target = argv[i + 1];
        *seen = true;
    }

    if (!hasType || !hasCount || !hasElements)
        return fail("nuzhny parametry -t, -c i -e");

    int type = 0;
    int expected = 0;
    vector<int> elements;

    if (!parseInt(typeText, type) || type < 1 || type > 4)
        return fail("-t dolzhen byt ot 1 do 4");
    if (!parseInt(countText, expected) || expected < 0)
        return fail("-c dolzhen byt celym chislom ne menshe 0");
    if (!parseElements(elementsText, elements))
        return fail("-e: celye chisla cherez zapyatuyu");
    if (static_cast<int>(elements.size()) != expected)
        return fail("kolichestvo elementov ne sovpadaet s -c");

    LinkedList* list = new LinkedList(type);
    for (int value : elements) list->add(value);

    while (true)
    {
        printMenu();
        int choice = 0;
        if (!readNumber("Vash vybor: ", choice) || choice == 0) break;

        if (choice < 0 || choice > 8)
        {
            cout << "Net takogo punkta" << endl;
            continue;
        }

        if (!list && choice != 1 && choice != 8)
        {
            cout << "Oshibka: spiska net" << endl;
            continue;
        }

        int value = 0;
        string fileName;

        switch (choice)
        {
        case 1:
            if (!readNumber("Element: ", value)) break;
            if (!list) list = new LinkedList(type);
            list->add(value);
            cout << "Element dobavlen" << endl;
            break;
        case 2:
            list->print();
            break;
        case 3:
        {
            if (!readNumber("Element: ", value)) break;
            vector<int> positions = list->find(value);
            if (positions.empty())
            {
                cout << "Element ne nayden" << endl;
                break;
            }
            cout << "Pozicii:";
            for (int position : positions) cout << ' ' << position;
            cout << endl;
            break;
        }
        case 4:
        case 5:
            if (!readNumber("Element: ", value)) break;
            cout << "Udaleno: " << list->remove(value, choice == 5) << endl;
            break;
        case 6:
            delete list;
            list = nullptr;
            cout << "Spisok udalen" << endl;
            break;
        case 7:
            if (!readLine("Imya fayla: ", fileName)) break;
            saveList(*list, fileName);
            break;
        case 8:
            if (list)
            {
                cout << "Oshibka: spisok uzhe est, snachala udalite ego" << endl;
                break;
            }
            if (!readLine("Imya fayla: ", fileName)) break;
            list = loadList(fileName);
            cout << (list ? "Spisok schitan" : "Oshibka chteniya fayla") << endl;
            break;
        }
    }

    delete list;
    return 0;
}
