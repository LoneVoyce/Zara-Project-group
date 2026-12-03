# Zara-Compiler-2026-Group[X]

**Course:** CCS 3207 Compiler Construction
**Programme:** BSc Computer Science, Year 3
**Project:** Design and Implementation of the Zara Programming Language Compiler
**Academic Year:** 2026

## About the Project

Zara is a new programming language designed for this course project. This
repository contains our group's compiler for Zara, built phase by phase over
11 weeks. The compiler takes Zara source code and translates it, step by step,
into low-level target instructions, reporting lexical, syntax and semantic
errors along the way.

## The Zara Language

| Feature | Supported |
|---|---|
| Data types | Integer, Float, String, Array, Stack |
| Operators | `=` (assignment), `*`, `/`, `-`, `>`, `==` |
| Control structures | `if-else`, `do-while`, `for` |
| Subprograms | Functions and methods |
| Object-oriented features | Classes, objects, inheritance |

### Example

```
int count = 10;
float price = 9.5;
string name = "Zara";
array<int> scores[5];
stack<float> history;

func int square(int n) {
    int result = n * n;
    return result;
}
```

## Compiler Architecture

The compiler is organised as a pipeline. Each phase feeds the next, and the
symbol table and error handler are shared by all of them.

```
Source code (.zara)
      |
      v
 Lexical Analysis ------> tokens
      |
      v
 Syntax Analysis -------> parse tree
 (top-down + bottom-up)
      |
      v
 Semantic Analysis -----> type-checked tree
      |
      v
 Intermediate Code (TAC) -> three-address code
      |
      v
 Code Optimization -----> optimized TAC
      |
      v
 Machine Code Generation -> assembly / target instructions

 Shared: Symbol Table  |  Error Handling and Recovery
```

## Project Progress

| Week | Phase | Status |
|---|---|---|
| 1 | Symbol Table | Done |
| 2 | Lexical Analysis | Pending |
| 3 | Top-Down Parsing (Recursive Descent) | Pending |
| 4 | Bottom-Up Parsing (Shift-Reduce / LR) | Pending |
| 5 | Semantic Analysis | Pending |
| 6 | Syntax-Directed Translation | Pending |
| 7 | Intermediate Representation (TAC) | Pending |
| 8 | Code Optimization | Pending |
| 9 | Object-Oriented Code | Pending |
| 10 | Machine Code Generation | Pending |
| 11 | Error Handling and Recovery | Pending |

## Repository Structure

```
Zara-Compiler-2026-Group[X]/
├── README.md
├── week1_symbol_table/
│   ├── symbol_table.py        # Symbol table implementation
│   ├── demo.py                # Demonstration
│   ├── test_symbol_table.py   # Unit tests
│   └── sample.zara            # Sample Zara program
├── samples/                   # Zara programs (valid and with errors)
├── docs/                      # Technical report, contribution report
└── ...                        # Further phases added weekly
```

## Setup and Installation

**Requirements:** Python 3.10 or later (no external libraries needed).

```bash
git clone https://github.com/[ORG-OR-USER]/Zara-Compiler-2026-Group[X].git
cd Zara-Compiler-2026-Group[X]
```

## Running the Project

Week 1 (symbol table demo and tests):

```bash
cd week1_symbol_table
python3 demo.py
python3 -m unittest test_symbol_table -v
```

*This section will be updated as each phase is added.*

## Group Members and Responsibilities

**Group Leader:** [NAME]


## Collaboration Workflow

- Each member works on their own branch (e.g. `feature/lexer-[name]`).
- Changes are merged into `main` through pull requests reviewed by a teammate.
- Weekly progress is recorded through commits and pull requests.
- The lecturer and course tutor are collaborators on this repository.

## Deliverables

- Complete source code (this repository)
- YouTube video presentation (max 15 minutes): [LINK]
- Technical report: `docs/technical_report.pdf`
- Group contribution report: `docs/contribution_report.pdf`
- Sample programs: `samples/`

## License

Developed for academic purposes as part of CCS 3207 Compiler Construction.