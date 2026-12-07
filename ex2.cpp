#include <cassert>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace std;

template <class T>
class BinaryHeap {
public:
    using Compare = bool (*)(const T&, const T&);

private:
    vector<T> items_;
    Compare comesFirst_;

    void siftUp(size_t index) {
        while (index > 0) {
            size_t parent = (index - 1) / 2;
            if (!comesFirst_(items_[index], items_[parent])) {
                break;
            }
            swap(items_[index], items_[parent]);
            index = parent;
        }
    }

    void siftDown(size_t index) {
        while (index < items_.size() / 2) {
            size_t child = 2 * index + 1;
            size_t right = child + 1;
            if (right < items_.size() && comesFirst_(items_[right], items_[child])) {
                child = right;
            }
            if (!comesFirst_(items_[child], items_[index])) {
                break;
            }
            swap(items_[index], items_[child]);
            index = child;
        }
    }

public:
    explicit BinaryHeap(Compare comesFirst) : comesFirst_(comesFirst) {}

    bool isEmpty() const { return items_.empty(); }
    size_t size() const { return items_.size(); }

    void push(T item) {
        items_.push_back(move(item));
        siftUp(items_.size() - 1);
    }

    const T& top() const {
        if (isEmpty()) {
            throw out_of_range("Heap is empty");
        }
        return items_.front();
    }

    T pop() {
        if (isEmpty()) {
            throw out_of_range("Heap is empty");
        }
        T result = move(items_.front());
        if (items_.size() > 1) {
            items_.front() = move(items_.back());
        }
        items_.pop_back();
        siftDown(0);
        return result;
    }
};

class Task {
private:
    int id_;
    string name_;
    int priority_;
    int deadline_;

public:
    Task(int id, string name, int priority, int deadline)
        : id_(id), name_(move(name)), priority_(priority), deadline_(deadline) {}

    int id() const { return id_; }
    const string& name() const { return name_; }
    int priority() const { return priority_; }
    int deadline() const { return deadline_; }
};

bool byPriority(const Task& a, const Task& b) {
    if (a.priority() != b.priority()) {
        return a.priority() > b.priority();
    }
    return a.id() < b.id();
}

bool byDeadline(const Task& a, const Task& b) {
    if (a.deadline() != b.deadline()) {
        return a.deadline() < b.deadline();
    }
    return a.id() < b.id();
}

class Scheduler {
public:
    using Compare = BinaryHeap<Task>::Compare;

private:
    BinaryHeap<Task> tasks_;
    unordered_set<int> usedIds_;

public:
    explicit Scheduler(Compare compare) : tasks_(compare) {}

    bool isEmpty() const { return tasks_.isEmpty(); }
    size_t size() const { return tasks_.size(); }

    void addTask(const Task& task) {
        auto inserted = usedIds_.insert(task.id());
        if (!inserted.second) {
            throw invalid_argument("Duplicate task ID");
        }
        try {
            tasks_.push(task);
        } catch (...) {
            usedIds_.erase(inserted.first);
            throw;
        }
    }

    Task nextTask() const {
        return tasks_.top();
    }

    Task executeNext() {
        return tasks_.pop();
    }

    vector<Task> executeAll() {
        vector<Task> executed;
        executed.reserve(size());
        while (!isEmpty()) {
            executed.push_back(executeNext());
        }
        return executed;
    }
};

void checkScheduler(const vector<Task>& tasks, Scheduler::Compare compare,
                    const vector<int>& expected) {
    Scheduler scheduler(compare);
    assert(scheduler.isEmpty());
    const vector<Task> emptyResult = scheduler.executeAll();
    assert(emptyResult.empty());
    try {
        scheduler.nextTask();
        assert(false && "Expected empty queue error");
    } catch (const out_of_range&) {
    }
    try {
        scheduler.executeNext();
        assert(false && "Expected empty queue error");
    } catch (const out_of_range&) {
    }

    for (const Task& task : tasks) {
        scheduler.addTask(task);
    }
    try {
        scheduler.addTask(tasks.front());
        assert(false && "Expected duplicate ID error");
    } catch (const invalid_argument&) {
    }

    assert(scheduler.nextTask().id() == expected.front());
    assert(scheduler.size() == tasks.size());
    Task first = scheduler.executeNext();
    assert(first.id() == expected.front());
    assert(scheduler.size() == tasks.size() - 1);

    vector<int> order{first.id()};
    for (const Task& task : scheduler.executeAll()) {
        order.push_back(task.id());
    }
    assert(order == expected);
    assert(scheduler.isEmpty() && scheduler.size() == 0);

    try {
        scheduler.addTask(first);
        assert(false && "Expected duplicate ID error after execution");
    } catch (const invalid_argument&) {
    }
}

bool smallerFirst(const int& a, const int& b) {
    return a < b;
}

void runTests(const vector<Task>& tasks) {
    BinaryHeap<int> heap(smallerFirst);
    assert(heap.isEmpty());
    for (int value : {4, 2, 7, 1, 2, 9, 3}) {
        heap.push(value);
    }
    assert(heap.size() == 7 && heap.top() == 1);
    for (int expected : {1, 2, 2, 3, 4, 7, 9}) {
        int value = heap.pop();
        assert(value == expected);
    }
    assert(heap.isEmpty());
    heap.push(42);
    int single = heap.pop();
    assert(single == 42 && heap.isEmpty());

    checkScheduler(tasks, byPriority, {2, 3, 1, 4});
    checkScheduler(tasks, byDeadline, {3, 4, 1, 2});
    cout << "[OK] All tests passed!\n\n";
}

void demonstrate(const vector<Task>& tasks, Scheduler::Compare compare, const char* rule) {
    Scheduler scheduler(compare);
    for (const Task& task : tasks) {
        scheduler.addTask(task);
    }

    cout << rule << '\n';
    cout << "Next: " << scheduler.nextTask().name()
              << " (waiting: " << scheduler.size() << ")\n";
    for (const Task& task : scheduler.executeAll()) {
        cout << "Executed #" << task.id() << ": " << task.name() << '\n';
    }

    try {
        scheduler.executeNext();
    } catch (const out_of_range&) {
        cout << "No tasks left.\n\n";
    }
}

int main() {
    const vector<Task> tasks{
        Task(3, "Prepare presentation", 5, 1),
        Task(4, "Send notes", 1, 1),
        Task(1, "Write report", 3, 3),
        Task(2, "Fix build", 5, 5)
    };

    runTests(tasks);
    demonstrate(tasks, byPriority, "Order by priority");
    demonstrate(tasks, byDeadline, "Order by deadline");
    return 0;
}
