// Topic 11 - Smart pointers and RAII
// ----------------------------------
// RAII = "Resource Acquisition Is Initialisation": a resource is owned by an object;
// the constructor acquires it and the destructor releases it, even when an exception is thrown.
//
//   std::unique_ptr<T>  sole owner, cannot be copied, can be moved. Zero overhead. DEFAULT.
//   std::shared_ptr<T>  shared ownership with a reference count; freed when the last owner goes
//   std::weak_ptr<T>    non-owning observer of a shared_ptr; breaks reference cycles
//   make_unique / make_shared: never write 'new' yourself
//   custom deleters: unique_ptr<FILE, decltype(&fclose)>
//
//   shared_ptr control block:
//     sp1 --+                       +----------------------+
//           +--> object  <----------| strong count = 2     |
//     sp2 --+                       | weak count   = 1     |<-- wp (weak_ptr)
//                                   +----------------------+
#include "topics.hpp"

#include <cstdio>
#include <memory>
#include <vector>

namespace {
int g_alive = 0;

struct Device {
    std::string name;
    explicit Device(std::string n) : name(std::move(n)) { ++g_alive; }
    ~Device() { --g_alive; }
};

struct Node {                                 // parent <-> child links
    std::string name;
    std::vector<std::shared_ptr<Node>> children;
    std::weak_ptr<Node> parent;               // weak: no ownership cycle
    explicit Node(std::string n) : name(std::move(n)) { ++g_alive; }
    ~Node() { --g_alive; }
};

std::unique_ptr<Device> make_device(const std::string& n) { return std::make_unique<Device>(n); }  // factory
}  // namespace

void topic_11_smart_pointers_raii() {
    using learn::sub;
    learn::title("11 Smart pointers and RAII");
    g_alive = 0;

    sub("unique_ptr: single owner, freed automatically");
    {
        auto ecu = make_device("ECU");
        auto moved = std::move(ecu);               // ownership moves, no copy allowed
        std::cout << "  ecu is " << (ecu ? "set" : "empty") << ", moved owns " << moved->name << '\n';
        EXPECT(!ecu && g_alive == 1);
    }
    EXPECT(g_alive == 0);                          // destructor ran at end of scope

    sub("shared_ptr: reference counting");
    {
        auto a = std::make_shared<Device>("gateway");
        std::weak_ptr<Device> watcher = a;
        {
            auto b = a;
            std::cout << "  use_count = " << a.use_count() << '\n';
            EXPECT(a.use_count() == 2);
        }
        EXPECT(a.use_count() == 1 && !watcher.expired());
        a.reset();
        EXPECT(watcher.expired() && g_alive == 0);
    }

    sub("weak_ptr breaks parent/child cycles");
    {
        auto root = std::make_shared<Node>("root");
        auto child = std::make_shared<Node>("child");
        child->parent = root;
        root->children.push_back(child);
        if (auto p = child->parent.lock()) std::cout << "  child's parent is " << p->name << '\n';
    }
    EXPECT(g_alive == 0);                          // with shared_ptr both ways this would leak

    sub("custom deleter: RAII for a C FILE*");
    {
        std::unique_ptr<std::FILE, int (*)(std::FILE*)> f(std::fopen("learn_cpp_demo.txt", "w"), &std::fclose);
        if (f) std::fputs("closed automatically\n", f.get());
        EXPECT(f != nullptr);
    }                                              // fclose called here
    std::remove("learn_cpp_demo.txt");
}
