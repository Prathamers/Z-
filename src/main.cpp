#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>

#include "lexer.hpp"
#include "parser.hpp"
#include "interpreter.hpp"

static std::string read_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + path);
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

static void print_banner() {
    std::cout << R"(
  ╔══════════════════════════════════════════╗
  ║     ____          __     __              ║
  ║    /__  / ____ __/ /_   / /_             ║
  ║      / / / __ \ __  /  / __/            ║
  ║     / /_/ /_/ / /_/ /  / /_             ║
  ║    /____/ .___/ .___/   \__/            ║
  ║        /_/   /_/                         ║
  ║                                          ║
  ║   Z++ Game Programming Language v0.1     ║
  ║   The Antigravity Engine                 ║
  ╚══════════════════════════════════════════╝
)" << std::endl;
}

static void print_usage() {
    std::cout << "Usage: zpp <source.zpp> [options]" << std::endl;
    std::cout << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --ticks <N>     Number of game loop ticks (default: 60)" << std::endl;
    std::cout << "  --dt <seconds>  Fixed timestep (default: 0.016666)" << std::endl;
    std::cout << "  --tokens        Print lexer output and exit" << std::endl;
    std::cout << "  --ast           Print AST summary and exit" << std::endl;
    std::cout << "  --help          Show this message" << std::endl;
}

static void print_ast_summary(const zpp::ProgramNode& program, int indent = 0) {
    std::string pad(indent * 2, ' ');
    for (const auto& node : program.declarations) {
        switch (node->kind) {
            case zpp::NodeKind::World: {
                auto w = std::static_pointer_cast<zpp::WorldNode>(node);
                std::cout << pad << "World: " << w->name << " (" << w->declarations.size() << " declarations)" << std::endl;
                zpp::ProgramNode sub;
                sub.declarations = w->declarations;
                print_ast_summary(sub, indent + 1);
                break;
            }
            case zpp::NodeKind::Entity: {
                auto e = std::static_pointer_cast<zpp::EntityNode>(node);
                std::cout << pad << "Entity: " << e->name
                          << " (" << e->components.size() << " components, "
                          << e->handlers.size() << " handlers)" << std::endl;
                break;
            }
            case zpp::NodeKind::Component: {
                auto c = std::static_pointer_cast<zpp::ComponentNode>(node);
                std::cout << pad << "Component: " << c->name
                          << " (" << c->fields.size() << " fields)" << std::endl;
                break;
            }
            case zpp::NodeKind::System: {
                auto s = std::static_pointer_cast<zpp::SystemNode>(node);
                std::cout << pad << "System: " << s->name;
                if (!s->query_components.empty()) {
                    std::cout << " [with: ";
                    for (size_t i = 0; i < s->query_components.size(); i++) {
                        if (i > 0) std::cout << ", ";
                        std::cout << s->query_components[i];
                    }
                    std::cout << "]";
                }
                std::cout << std::endl;
                break;
            }
            case zpp::NodeKind::Event: {
                auto ev = std::static_pointer_cast<zpp::EventNode>(node);
                std::cout << pad << "Event: " << ev->name
                          << " (" << ev->fields.size() << " fields)" << std::endl;
                break;
            }
            case zpp::NodeKind::PhysicsZone: {
                auto pz = std::static_pointer_cast<zpp::PhysicsZoneNode>(node);
                std::cout << pad << "PhysicsZone: " << pz->name << std::endl;
                break;
            }
            case zpp::NodeKind::Antigravity: {
                std::cout << pad << "Antigravity Block" << std::endl;
                break;
            }
            case zpp::NodeKind::Function: {
                auto f = std::static_pointer_cast<zpp::FunctionNode>(node);
                std::cout << pad << "Function: " << f->name
                          << " (" << f->params.size() << " params)" << std::endl;
                break;
            }
            case zpp::NodeKind::State: {
                auto st = std::static_pointer_cast<zpp::StateNode>(node);
                std::cout << pad << "State: " << st->name
                          << " (" << st->states.size() << " states)" << std::endl;
                break;
            }
            default:
                std::cout << pad << "Statement (kind=" << static_cast<int>(node->kind) << ")" << std::endl;
                break;
        }
    }
}

