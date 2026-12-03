// Zara Compiler - Week 1: Symbol Table (C++17)
// Supports Integer, Float, String, Array and Stack types with
// add / update / search / retrieve operations and nested scopes.
#pragma once
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace zara {

// ---------- errors ----------
struct SymbolTableError : std::runtime_error {      // base class
    using std::runtime_error::runtime_error;
};
struct DuplicateSymbolError : SymbolTableError { using SymbolTableError::SymbolTableError; };
struct UndefinedSymbolError : SymbolTableError { using SymbolTableError::SymbolTableError; };
struct InvalidSymbolError   : SymbolTableError { using SymbolTableError::SymbolTableError; };

// ---------- enums ----------
enum class Type { Int, Float, String, Array, Stack, Void };
enum class SymKind { Variable, Parameter, Function };

std::string toString(Type t);
std::string toString(SymKind k);
std::optional<Type> parseType(const std::string& s);   // "int" -> Type::Int ...

// ---------- a compile-time value (or "unknown") ----------
struct Value {
    enum class Kind { None, Int, Float, String, List };
    Kind kind = Kind::None;
    long long i = 0;
    double f = 0.0;
    std::string s;
    std::vector<Value> items;                           // for array / stack

    static Value none()                         { return Value{}; }
    static Value ofInt(long long v)             { Value x; x.kind = Kind::Int;    x.i = v; return x; }
    static Value ofFloat(double v)              { Value x; x.kind = Kind::Float;  x.f = v; return x; }
    static Value ofString(std::string v)        { Value x; x.kind = Kind::String; x.s = std::move(v); return x; }
    static Value ofList(std::vector<Value> v)   { Value x; x.kind = Kind::List;   x.items = std::move(v); return x; }

    bool isNone() const { return kind == Kind::None; }
    std::string repr() const;
};

// ---------- one symbol-table entry ----------
struct Symbol {
    std::string name;
    Type type = Type::Int;                  // function: its return type
    SymKind kind = SymKind::Variable;
    std::string scopeName = "global";       // filled in by the table
    int scopeLevel = 0;                     // filled in by the table
    int line = 0;                           // 0 = unknown
    Value value;                            // compile-time value, if known
    std::optional<Type> elementType;        // array / stack
    int size = -1;                          // array only (-1 = n/a)
    std::vector<std::pair<std::string, Type>> params;   // functions: (name, type)

    std::string typeLabel() const;          // e.g. array<int>[5]
};

// Fields that update() is allowed to change. The declared TYPE is not here,
// so it cannot be changed at all.
struct Changes {
    std::optional<Value> value;
    std::optional<int> size;
    std::optional<int> line;
};

// ---------- the table: a stack of scopes ----------
class SymbolTable {
public:
    SymbolTable();

    // scope management
    int level() const { return static_cast<int>(scopes_.size()) - 1; }
    const std::string& scopeName() const { return scopes_.back().name; }
    void enterScope(std::string name = "block");
    std::vector<Symbol> exitScope();                    // returns what the scope held

    // ADD      (throws Duplicate / Invalid)
    Symbol& add(Symbol s);

    // SEARCH   (nullptr when not found)
    Symbol*       lookupCurrent(const std::string& name);        // innermost scope only
    Symbol*       search(const std::string& name);               // inner -> outer
    const Symbol* search(const std::string& name) const;
    bool          contains(const std::string& name) const { return search(name) != nullptr; }

    // RETRIEVE (throws UndefinedSymbolError)
    Symbol& get(const std::string& name);

    // UPDATE   (throws Undefined / Invalid)
    Symbol& update(const std::string& name, const Changes& changes);

    // inspection
    std::vector<Symbol> symbolsInScope(int level = -1) const;    // -1 = current
    std::vector<Symbol> allSymbols() const;
    static std::string format(const std::vector<Symbol>& symbols);
    std::string display() const { return format(allSymbols()); }

private:
    struct Scope {
        std::string name;
        std::unordered_map<std::string, Symbol> table;   // hash table: O(1) average
        std::vector<std::string> order;                  // declaration order
    };
    std::vector<Scope> scopes_;                          // index 0 = global
};

}  // namespace zara
