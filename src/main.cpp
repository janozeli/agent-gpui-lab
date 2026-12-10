#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lab {

std::optional<uint32_t> parse_u32(std::string_view s) {
    uint32_t v = 0;
    auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec != std::errc{} || ptr != s.data() + s.size()) return std::nullopt;
    return v;
}

std::optional<float> parse_f32(std::string_view s) {
    float v = 0;
    auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec != std::errc{} || ptr != s.data() + s.size()) return std::nullopt;
    return v;
}

enum class Role : uint8_t {
    Window,
    Column,
    Row,
    Label,
    Button,
    Input,
    Checkbox,
};

constexpr std::string_view role_name(Role r) {
    switch (r) {
        case Role::Window:   return "window";
        case Role::Column:   return "column";
        case Role::Row:      return "row";
        case Role::Label:    return "label";
        case Role::Button:   return "button";
        case Role::Input:    return "input";
        case Role::Checkbox: return "checkbox";
    }
    return "unknown";
}

enum ActionMask : uint8_t {
    Action_None  = 0,
    Action_Click = 1 << 0,
    Action_Type  = 1 << 1,
};

enum NodeFlags : uint8_t {
    Flag_None      = 0,
    Flag_Focused   = 1 << 0,
    Flag_Checked   = 1 << 1,
    Flag_Overflow  = 1 << 2,
    Flag_Offscreen = 1 << 3,
};

struct Rect {
    float x = 0;
    float y = 0;
    float w = 0;
    float h = 0;
};

struct UiNode {
    uint32_t id = 0;
    uint32_t parent = 0;
    uint32_t first_child = 0;
    uint32_t next_sibling = 0;

    Role role = Role::Column;
    uint8_t actions = Action_None;
    uint8_t flags = Flag_None;

    std::string label{};
    std::string value{};

    float min_w = 0;
    float min_h = 0;
    float pad = 0;
    float gap = 0;
    Rect rect{};
};

struct UiTree {
    std::vector<UiNode> nodes; // index 0 is null sentinel

    void clear() {
        nodes.clear();
        nodes.push_back(UiNode{});
    }

    uint32_t add(uint32_t parent, UiNode node) {
        uint32_t id = static_cast<uint32_t>(nodes.size());
        node.id = id;
        node.parent = parent;
        nodes.push_back(std::move(node));

        if (parent != 0) {
            uint32_t cur = nodes[parent].first_child;
            if (cur == 0) {
                nodes[parent].first_child = id;
            } else {
                while (nodes[cur].next_sibling != 0) {
                    cur = nodes[cur].next_sibling;
                }
                nodes[cur].next_sibling = id;
            }
        }
        return id;
    }

    void layout_node(uint32_t id, Rect bounds, Rect viewport) {
        UiNode& n = nodes[id];
        n.rect = bounds;

        if (n.rect.x + n.rect.w > viewport.w || n.rect.y + n.rect.h > viewport.h ||
            n.rect.x < 0 || n.rect.y < 0) {
            n.flags |= Flag_Offscreen;
        }

        // Rough text-width diagnostic (8px monospace approximation)
        float text_w = static_cast<float>(std::max(n.label.size(), n.value.size())) * 8.0f + 16.0f;
        if ((n.role == Role::Button || n.role == Role::Input || n.role == Role::Label) &&
            text_w > n.rect.w) {
            n.flags |= Flag_Overflow;
        }

        if (n.first_child == 0) return;

        float inner_x = bounds.x + n.pad;
        float inner_y = bounds.y + n.pad;
        float inner_w = std::max(0.0f, bounds.w - 2.0f * n.pad);
        float inner_h = std::max(0.0f, bounds.h - 2.0f * n.pad);

        bool horizontal = (n.role == Role::Row);
        float cursor_x = inner_x;
        float cursor_y = inner_y;

        for (uint32_t c = n.first_child; c != 0; c = nodes[c].next_sibling) {
            UiNode& child = nodes[c];
            float cw = horizontal ? (child.min_w > 0 ? child.min_w : 140.0f) : inner_w;
            float ch = child.min_h > 0 ? child.min_h : (horizontal ? inner_h : 36.0f);

            layout_node(c, Rect{cursor_x, cursor_y, cw, ch}, viewport);

            if (horizontal) {
                cursor_x += cw + n.gap;
                if (cursor_x - n.gap > inner_x + inner_w) {
                    n.flags |= Flag_Overflow;
                }
            } else {
                cursor_y += ch + n.gap;
                if (cursor_y - n.gap > inner_y + inner_h) {
                    n.flags |= Flag_Overflow;
                }
            }
        }
    }

