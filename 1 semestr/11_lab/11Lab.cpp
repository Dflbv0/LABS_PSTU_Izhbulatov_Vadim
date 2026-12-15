#include <charconv>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

struct SingleNode {
    string key;
    SingleNode* next = nullptr;
};

struct DoubleNode {
    string key;
    DoubleNode* next = nullptr;
    DoubleNode* prev = nullptr;
};

template<class Node>
class List {
    Node* head = nullptr;
    Node* tail = nullptr;
    size_t length = 0;

    // Связывает соседей, включая границы списка.
    void link(Node* left, Node* right) {
        if (left) left->next = right;
        else head = right;
        if (!right) tail = left;
        if constexpr (is_same_v<Node, DoubleNode>) {
            if (right) right->prev = left;
        }
    }

    Node* nextOf(Node* left) const {
        return left ? left->next : head;
    }

    void attach(Node* left, Node* node) {
        Node* right = nextOf(left);
        link(left, node);
        link(node, right);
        ++length;
    }

    Node* detachNext(Node* left) {
        Node* node = nextOf(left);
        link(left, node->next);
        --length;
        return node;
    }

    Node* beforeIndex(size_t index) const {
        if (index > length)
            throw invalid_argument("Индекс вне списка.");
        if (index == length) return tail;
        Node* left = nullptr;
        for (size_t i = 0; i < index; ++i) left = nextOf(left);
        return left;
    }

public:
    List() = default;
    List(const List&) = delete;
    List& operator=(const List&) = delete;
    ~List() { clear(); }

    void clear() {
        while (head) delete detachNext(nullptr);
    }

    bool empty() const { return head == nullptr; }
    const Node* first() const { return head; }
    const Node* last() const { return tail; }

    void pushFront(const string& key) {
        attach(nullptr, new Node{key});
    }

    void pushBack(const string& key) {
        attach(tail, new Node{key});
    }

    string popFront() {
        if (empty()) throw invalid_argument("Список пуст.");
        string key = head->key;
        delete detachNext(nullptr);
        return key;
    }

    void insertAt(size_t index, const string& key) {
        Node* left = beforeIndex(index);
        attach(left, new Node{key});
    }

    // Вставка относительно первого совпадения.
    void insertNear(const string& target, const string& key,
                    bool after) {
        Node* left = nullptr;
        for (Node* p = head; p; p = p->next) {
            if (p->key == target) {
                attach(after ? p : left, new Node{key});
                return;
            }
            left = p;
        }
        throw invalid_argument("Заданный ключ отсутствует.");
    }

    void insertRange(size_t index, const vector<string>& keys) {
        Node* left = beforeIndex(index);
        for (const string& key : keys) {
            Node* node = new Node{key};
            attach(left, node);
            left = node;
        }
    }

    void eraseRange(size_t index, size_t k) {
        Node* left = beforeIndex(index);
        if (k > length - index)
            throw invalid_argument("Не хватает элементов.");
        for (size_t i = 0; i < k; ++i) delete detachNext(left);
    }

    void insertionSort() {
        // end указывает на конец отсортированной части.
        Node* end = head;
        while (end && end->next) {
            Node* current = end->next;
            if (end->key <= current->key) {
                end = current;
            } else {
                Node* left = nullptr;
                Node* p = head;
                while (p->key <= current->key) {
                    left = p;
                    p = p->next;
                }
                attach(left, detachNext(end));
            }
        }
    }

    // Копируем только те узлы, которые были до удвоения.
    void doubleList() {
        const size_t originalLength = length;
        Node* p = head;
        for (size_t i = 0; i < originalLength; ++i) {
            pushBack(p->key);
            p = p->next;
        }
    }

    string contents() const {
        string result = "[";
        for (Node* p = head; p; p = p->next) {
            if (p != head) result += ' ';
            result += p->key;
        }
        return result + "]";
    }
};

// Вершина стека находится в начале списка.
template<class Node>
class Stack {
    List<Node> data;
public:
    bool empty() const { return data.empty(); }
    void push(const string& key) { data.pushFront(key); }
    string pop() { return data.popFront(); }
};

// В очередь добавляем в конец, извлекаем из начала.
template<class Node>
class Queue {
    List<Node> data;
public:
    bool empty() const { return data.empty(); }
    void enqueue(const string& key) { data.pushBack(key); }
    string dequeue() { return data.popFront(); }
};