int main(int argc, char* argv[]) {
    print_banner();

    if (argc < 2) {
        print_usage();
        return 1;
    }

    std::string source_file;
    int max_ticks = 60;
    double fixed_dt = 1.0 / 60.0;
    bool print_tokens = false;
    bool print_ast = false;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--help") {
            print_usage();
            return 0;
        } else if (arg == "--tokens") {
            print_tokens = true;
        } else if (arg == "--ast") {
            print_ast = true;
        } else if (arg == "--ticks" && i + 1 < argc) {
            max_ticks = std::stoi(argv[++i]);
        } else if (arg == "--dt" && i + 1 < argc) {
            fixed_dt = std::stod(argv[++i]);
        } else {
            source_file = arg;
        }
    }

    if (source_file.empty()) {
        std::cerr << "Error: No source file specified." << std::endl;
        print_usage();
        return 1;
    }

    try {
        // ── Read Source ──
        std::cout << "[Z++] Loading: " << source_file << std::endl;
        std::string source = read_file(source_file);
        std::cout << "[Z++] Source: " << source.size() << " bytes" << std::endl;

        // ── Lexing ──
        auto lex_start = std::chrono::high_resolution_clock::now();
        zpp::Lexer lexer(source);
        auto tokens = lexer.tokenize();
        auto lex_end = std::chrono::high_resolution_clock::now();
        auto lex_ms = std::chrono::duration_cast<std::chrono::microseconds>(lex_end - lex_start).count();
        std::cout << "[Z++] Lexed: " << tokens.size() << " tokens in " << lex_ms << "µs" << std::endl;

        if (print_tokens) {
            std::cout << "\n── Token Stream ──" << std::endl;
            for (const auto& tok : tokens) {
                std::cout << "  " << tok.to_string() << std::endl;
            }
            return 0;
        }

        // ── Parsing ──
        auto parse_start = std::chrono::high_resolution_clock::now();
        zpp::Parser parser(tokens);
        zpp::ProgramNode program = parser.parse();
        auto parse_end = std::chrono::high_resolution_clock::now();
        auto parse_ms = std::chrono::duration_cast<std::chrono::microseconds>(parse_end - parse_start).count();
        std::cout << "[Z++] Parsed: " << program.declarations.size()
                  << " top-level declarations in " << parse_ms << "µs" << std::endl;

        if (print_ast) {
            std::cout << "\n── AST Summary ──" << std::endl;
            print_ast_summary(program);
            return 0;
        }

        // ── Interpretation ──
        std::cout << "\n── Executing Z++ Program ──" << std::endl;
        auto exec_start = std::chrono::high_resolution_clock::now();

        zpp::Interpreter interpreter;
        interpreter.execute(program);
        interpreter.run_game_loop(max_ticks, fixed_dt);

        auto exec_end = std::chrono::high_resolution_clock::now();
        auto exec_ms = std::chrono::duration_cast<std::chrono::milliseconds>(exec_end - exec_start).count();
        std::cout << "\n[Z++] Total execution time: " << exec_ms << "ms" << std::endl;

        // ── Runtime Stats ──
        std::cout << "\n── Runtime Stats ──" << std::endl;
        std::cout << "  Ticks completed: " << interpreter.current_tick() << std::endl;
        std::cout << "  Live entities:   " << interpreter.entity_count() << std::endl;
        std::cout << "  Arena allocated: " << interpreter.arena().total_allocated() << " bytes" << std::endl;
        std::cout << "  Arena blocks:    " << interpreter.arena().block_count() << std::endl;
        std::cout << "  Physics bodies:  " << interpreter.physics().body_count() << std::endl;
        std::cout << "  Event history:   " << interpreter.event_bus().history().size() << " events" << std::endl;

    } catch (const zpp::LexerError& e) {
        std::cerr << "\n[Z++ Lexer Error] Line " << e.line << ":" << e.column
                  << " — " << e.what() << std::endl;
        return 2;
    } catch (const zpp::ParseError& e) {
        std::cerr << "\n[Z++ Parse Error] Line " << e.line << ":" << e.column
                  << " — " << e.what() << std::endl;
        return 3;
    } catch (const std::exception& e) {
        std::cerr << "\n[Z++ Runtime Error] " << e.what() << std::endl;
        return 4;
    }

    return 0;
}