    void dump_node(uint32_t id, int depth) const {
        const UiNode& n = nodes[id];
        for (int i = 0; i < depth; ++i) std::printf("  ");

        std::printf("%s @e%u", role_name(n.role).data(), n.id);
        if (!n.label.empty()) std::printf(" \"%s\"", n.label.c_str());
        if (!n.value.empty()) std::printf(" value=\"%s\"", n.value.c_str());
        std::printf(" rect=[%.0f,%.0f,%.0fx%.0f]", n.rect.x, n.rect.y, n.rect.w, n.rect.h);

        if (n.flags & Flag_Focused)   std::printf(" [focused]");
        if (n.flags & Flag_Checked)   std::printf(" [checked]");
        if (n.flags & Flag_Overflow)  std::printf(" [WARN:overflow]");
        if (n.flags & Flag_Offscreen) std::printf(" [WARN:offscreen]");

        if (n.actions != Action_None) {
            std::printf(" actions=[");
            bool first = true;
            if (n.actions & Action_Click) { std::printf("click"); first = false; }
            if (n.actions & Action_Type)  { std::printf("%stype", first ? "" : ","); }
            std::printf("]");
        }
        std::printf("\n");

        for (uint32_t c = n.first_child; c != 0; c = nodes[c].next_sibling) {
            dump_node(c, depth + 1);
        }
    }
};

struct AppState {
    float viewport_w = 800.0f;
    float viewport_h = 480.0f;
    int counter = 0;
    bool dark_mode = true;
    std::string filter;
    uint32_t focused_id = 0;

    uint32_t id_input = 0;
    uint32_t id_inc = 0;
    uint32_t id_dark = 0;

    void build(UiTree& tree) {
        tree.clear();
        uint32_t root = tree.add(0, UiNode{
            .role = Role::Window,
            .label = "agent-gpui-lab",
            .pad = 16,
            .gap = 12,
        });

        tree.add(root, UiNode{
            .role = Role::Label,
            .label = "Counter: " + std::to_string(counter) +
                     " | Theme: " + (dark_mode ? "dark" : "light"),
            .min_h = 28,
        });

        uint32_t bar = tree.add(root, UiNode{
            .role = Role::Row,
            .min_h = 40,
            .gap = 10,
        });

        id_input = tree.add(bar, UiNode{
            .role = Role::Input,
            .actions = Action_Click | Action_Type,
            .label = "Filter",
            .value = filter,
            .min_w = 240,
            .min_h = 36,
        });

        id_inc = tree.add(bar, UiNode{
            .role = Role::Button,
            .actions = Action_Click,
            .label = "Increment",
            .min_w = 120,
            .min_h = 36,
        });

        id_dark = tree.add(bar, UiNode{
            .role = Role::Checkbox,
            .actions = Action_Click,
            .flags = dark_mode ? Flag_Checked : Flag_None,
            .label = "Dark Mode",
            .min_w = 140,
            .min_h = 36,
        });

        if (focused_id != 0 && focused_id < tree.nodes.size()) {
            tree.nodes[focused_id].flags |= Flag_Focused;
        }

        Rect vp{0, 0, viewport_w, viewport_h};
        tree.layout_node(root, vp, vp);
    }

    bool handle_command(UiTree& tree, std::string_view line) {
        if (line == "quit" || line == "exit") return false;

        if (line == "snapshot") {
            tree.dump_node(1, 0);
            return true;
        }

        if (line.starts_with("click @e")) {
            auto target = parse_u32(line.substr(8));
            if (!target) {
                std::printf("err: invalid ref\n");
                return true;
            }
            if (*target == id_inc) {
                ++counter;
                focused_id = *target;
            } else if (*target == id_dark) {
                dark_mode = !dark_mode;
                focused_id = *target;
            } else if (*target == id_input) {
                focused_id = *target;
            } else {
                std::printf("err: unknown clickable ref @e%u\n", *target);
                return true;
            }
            build(tree);
            std::printf("ok: clicked @e%u\n", *target);
            return true;
        }

        if (line.starts_with("type @e")) {
            size_t sp = line.find(' ', 7);
            if (sp == std::string_view::npos) {
                std::printf("err: usage: type @e<id> <text>\n");
                return true;
            }
            auto target = parse_u32(line.substr(7, sp - 7));
            if (!target || *target != id_input) {
                std::printf("err: invalid text input ref\n");
                return true;
            }
            filter = std::string(line.substr(sp + 1));
            focused_id = *target;
            build(tree);
            std::printf("ok: typed into @e%u\n", *target);
            return true;
        }

        if (line.starts_with("resize ")) {
            std::string_view rest = line.substr(7);
            size_t sp = rest.find(' ');
            if (sp == std::string_view::npos) {
                std::printf("err: usage: resize <w> <h>\n");
                return true;
            }
            auto w = parse_f32(rest.substr(0, sp));
            auto h = parse_f32(rest.substr(sp + 1));
            if (w && h && *w > 0 && *h > 0) {
                viewport_w = *w;
                viewport_h = *h;
                build(tree);
                std::printf("ok: resized %.0fx%.0f\n", *w, *h);
            } else {
                std::printf("err: usage: resize <w> <h>\n");
            }
            return true;
        }

        std::printf("err: unknown command '%.*s'\n", static_cast<int>(line.size()), line.data());
        return true;
    }
};

} // namespace lab

int main(int argc, char** argv) {
    lab::AppState app;
    lab::UiTree tree;
    app.build(tree);

    if (argc > 1 && std::string_view(argv[1]) == "--demo") {
        const char* script[] = {
            "snapshot",
            "click @e5",
            "type @e4 shader-sdf",
            "click @e6",
            "resize 360 200",
            "snapshot",
        };
        for (const char* cmd : script) {
            std::printf("> %s\n", cmd);
            app.handle_command(tree, cmd);
        }
        return 0;
    }

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        if (!app.handle_command(tree, line)) break;
    }
    return 0;
}
