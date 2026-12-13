// Topic 03 - Classes and objects
// ------------------------------
// Concepts:
//   - class vs struct: same thing, default access is private (class) / public (struct)
//   - Encapsulation: private data + public member functions that keep the object valid (invariant)
//   - Constructors (default, parameterised, delegating), member initialiser list, destructor
//   - this pointer, const member functions (do not modify the object)
//   - static members: shared by all objects of the class
//   - friend functions, explicit constructors (no surprise conversions)
//   - Object lifetime: constructed at definition, destroyed at end of scope (reverse order)
//
//   class BankAccount
//   +----------------------------+
//   | - owner_   : std::string   |  private: only member functions can touch
//   | - balance_ : long          |
//   | + deposit(amount)          |  public interface keeps balance_ >= 0
//   | + withdraw(amount) : bool  |
//   | + balance() const : long   |
//   +----------------------------+
#include "topics.hpp"

#include <vector>

namespace {
std::vector<std::string> g_log;   // records construction/destruction order

class BankAccount {
public:
    explicit BankAccount(std::string owner, long opening = 0)
        : owner_(std::move(owner)), balance_(opening < 0 ? 0 : opening) {   // member initialiser list
        ++open_accounts_;
        g_log.push_back("open " + owner_);
    }
    BankAccount() : BankAccount("anonymous") {}                              // delegating constructor
    ~BankAccount() {
        --open_accounts_;
        g_log.push_back("close " + owner_);
    }
    BankAccount(const BankAccount&) = delete;                                // accounts can't be copied
    BankAccount& operator=(const BankAccount&) = delete;

    void deposit(long amount) {
        if (amount > 0) balance_ += amount;
    }
    bool withdraw(long amount) {
        if (amount <= 0 || amount > balance_) return false;                  // invariant: never negative
        balance_ -= amount;
        return true;
    }
    long balance() const { return balance_; }                               // const: read-only
    const std::string& owner() const { return owner_; }
    static int open_accounts() { return open_accounts_; }

    friend std::ostream& operator<<(std::ostream& os, const BankAccount& a) {
        return os << a.owner_ << ": " << a.balance_;
    }

private:
    std::string owner_;
    long balance_;
    static inline int open_accounts_ = 0;                                    // one per class
};
}  // namespace

void topic_03_classes() {
    using learn::sub;
    learn::title("03 Classes");
    g_log.clear();

    sub("construction, invariants and const functions");
    {
        BankAccount a{"Asha", 1000};
        BankAccount b;                                    // delegating constructor
        a.deposit(500);
        bool ok = a.withdraw(2000);                       // refused: would go negative
        std::cout << "  " << a << " (withdraw 2000 ok? " << std::boolalpha << ok << ")\n";
        std::cout << "  " << b << ", open accounts: " << BankAccount::open_accounts() << '\n';
        EXPECT(a.balance() == 1500 && !ok);
        EXPECT(BankAccount::open_accounts() == 2);
    }                                                     // b destroyed first, then a

    sub("destruction order (reverse of construction)");
    for (const auto& line : g_log) std::cout << "  " << line << '\n';
    EXPECT(g_log.size() == 4 && g_log[2] == "close anonymous" && g_log[3] == "close Asha");
    EXPECT(BankAccount::open_accounts() == 0);
}