template<class Node>
string stackOrder(const List<Node>& list) {
    Stack<Node> s;
    for (auto p = list.first(); p; p = p->next)
        s.push(p->key);

    string result = "[";
    while (!s.empty()) {
        result += s.pop();
        if (!s.empty()) result += ' ';
    }
    return result + "]";
}

template<class Node>
string queueOrder(const List<Node>& list) {
    Queue<Node> q;
    for (auto p = list.first(); p; p = p->next)
        q.enqueue(p->key);

    string result = "[";
    while (!q.empty()) {
        result += q.dequeue();
        if (!q.empty()) result += ' ';
    }
    return result + "]";
}

size_t number(const string& token) {
    size_t value = 0;
    const char* end = token.data() + token.size();
    auto result = from_chars(token.data(), end, value);
    if (result.ec != errc{} || result.ptr != end)
        throw invalid_argument("Нужно целое неотрицательное число.");
    return value;
}

template<class Node>
string execute(List<Node>& list, const vector<string>& words) {
    const string& cmd = words.front();
    size_t n = words.size();
    if (cmd == "start") {
        list.clear();
        for (size_t i = 1; i < n; ++i) list.pushBack(words[i]);
    } else if (cmd == "front" && n == 2) {
        list.pushFront(words[1]);
    } else if (cmd == "back" && n == 2) {
        list.pushBack(words[1]);
    } else if (cmd == "at" && n == 3) {
        list.insertAt(number(words[1]), words[2]);
    } else if ((cmd == "before" || cmd == "after") && n == 3) {
        list.insertNear(words[1], words[2], cmd == "after");
    } else if (cmd == "insert" && n >= 3) {
        if (number(words[2]) != n - 3)
            throw invalid_argument("Нужно ровно k ключей.");
        vector<string> keys(words.begin() + 3, words.end());
        list.insertRange(number(words[1]), keys);
    } else if (cmd == "erase" && n == 3) {
        list.eraseRange(number(words[1]), number(words[2]));
    } else if (cmd == "sort" && n == 1) {
        list.insertionSort();
    } else if (cmd == "double" && n == 1) {
        list.doubleList();
    } else if (cmd == "stack" && n == 1) {
        return stackOrder(list);
    } else if (cmd == "queue" && n == 1) {
        return queueOrder(list);
    } else if (cmd != "show" || n != 1) {
        throw invalid_argument("Проверьте команду и аргументы.");
    }
    return list.contents();
}

// Оставляем между столбцами не менее двух пробелов.
void column(const string& text, int width) {
    cout << text;
    for (unsigned char c : text)
        if ((c & 0xC0) != 0x80) --width;
    cout << string(width > 2 ? width : 2, ' ');
}

void run(istream& input, bool prompt) {
    List<SingleNode> single;
    List<DoubleNode> both;
    column("Команда", 16);
    column("Однонаправленный список", 35);
    cout << "Двунаправленный список\n";
    string line;
    while (true) {
        if (prompt) cout << "> " << flush;
        if (!getline(input, line)) break;
        istringstream stream(line);
        vector<string> words;
        for (string word; stream >> word;) words.push_back(word);
        if (words.empty()) continue;
        if (words.size() == 1 && words[0] == "exit") break;
        try {
            string a = execute(single, words);
            string b = execute(both, words);
            column(line, 16);
            column(a, 35);
            cout << b << '\n';
        } catch (const invalid_argument& error) {
            cout << "Ошибка: " << error.what() << '\n';
        }
    }
    cout << "Обратный обход по prev: [";
    for (auto p = both.last(); p; p = p->prev) {
        cout << p->key;
        if (p->prev) cout << ' ';
    }
    cout << "]\n";
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    cout << "stack (LIFO) и queue (FIFO) показывают порядок "
            "выдачи заявок.\n";
    if (argc == 1) {
        istringstream demo(
            "start D B F\nfront A\nback C\nat 2 E\nbefore B C\n"
            "after F D\ninsert 3 2 G B\nerase 1 2\n"
            "stack\nqueue\nshow\nsort\ndouble\n");
        cout << "Демонстрация. Индексы начинаются с нуля.\n";
        run(demo, false);
    } else if (argc == 2 && string(argv[1]) == "--input") {
        cout << "Индексы с нуля. Ключ — одно слово. Команды:\n"
             << "start [ключи], front X, back X, at i X,\n"
             << "before ключ X, after ключ X, insert i k [ключи],\n"
             << "erase i k, stack, queue, show, sort, double, exit.\n";
        run(cin, true);
    } else {
        cerr << "Запуск: 11Lab [--input]\n";
        return 1;
    }
    return 0;
}
