// Week 1 demo: loads sample.zara into the symbol table and exercises every operation.
// NOTE: the real lexer (Week 2) and parser (Week 3) do not exist yet, so loadProgram()
// is a tiny line-based declaration reader used only to drive the table.
#include "symbol_table.hpp"
#include <fstream>
#include <functional>
#include <iostream>
#include <regex>
#include <sstream>

using namespace zara;

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

// literal text -> Value (None when it is an expression, unknown at compile time)
static Value literal(const std::string& t) {
    static const std::regex I(R"(-?\d+)"), F(R"(-?\d+\.\d+)"), S(R"("[^"]*")");
    if (std::regex_match(t, I)) return Value::ofInt(std::stoll(t));
    if (std::regex_match(t, F)) return Value::ofFloat(std::stod(t));
    if (std::regex_match(t, S)) return Value::ofString(t.substr(1, t.size() - 2));
    return Value::none();
}

static void loadProgram(const std::string& path, SymbolTable& table) {
    static const std::regex DECL (R"(^(int|float|string)\s+(\w+)\s*(?:=\s*(.+?))?\s*;$)");
    static const std::regex ARRAY(R"(^array<(int|float|string)>\s+(\w+)\s*\[(\d+)\]\s*;$)");
    static const std::regex STACK(R"(^stack<(int|float|string)>\s+(\w+)\s*;$)");
    static const std::regex FUNC (R"(^func\s+(int|float|string|void)\s+(\w+)\s*\((.*)\)\s*\{$)");

    std::ifstream in(path);
    if (!in) { std::cerr << "cannot open " << path << '\n'; std::exit(1); }

    std::string raw;
    for (int n = 1; std::getline(in, raw); ++n) {
        std::string line = trim(raw.substr(0, raw.find("//")));
        if (line.empty()) continue;
        std::smatch m;

        if (line[0] == '}') {                                   // leaving a scope
            auto popped = table.exitScope();
            std::cout << "\n--- leaving scope (line " << n << "); it held: ---\n"
                      << SymbolTable::format(popped) << '\n';
            line = trim(line.substr(1));
            if (line.empty() || line.back() == ';') continue;   // plain '}' or '} while(..);'
        }                                                       // else: '} else {' falls through

        if (std::regex_match(line, m, FUNC)) {
            Symbol f; f.name = m[2]; f.type = *parseType(m[1]); f.kind = SymKind::Function; f.line = n;
            std::vector<std::pair<std::string, Type>> params;
            std::stringstream ps(m[3]); std::string p;
            while (std::getline(ps, p, ',')) {
                std::stringstream w(trim(p)); std::string t, pn;
                if (w >> t >> pn) params.emplace_back(pn, *parseType(t));
            }
            f.params = params;
            table.add(f);
            table.enterScope(f.name);
            for (auto& [pn, pt] : params) {
                Symbol ps_; ps_.name = pn; ps_.type = pt; ps_.kind = SymKind::Parameter; ps_.line = n;
                table.add(ps_);
            }
        } else if (std::regex_match(line, m, DECL)) {
            Symbol s; s.name = m[2]; s.type = *parseType(m[1]); s.line = n; s.value = literal(m[3]);
            table.add(s);
        } else if (std::regex_match(line, m, ARRAY)) {
            Symbol s; s.name = m[2]; s.type = Type::Array; s.line = n;
            s.elementType = parseType(m[1]); s.size = std::stoi(m[3]);
            table.add(s);
        } else if (std::regex_match(line, m, STACK)) {
            Symbol s; s.name = m[2]; s.type = Type::Stack; s.line = n; s.elementType = parseType(m[1]);
            table.add(s);
        } else if (line.back() == '{') {
            table.enterScope("block");                          // if / else / for / do bodies
        }                                                       // return, assignments ... ignored in Week 1
    }
}

// run an operation; print result or the error it raised
static void attempt(const std::string& label, const std::function<std::string()>& fn) {
    try {
        std::string result = fn();                              // run first: may throw
        std::cout << "  OK    " << label << " -> " << result << '\n';
    } catch (const DuplicateSymbolError& e) { std::cout << "  ERROR " << label << " -> DuplicateSymbolError: " << e.what() << '\n';
    } catch (const UndefinedSymbolError& e) { std::cout << "  ERROR " << label << " -> UndefinedSymbolError: " << e.what() << '\n';
    } catch (const InvalidSymbolError&   e) { std::cout << "  ERROR " << label << " -> InvalidSymbolError: "   << e.what() << '\n';
    } catch (const SymbolTableError&     e) { std::cout << "  ERROR " << label << " -> SymbolTableError: "     << e.what() << '\n'; }
}

int main(int argc, char** argv) {
    SymbolTable t;
    std::cout << "=== 1. BUILDING THE TABLE FROM sample.zara ===\n";
    loadProgram(argc > 1 ? argv[1] : "sample.zara", t);

    std::cout << "\n=== 2. FINAL GLOBAL SCOPE ===\n" << SymbolTable::format(t.symbolsInScope()) << '\n';

    std::cout << "\n=== 3. SEARCH ===\n";
    for (const char* nm : {"count", "scores", "square", "n", "ghost"}) {
        const Symbol* s = t.search(nm);
        std::cout << "  search('" << nm << "') -> " << (s ? s->typeLabel() : "NOT FOUND") << '\n';
    }

    std::cout << "\n=== 4. RETRIEVE (get) ===\n";
    { Symbol& s = t.get("average");
      std::cout << "  average: " << s.typeLabel() << " | params: " << s.params.size() << '\n'; }
    attempt("get('ghost')", [&] { return t.get("ghost").name; });

    std::cout << "\n=== 5. UPDATE ===\n";
    attempt("update count value 99",                     [&] { return t.update("count", {Value::ofInt(99), {}, {}}).value.repr(); });
    attempt("update price value 2 (int fits float)",     [&] { return t.update("price", {Value::ofInt(2), {}, {}}).value.repr(); });
    attempt("update scores value [1,2,3]",               [&] { return t.update("scores", {Value::ofList({Value::ofInt(1), Value::ofInt(2), Value::ofInt(3)}), {}, {}}).value.repr(); });
    attempt("update name value 5 (type mismatch)",       [&] { return t.update("name", {Value::ofInt(5), {}, {}}).value.repr(); });
    attempt("update scores value of 9 items (too big)",  [&] {
        std::vector<Value> nine; for (int k = 0; k < 9; ++k) nine.push_back(Value::ofInt(k));
        return t.update("scores", {Value::ofList(nine), {}, {}}).value.repr(); });
    attempt("update ghost",                              [&] { return t.update("ghost", {Value::ofInt(1), {}, {}}).value.repr(); });
    std::cout << "  (changing a declared type is impossible: Changes has no 'type' field)\n";

    std::cout << "\n=== 6. DUPLICATES & SHADOWING ===\n";
    attempt("add 'count' again in global", [&] { Symbol s; s.name = "count"; s.type = Type::Int; s.line = 50; return t.add(s).name; });
    t.enterScope("demo_func");
    attempt("add 'count' (float) in inner scope = shadowing", [&] { Symbol s; s.name = "count"; s.type = Type::Float; s.line = 51; return toString(t.add(s).type); });
    std::cout << "  inside inner scope, search('count') -> " << toString(t.search("count")->type) << " (inner one wins)\n";
    t.exitScope();
    std::cout << "  after exit,        search('count') -> " << toString(t.search("count")->type) << " (global again)\n";

    std::cout << "\n=== 7. SCOPE LIFETIME ===\n"
              << "  'result' (local to square) visible globally? " << (t.contains("result") ? "True" : "False") << '\n';
    return 0;
}
