// Topic 08 - STL containers
// -------------------------
//   Container          Structure               Access   Insert/erase              Use when
//   -----------------  ----------------------  -------  ------------------------  ------------------------------
//   array<T,N>         fixed contiguous         O(1)     n/a                       size known at compile time
//   vector<T>          growable contiguous      O(1)     O(1) at end, O(n) middle  DEFAULT CHOICE
//   deque<T>           blocks                   O(1)     O(1) both ends            queue with random access
//   list<T>            doubly linked            O(n)     O(1) with iterator        frequent middle splicing
//   map<K,V>/set<K>    red-black tree (sorted)  O(log n) O(log n)                  ordered keys, range queries
//   unordered_map/set  hash table               O(1) avg O(1) avg                  fast lookup, no order
//   stack/queue        adaptors                                                    LIFO / FIFO
//   priority_queue     binary heap              top O(1) push/pop O(log n)         scheduling, top-k
//
//   vector memory:  [ size used | spare capacity ]  - grows by ~1.5x-2x and moves elements
#include "topics.hpp"

#include <array>
#include <deque>
#include <list>
#include <map>
#include <queue>
#include <set>
#include <stack>
#include <unordered_map>
#include <vector>

void topic_08_stl_containers() {
    using learn::sub;
    learn::title("08 STL containers");

    sub("array and vector");
    std::array<int, 4> fixed{1, 2, 3, 4};
    std::vector<int> v;
    v.reserve(8);                                  // avoid re-allocations if you know the size
    for (int i = 0; i < 5; ++i) v.push_back(i * i);
    v.insert(v.begin() + 1, 100);
    v.pop_back();
    std::cout << "  fixed.size()=" << fixed.size() << " v.size()=" << v.size() << " v.capacity()=" << v.capacity()
              << " v.at(1)=" << v.at(1) << '\n';
    EXPECT(v.size() == 5 && v[1] == 100);
    bool threw = false;
    try { (void)v.at(99); } catch (const std::out_of_range&) { threw = true; }   // at() checks bounds, [] does not
    EXPECT(threw);

    sub("deque and list");
    std::deque<int> dq{2, 3};
    dq.push_front(1);
    dq.push_back(4);
    std::list<std::string> names{"b", "d"};
    names.push_front("a");
    names.insert(std::next(names.begin(), 2), "c");
    EXPECT(dq.front() == 1 && dq.back() == 4 && names.size() == 4 && *std::next(names.begin(), 2) == "c");

    sub("map (sorted) and unordered_map (hash)");
    std::map<std::string, int> ecu_ids{{"BCM", 0x740}, {"ABS", 0x7A0}, {"ECM", 0x7E0}};
    ecu_ids["TCU"] = 0x7E1;
    std::cout << "  sorted:";
    for (const auto& [name, id] : ecu_ids) std::cout << ' ' << name << "=0x" << std::hex << id << std::dec;
    std::cout << '\n';
    EXPECT(ecu_ids.begin()->first == "ABS");
    std::unordered_map<std::string, int> word_count;
    for (std::string w : {"can", "lin", "can", "eth", "can"}) ++word_count[w];
    EXPECT(word_count["can"] == 3 && word_count.contains("lin"));

    sub("set removes duplicates and keeps order");
    std::set<int> s{5, 1, 5, 3, 1};
    EXPECT(s.size() == 3 && *s.begin() == 1);

    sub("adaptors: stack, queue, priority_queue");
    std::stack<int> st;
    std::queue<int> q;
    std::priority_queue<std::pair<int, std::string>> tasks;   // largest priority first
    for (int i = 1; i <= 3; ++i) { st.push(i); q.push(i); }
    tasks.push({1, "log"});
    tasks.push({9, "brake"});
    tasks.push({5, "display"});
    std::cout << "  stack top " << st.top() << ", queue front " << q.front() << ", top task " << tasks.top().second << '\n';
    EXPECT(st.top() == 3 && q.front() == 1 && tasks.top().second == "brake");
}
