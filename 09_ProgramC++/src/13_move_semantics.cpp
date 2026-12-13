// Topic 13 - Move semantics and perfect forwarding
// ------------------------------------------------
// Concepts:
//   - lvalue: has a name/address (x).  rvalue: temporary (x + 1, f(), std::string("a"))
//   - T&& binds to rvalues: "I may steal from this object"
//   - std::move(x) is only a CAST to rvalue; the move constructor does the stealing.
//     After a move, the source is "valid but unspecified" - don't use its value.
//   - Return by value is cheap: copy elision (guaranteed for prvalues in C++17) / NRVO / move
//   - Pass "sink" parameters by value and move them into place
//   - Forwarding reference: template<class T> void f(T&& x) + std::forward<T>(x) keeps lvalue/rvalue-ness
//   - emplace_back constructs in place (forwards the arguments)
//
//   copy:  [a: "long text..."]  ->  [b: "long text..."]   (allocate + copy every byte)
//   move:  [a: "long text..."]  ->  [b: "long text..."]   (b takes a's pointer, a becomes empty)
#include "topics.hpp"

#include <utility>
#include <vector>

namespace {
struct Tracker {
    static inline int copies = 0, moves = 0;
    std::string payload;
    explicit Tracker(std::string p = "") : payload(std::move(p)) {}
    Tracker(const Tracker& o) : payload(o.payload) { ++copies; }
    Tracker(Tracker&& o) noexcept : payload(std::move(o.payload)) { ++moves; }
    Tracker& operator=(const Tracker&) = default;
    Tracker& operator=(Tracker&&) noexcept = default;
};

std::string kind(const std::string&) { return "lvalue"; }
std::string kind(std::string&&) { return "rvalue"; }

template <typename T>
std::string relay(T&& x) { return kind(std::forward<T>(x)); }     // perfect forwarding

class Message {
public:
    explicit Message(std::string text) : text_(std::move(text)) {}  // sink parameter: by value + move
    const std::string& text() const { return text_; }
private:
    std::string text_;
};

Tracker make_tracker() { return Tracker("built"); }                 // no copy, no move (elision)
}  // namespace

void topic_13_move_semantics() {
    using learn::sub;
    learn::title("13 Move semantics");
    Tracker::copies = Tracker::moves = 0;

    sub("copy vs move");
    Tracker a("a fairly long payload that lives on the heap");
    Tracker b = a;                  // copy
    Tracker c = std::move(a);       // move
    std::cout << "  copies=" << Tracker::copies << " moves=" << Tracker::moves
              << " source after move is empty: " << std::boolalpha << a.payload.empty() << '\n';
    EXPECT(Tracker::copies == 1 && Tracker::moves == 1);

    sub("copy elision on return");
    Tracker::copies = Tracker::moves = 0;
    Tracker t = make_tracker();
    EXPECT(Tracker::copies == 0 && Tracker::moves == 0 && t.payload == "built");

    sub("emplace_back vs push_back");
    std::vector<Tracker> v;
    v.reserve(4);
    Tracker::copies = Tracker::moves = 0;
    v.push_back(Tracker("tmp"));    // construct temporary, then move it in
    v.emplace_back("in place");     // construct directly inside the vector
    std::cout << "  moves=" << Tracker::moves << " copies=" << Tracker::copies << '\n';
    EXPECT(Tracker::moves == 1 && Tracker::copies == 0);

    sub("perfect forwarding keeps value category");
    std::string s = "x";
    std::cout << "  relay(s)=" << relay(s) << " relay(std::string{})=" << relay(std::string{}) << '\n';
    EXPECT(relay(s) == "lvalue" && relay(std::string("y")) == "rvalue");

    sub("sink parameter");
    std::string text = "status ok";
    Message m(std::move(text));
    EXPECT(m.text() == "status ok");
}
