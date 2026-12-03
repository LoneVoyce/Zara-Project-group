#include "symbol_table.hpp"
#include <iomanip>
#include <sstream>

namespace zara {

// ---------- helpers ----------
std::string toString(Type t) {
    switch (t) {
        case Type::Int:    return "int";
        case Type::Float:  return "float";
        case Type::String: return "string";
        case Type::Array:  return "array";
        case Type::Stack:  return "stack";
        case Type::Void:   return "void";
    }
    return "?";
}

std::string toString(SymKind k) {
    switch (k) {
        case SymKind::Variable:  return "variable";
        case SymKind::Parameter: return "parameter";
        case SymKind::Function:  return "function";
    }
    return "?";
}

std::optional<Type> parseType(const std::string& s) {
    if (s == "int")    return Type::Int;
    if (s == "float")  return Type::Float;
    if (s == "string") return Type::String;
    if (s == "array")  return Type::Array;
    if (s == "stack")  return Type::Stack;
    if (s == "void")   return Type::Void;
    return std::nullopt;
}

static bool isBasic(Type t) { return t == Type::Int || t == Type::Float || t == Type::String; }

std::string Value::repr() const {
    std::ostringstream out;
    switch (kind) {
        case Kind::None:   return "";
        case Kind::Int:    out << i; break;
        case Kind::Float:  out << f; break;
        case Kind::String: out << '"' << s << '"'; break;
        case Kind::List:
            out << '[';
            for (size_t k = 0; k < items.size(); ++k) out << (k ? ", " : "") << items[k].repr();
            out << ']';
            break;
    }
    return out.str();
}

std::string Symbol::typeLabel() const {
    if (kind == SymKind::Function) {
        std::string sig;
        for (size_t k = 0; k < params.size(); ++k)
            sig += (k ? ", " : "") + toString(params[k].second) + " " + params[k].first;
        return "(" + sig + ") -> " + toString(type);
    }
    if (type == Type::Array)
        return "array<" + toString(*elementType) + ">[" + std::to_string(size) + "]";
    if (type == Type::Stack)
        return "stack<" + toString(*elementType) + ">";
    return toString(type);
}

// Does a single (non-list) value fit a basic type? An int fits a float.
static bool basicFits(Type t, const Value& v) {
    switch (t) {
        case Type::Int:    return v.kind == Value::Kind::Int;
        case Type::Float:  return v.kind == Value::Kind::Int || v.kind == Value::Kind::Float;
        case Type::String: return v.kind == Value::Kind::String;
        default:           return false;
    }
}

// Does `v` fit the declared type? "No value" always fits.
static bool valueMatches(Type t, const std::optional<Type>& elem, const Value& v) {
    if (v.isNone()) return true;
    if (isBasic(t)) return basicFits(t, v);
    if (t == Type::Array || t == Type::Stack) {
        if (v.kind != Value::Kind::List || !elem) return false;
        for (const Value& item : v.items)
            if (!basicFits(*elem, item)) return false;
        return true;
    }
    return false;
}

// ---------- SymbolTable ----------
SymbolTable::SymbolTable() { scopes_.push_back(Scope{"global", {}, {}}); }

void SymbolTable::enterScope(std::string name) {
    scopes_.push_back(Scope{std::move(name), {}, {}});
}

std::vector<Symbol> SymbolTable::exitScope() {
    if (level() == 0) throw SymbolTableError("Cannot exit the global scope");
    std::vector<Symbol> held;
    for (const auto& n : scopes_.back().order) held.push_back(scopes_.back().table.at(n));
    scopes_.pop_back();
    return held;
}

Symbol& SymbolTable::add(Symbol s) {
    Scope& cur = scopes_.back();

    auto dup = cur.table.find(s.name);
    if (dup != cur.table.end()) {
        std::string msg = "'" + s.name + "' already declared in scope '" + cur.name + "'";
        if (dup->second.line) msg += " (line " + std::to_string(dup->second.line) + ")";
        throw DuplicateSymbolError(msg);
    }

    if (s.kind == SymKind::Function) {
        if (!isBasic(s.type) && s.type != Type::Void)
            throw InvalidSymbolError("Function '" + s.name + "' has bad return type '" + toString(s.type) + "'");
    } else {
        if (s.type == Type::Void)
            throw InvalidSymbolError("'" + s.name + "' cannot have type void");
        if (s.type == Type::Array || s.type == Type::Stack) {
            if (!s.elementType || !isBasic(*s.elementType))
                throw InvalidSymbolError("'" + s.name + "': " + toString(s.type) + " needs element type int/float/string");
        }
        if (s.type == Type::Array && s.size <= 0)
            throw InvalidSymbolError("'" + s.name + "': array needs a positive integer size");
        if (!valueMatches(s.type, s.elementType, s.value))
            throw InvalidSymbolError("'" + s.name + "': value " + s.value.repr() + " does not match type " + toString(s.type));
        if (s.type == Type::Array && s.value.kind == Value::Kind::List &&
            static_cast<int>(s.value.items.size()) > s.size)
            throw InvalidSymbolError("'" + s.name + "': " + std::to_string(s.value.items.size()) +
                                     " initialisers for size " + std::to_string(s.size));
    }

    s.scopeName = cur.name;
    s.scopeLevel = level();
    cur.order.push_back(s.name);
    return cur.table.emplace(s.name, std::move(s)).first->second;
}

Symbol* SymbolTable::lookupCurrent(const std::string& name) {
    auto it = scopes_.back().table.find(name);
    return it == scopes_.back().table.end() ? nullptr : &it->second;
}

const Symbol* SymbolTable::search(const std::string& name) const {
    for (auto sc = scopes_.rbegin(); sc != scopes_.rend(); ++sc) {      // innermost first
        auto it = sc->table.find(name);
        if (it != sc->table.end()) return &it->second;
    }
    return nullptr;
}

Symbol* SymbolTable::search(const std::string& name) {
    return const_cast<Symbol*>(static_cast<const SymbolTable*>(this)->search(name));
}

Symbol& SymbolTable::get(const std::string& name) {
    Symbol* s = search(name);
    if (!s) throw UndefinedSymbolError("'" + name + "' is not declared in any visible scope");
    return *s;
}

Symbol& SymbolTable::update(const std::string& name, const Changes& c) {
    Symbol& sym = get(name);

    if (c.value) {
        if (sym.kind == SymKind::Function)
            throw InvalidSymbolError("'" + name + "' is a function; it cannot hold a value");
        if (!valueMatches(sym.type, sym.elementType, *c.value))
            throw InvalidSymbolError("Cannot assign " + c.value->repr() + " to '" + name +
                                     "' of type " + sym.typeLabel());
        int limit = c.size.value_or(sym.size);
        if (sym.type == Type::Array && c.value->kind == Value::Kind::List &&
            limit > 0 && static_cast<int>(c.value->items.size()) > limit)
            throw InvalidSymbolError("'" + name + "': " + std::to_string(c.value->items.size()) +
                                     " elements exceed size " + std::to_string(limit));
    }
    if (c.size) {
        if (sym.type != Type::Array)
            throw InvalidSymbolError("'" + name + "' is not an array; size is meaningless");
        if (*c.size <= 0)
            throw InvalidSymbolError("Array size must be a positive integer");
    }

    // all checks passed: apply
    if (c.value) sym.value = *c.value;
    if (c.size)  sym.size = *c.size;
    if (c.line)  sym.line = *c.line;
    return sym;
}

std::vector<Symbol> SymbolTable::symbolsInScope(int lvl) const {
    if (lvl < 0) lvl = level();
    std::vector<Symbol> out;
    for (const auto& n : scopes_.at(lvl).order) out.push_back(scopes_[lvl].table.at(n));
    return out;
}

std::vector<Symbol> SymbolTable::allSymbols() const {
    std::vector<Symbol> out;
    for (size_t l = 0; l < scopes_.size(); ++l)
        for (const auto& s : symbolsInScope(static_cast<int>(l))) out.push_back(s);
    return out;
}

std::string SymbolTable::format(const std::vector<Symbol>& symbols) {
    std::ostringstream o;
    o << std::left << std::setw(12) << "NAME" << std::setw(10) << "KIND" << std::setw(42) << "TYPE"
      << std::setw(12) << "SCOPE" << std::setw(5) << "LVL" << std::setw(6) << "LINE" << "VALUE\n"
      << std::string(94, '-') << '\n';
    for (const auto& s : symbols) {
        o << std::left << std::setw(12) << s.name << std::setw(10) << toString(s.kind)
          << std::setw(42) << s.typeLabel() << std::setw(12) << s.scopeName
          << std::setw(5) << s.scopeLevel << std::setw(6) << (s.line ? std::to_string(s.line) : "")
          << s.value.repr() << '\n';
    }
    std::string r = o.str();
    if (!r.empty()) r.pop_back();
    return r;
}

}  // namespace zara
