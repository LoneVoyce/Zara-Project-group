// Minimal self-contained test harness (no external libraries needed).
#include "symbol_table.hpp"
#include <iostream>

using namespace zara;

static int passed = 0, failed = 0;
#define CHECK(cond) do { if (cond) ++passed; else { ++failed; std::cout << "  FAIL line " << __LINE__ << ": " #cond "\n"; } } while (0)
#define CHECK_THROWS(expr, Ex) do { try { expr; ++failed; std::cout << "  FAIL line " << __LINE__ << ": no " #Ex "\n"; } \
    catch (const Ex&) { ++passed; } catch (...) { ++failed; std::cout << "  FAIL line " << __LINE__ << ": wrong exception\n"; } } while (0)

static Symbol mk(const std::string& n, Type t, SymKind k = SymKind::Variable) {
    Symbol s; s.name = n; s.type = t; s.kind = k; return s;
}
static Symbol mkArr(const std::string& n, int size, std::optional<Type> el = Type::Int) {
    Symbol s = mk(n, Type::Array); s.elementType = el; s.size = size; return s;
}
static Symbol mkStack(const std::string& n, std::optional<Type> el = Type::Int) {
    Symbol s = mk(n, Type::Stack); s.elementType = el; return s;
}
static Changes val(Value v) { Changes c; c.value = std::move(v); return c; }
static Value ints(std::initializer_list<long long> xs) {
    std::vector<Value> v; for (auto x : xs) v.push_back(Value::ofInt(x)); return Value::ofList(v);
}

static void test(const char* name, void (*fn)()) {
    int before = failed; fn();
    std::cout << (failed == before ? "ok    " : "FAIL  ") << name << '\n';
}

int main() {
    test("add all five types", [] {
        SymbolTable t;
        t.add(mk("a", Type::Int)); t.add(mk("b", Type::Float)); t.add(mk("c", Type::String));
        t.add(mkArr("d", 3)); t.add(mkStack("e", Type::Float));
        auto all = t.allSymbols();
        CHECK(all.size() == 5);
        CHECK(all[0].type == Type::Int && all[1].type == Type::Float && all[2].type == Type::String);
        CHECK(all[3].type == Type::Array && all[4].type == Type::Stack);
    });
    test("duplicate in same scope", [] {
        SymbolTable t; t.add(mk("x", Type::Int));
        CHECK_THROWS(t.add(mk("x", Type::Float)), DuplicateSymbolError);
    });
    test("shadowing and scope exit", [] {
        SymbolTable t; t.add(mk("x", Type::Int)); t.enterScope("f"); t.add(mk("x", Type::String));
        CHECK(t.search("x")->type == Type::String);
        t.exitScope();
        CHECK(t.search("x")->type == Type::Int);
    });
    test("local not visible after exit", [] {
        SymbolTable t; t.enterScope("f"); t.add(mk("tmp", Type::Int)); t.exitScope();
        CHECK(t.search("tmp") == nullptr);
        CHECK(!t.contains("tmp"));
    });
    test("cannot exit global scope", [] {
        SymbolTable t; CHECK_THROWS(t.exitScope(), SymbolTableError);
    });
    test("lookupCurrent sees only innermost scope", [] {
        SymbolTable t; t.add(mk("g", Type::Int)); t.enterScope("f");
        CHECK(t.lookupCurrent("g") == nullptr);
        CHECK(t.search("g") != nullptr);
    });
    test("get undefined", [] {
        SymbolTable t; CHECK_THROWS(t.get("nope"), UndefinedSymbolError);
    });
    test("update ok, int fits float", [] {
        SymbolTable t; t.add(mk("f", Type::Float));
        t.update("f", val(Value::ofInt(3)));
        CHECK(t.get("f").value.i == 3);
    });
    test("update type mismatch", [] {
        SymbolTable t; t.add(mk("s", Type::String));
        CHECK_THROWS(t.update("s", val(Value::ofInt(1))), InvalidSymbolError);
        CHECK(t.get("s").value.isNone());               // failed update changed nothing
    });
    test("float does not fit int", [] {
        SymbolTable t; t.add(mk("i", Type::Int));
        CHECK_THROWS(t.update("i", val(Value::ofFloat(1.5))), InvalidSymbolError);
    });
    test("array rules", [] {
        SymbolTable t;
        CHECK_THROWS(t.add(mkArr("a", -1)), InvalidSymbolError);               // bad size
        CHECK_THROWS(t.add(mkArr("b", 2, std::nullopt)), InvalidSymbolError);  // no element type
        CHECK_THROWS(t.add(mkArr("v", 2, Type::Void)), InvalidSymbolError);    // bad element type
        t.add(mkArr("c", 2));
        CHECK_THROWS(t.update("c", val(ints({1, 2, 3}))), InvalidSymbolError); // too many
        CHECK_THROWS(t.update("c", val(Value::ofList({Value::ofInt(1), Value::ofString("a")}))), InvalidSymbolError);
        t.update("c", val(ints({1, 2})));
        CHECK(t.get("c").value.items.size() == 2);
    });
    test("stack rules", [] {
        SymbolTable t;
        CHECK_THROWS(t.add(mkStack("s", std::nullopt)), InvalidSymbolError);
        t.add(mkStack("s")); t.update("s", val(ints({1, 2})));
        CHECK(t.get("s").value.items.size() == 2);
    });
    test("void variable rejected", [] {
        SymbolTable t; CHECK_THROWS(t.add(mk("z", Type::Void)), InvalidSymbolError);
    });
    test("function symbol", [] {
        SymbolTable t;
        Symbol f = mk("add", Type::Int, SymKind::Function);
        f.params = {{"a", Type::Int}, {"b", Type::Int}};
        t.add(f);
        CHECK(t.get("add").typeLabel() == "(int a, int b) -> int");
        CHECK_THROWS(t.update("add", val(Value::ofInt(1))), InvalidSymbolError);
    });
    test("update size only for arrays", [] {
        SymbolTable t; t.add(mk("i", Type::Int)); t.add(mkArr("a", 2));
        Changes c; c.size = 10;
        CHECK_THROWS(t.update("i", c), InvalidSymbolError);
        t.update("a", c);
        CHECK(t.get("a").size == 10);
    });
    test("scope metadata recorded", [] {
        SymbolTable t; t.enterScope("main"); Symbol& s = t.add(mk("v", Type::Int));
        CHECK(s.scopeName == "main" && s.scopeLevel == 1);
    });

    std::cout << "\n" << passed << " checks passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
