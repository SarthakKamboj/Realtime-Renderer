#include "shader_editor.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "imgui.h"

/* ------------------------------------------------------------------ */
/* Graph data                                                          */
/* ------------------------------------------------------------------ */

namespace {

enum class PinType { Float, Color };
enum class NodeType { Number, FinalShader };

struct Pin {
    int id;
    const char* name;
    PinType type;
    ImVec2 screen_pos;   /* socket centre, recomputed every frame */
};

struct Node {
    int id;
    NodeType type;
    ImVec2 pos;          /* top-left corner in canvas space */
    float height;        /* measured last frame */
    std::vector<Pin> inputs;
    std::vector<Pin> outputs;

    /* Per-type properties. */
    float number;
    float color[3];
};

/* Always output pin -> input pin. An input pin has at most one link. */
struct Link {
    int from_pin;
    int to_pin;
};

struct ShaderGraph {
    std::vector<Node> nodes;   /* back of the vector is drawn on top */
    std::vector<Link> links;
    int next_id = 1;
};

ShaderGraph graph;
bool graph_initialized = false;

/* View / interaction state. */
ImVec2 scrolling(0.0f, 0.0f);
int selected_node = -1;
int dragging_link_from = -1;   /* pin id a new link is being dragged from, -1 if none */
int context_menu_node = -1;
ImVec2 add_node_canvas_pos;

const float  NODE_WIDTH = 170.0f;
const float  NODE_ROUNDING = 5.0f;
const float  PIN_RADIUS = 5.0f;
const ImVec2 NODE_PADDING(8.0f, 6.0f);
const float  GRID_STEP = 32.0f;

const char* node_title(NodeType type) {
    switch (type) {
        case NodeType::Number:      return "Number";
        case NodeType::FinalShader: return "Final Shader";
    }
    return "?";
}

ImU32 node_header_color(NodeType type) {
    switch (type) {
        case NodeType::Number:      return IM_COL32(83, 64, 115, 255);
        case NodeType::FinalShader: return IM_COL32(120, 40, 40, 255);
    }
    return IM_COL32(80, 80, 80, 255);
}

ImU32 pin_color(PinType type) {
    switch (type) {
        case PinType::Float: return IM_COL32(161, 161, 161, 255);
        case PinType::Color: return IM_COL32(199, 199, 41, 255);
    }
    return IM_COL32_WHITE;
}

Node* find_node(int node_id) {
    for (Node& node : graph.nodes)
        if (node.id == node_id) return &node;
    return nullptr;
}

/* Finds a pin anywhere in the graph. */
Pin* find_pin(int pin_id, Node** owner = nullptr, bool* is_input = nullptr) {
    for (Node& node : graph.nodes) {
        for (Pin& pin : node.inputs) {
            if (pin.id != pin_id) continue;
            if (owner) *owner = &node;
            if (is_input) *is_input = true;
            return &pin;
        }
        for (Pin& pin : node.outputs) {
            if (pin.id != pin_id) continue;
            if (owner) *owner = &node;
            if (is_input) *is_input = false;
            return &pin;
        }
    }
    return nullptr;
}

const Link* find_input_link(int input_pin_id) {
    for (const Link& link : graph.links)
        if (link.to_pin == input_pin_id) return &link;
    return nullptr;
}

void remove_input_link(int input_pin_id) {
    graph.links.erase(std::remove_if(graph.links.begin(), graph.links.end(),
                                     [&](const Link& l) { return l.to_pin == input_pin_id; }),
                      graph.links.end());
}

bool graph_has_node(NodeType type) {
    for (const Node& node : graph.nodes)
        if (node.type == type) return true;
    return false;
}

Node& add_node(NodeType type, ImVec2 canvas_pos) {
    Node node = {};
    node.id = graph.next_id++;
    node.type = type;
    node.pos = canvas_pos;
    node.color[0] = node.color[1] = node.color[2] = 0.8f;

    switch (type) {
        case NodeType::Number:
            node.outputs.push_back({ graph.next_id++, "Value", PinType::Float, ImVec2() });
            break;
        case NodeType::FinalShader:
            node.inputs.push_back({ graph.next_id++, "Color", PinType::Color, ImVec2() });
            break;
    }

    graph.nodes.push_back(node);
    return graph.nodes.back();
}

void delete_node(int node_id) {
    Node* node = find_node(node_id);
    if (!node) return;

    auto touches_node = [&](const Link& link) {
        for (const Pin& pin : node->inputs)  if (link.to_pin == pin.id)   return true;
        for (const Pin& pin : node->outputs) if (link.from_pin == pin.id) return true;
        return false;
    };
    graph.links.erase(std::remove_if(graph.links.begin(), graph.links.end(), touches_node), graph.links.end());
    graph.nodes.erase(std::remove_if(graph.nodes.begin(), graph.nodes.end(),
                                     [&](const Node& n) { return n.id == node_id; }),
                      graph.nodes.end());
    if (selected_node == node_id) selected_node = -1;
}

/* Connects two pins if one is an output and the other an input on a different node.
 * Any output can feed any input (a number into a colour becomes a grey). */
void try_connect(int pin_a, int pin_b) {
    Node* node_a = nullptr;
    Node* node_b = nullptr;
    bool a_is_input = false, b_is_input = false;
    if (!find_pin(pin_a, &node_a, &a_is_input) || !find_pin(pin_b, &node_b, &b_is_input)) return;
    if (a_is_input == b_is_input || node_a == node_b) return;

    int output_pin = a_is_input ? pin_b : pin_a;
    int input_pin = a_is_input ? pin_a : pin_b;
    remove_input_link(input_pin);
    graph.links.push_back({ output_pin, input_pin });
}

void bring_to_front(int node_id) {
    auto it = std::find_if(graph.nodes.begin(), graph.nodes.end(), [&](const Node& n) { return n.id == node_id; });
    if (it == graph.nodes.end() || it + 1 == graph.nodes.end()) return;
    Node node = *it;
    graph.nodes.erase(it);
    graph.nodes.push_back(node);
}

/* ------------------------------------------------------------------ */
/* Drawing                                                             */
/* ------------------------------------------------------------------ */

void draw_link_curve(ImDrawList* draw_list, ImVec2 from_output, ImVec2 to_input, ImU32 color) {
    float handle = std::max(50.0f, std::fabs(to_input.x - from_output.x) * 0.5f);
    draw_list->AddBezierCubic(from_output, ImVec2(from_output.x + handle, from_output.y),
                              ImVec2(to_input.x - handle, to_input.y), to_input, color, 2.5f);
}

/* Lays out the node's rows and records where each pin sits. The cursor starts
 * at the node's top-left + padding. */
void draw_node_contents(Node& node, ImVec2 node_min) {
    const float inner_width = NODE_WIDTH - 2.0f * NODE_PADDING.x;
    const float row_height = ImGui::GetFrameHeight();

    ImGui::TextUnformatted(node_title(node.type));
    ImGui::Dummy(ImVec2(inner_width, NODE_PADDING.y));

    /* Outputs first (right-aligned, socket on the right edge), like Blender. */
    for (Pin& pin : node.outputs) {
        float row_y = ImGui::GetCursorScreenPos().y;
        float text_width = ImGui::CalcTextSize(pin.name).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + inner_width - text_width);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(pin.name);
        pin.screen_pos = ImVec2(node_min.x + NODE_WIDTH, row_y + row_height * 0.5f);
    }

    /* Properties. */
    if (node.type == NodeType::Number) {
        ImGui::SetNextItemWidth(inner_width);
        ImGui::DragFloat("##value", &node.number, 0.01f, 0.0f, 0.0f, "%.3f");
    }

    /* Inputs (socket on the left edge). An unlinked input shows its own value. */
    for (Pin& pin : node.inputs) {
        float row_y = ImGui::GetCursorScreenPos().y;
        bool linked = find_input_link(pin.id) != nullptr;

        if (!linked && pin.type == PinType::Color) {
            ImGui::ColorEdit3("##color", node.color, ImGuiColorEditFlags_NoInputs);
            ImGui::SameLine();
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(pin.name);
        pin.screen_pos = ImVec2(node_min.x, row_y + row_height * 0.5f);
    }
}

/* Socket button + circle. Pressing a socket starts dragging a link; pressing a
 * linked input picks its link back up (so it can be moved or dropped to delete). */
void draw_pin(ImDrawList* draw_list, Pin& pin, bool is_input) {
    const ImVec2 hit_size(PIN_RADIUS * 3.0f, PIN_RADIUS * 3.0f);
    ImGui::SetCursorScreenPos(ImVec2(pin.screen_pos.x - hit_size.x * 0.5f, pin.screen_pos.y - hit_size.y * 0.5f));
    ImGui::PushID(pin.id);
    ImGui::InvisibleButton("##pin", hit_size);
    ImGui::PopID();

    if (ImGui::IsItemActivated()) {
        const Link* existing = is_input ? find_input_link(pin.id) : nullptr;
        if (existing) {
            dragging_link_from = existing->from_pin;
            remove_input_link(pin.id);
        } else {
            dragging_link_from = pin.id;
        }
    }

    /* While a link is being dragged the source socket owns the mouse, so other
     * sockets can't use IsItemHovered(); test the distance instead. */
    ImVec2 mouse = ImGui::GetIO().MousePos;
    float dx = mouse.x - pin.screen_pos.x, dy = mouse.y - pin.screen_pos.y;
    bool near_mouse = dx * dx + dy * dy <= (PIN_RADIUS * 2.0f) * (PIN_RADIUS * 2.0f);

    float radius = near_mouse ? PIN_RADIUS * 1.3f : PIN_RADIUS;
    draw_list->AddCircleFilled(pin.screen_pos, radius, pin_color(pin.type));
    draw_list->AddCircle(pin.screen_pos, radius, near_mouse ? IM_COL32_WHITE : IM_COL32(20, 20, 20, 255), 0, 1.5f);
}

/* Returns the id of the pin under the mouse, or -1. */
int pin_under_mouse() {
    ImVec2 mouse = ImGui::GetIO().MousePos;
    const float r2 = (PIN_RADIUS * 2.0f) * (PIN_RADIUS * 2.0f);
    for (const Node& node : graph.nodes) {
        for (const std::vector<Pin>* pins : { &node.inputs, &node.outputs }) {
            for (const Pin& pin : *pins) {
                float dx = mouse.x - pin.screen_pos.x, dy = mouse.y - pin.screen_pos.y;
                if (dx * dx + dy * dy <= r2) return pin.id;
            }
        }
    }
    return -1;
}

void draw_grid(ImDrawList* draw_list, ImVec2 origin, ImVec2 size) {
    draw_list->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), IM_COL32(40, 40, 43, 255));
    const ImU32 line_color = IM_COL32(60, 60, 64, 255);
    for (float x = std::fmod(scrolling.x, GRID_STEP); x < size.x; x += GRID_STEP)
        draw_list->AddLine(ImVec2(origin.x + x, origin.y), ImVec2(origin.x + x, origin.y + size.y), line_color);
    for (float y = std::fmod(scrolling.y, GRID_STEP); y < size.y; y += GRID_STEP)
        draw_list->AddLine(ImVec2(origin.x, origin.y + y), ImVec2(origin.x + size.x, origin.y + y), line_color);
}

void draw_canvas() {
    ImGuiIO& io = ImGui::GetIO();

    ImGui::BeginChild("canvas", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollWithMouse);

    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 canvas_size = ImGui::GetContentRegionAvail();
    const ImVec2 offset(origin.x + scrolling.x, origin.y + scrolling.y);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    draw_grid(draw_list, origin, canvas_size);

    /* Channel 0: grid + links. Each node gets two channels (background, contents)
     * in z order, so overlapping nodes stack correctly. */
    const int node_count = (int)graph.nodes.size();
    draw_list->ChannelsSplit(1 + 2 * node_count);

    int clicked_node = -1;
    bool open_node_menu = false;

    /* Submit the top-most node first: when items overlap, ImGui gives the mouse
     * to the first one submitted. */
    for (int i = node_count - 1; i >= 0; --i) {
        Node& node = graph.nodes[i];
        ImGui::PushID(node.id);

        const ImVec2 node_min(offset.x + node.pos.x, offset.y + node.pos.y);

        /* Contents first, so their widgets win the mouse over the node body. */
        draw_list->ChannelsSetCurrent(2 + 2 * i);
        ImGui::SetCursorScreenPos(ImVec2(node_min.x + NODE_PADDING.x, node_min.y + NODE_PADDING.y));
        ImGui::BeginGroup();
        draw_node_contents(node, node_min);
        ImGui::EndGroup();
        node.height = ImGui::GetItemRectSize().y + 2.0f * NODE_PADDING.y;
        const ImVec2 node_max(node_min.x + NODE_WIDTH, node_min.y + node.height);

        for (Pin& pin : node.outputs) draw_pin(draw_list, pin, false);
        for (Pin& pin : node.inputs)  draw_pin(draw_list, pin, true);

        /* Body: select, drag, right-click menu. */
        ImGui::SetCursorScreenPos(node_min);
        ImGui::InvisibleButton("##node", ImVec2(NODE_WIDTH, node.height),
                               ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
        if (ImGui::IsItemActivated()) clicked_node = node.id;
        if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            node.pos.x += io.MouseDelta.x;
            node.pos.y += io.MouseDelta.y;
        }
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
            context_menu_node = node.id;
            open_node_menu = true;
        }

        /* Background. */
        draw_list->ChannelsSetCurrent(1 + 2 * i);
        const float header_height = ImGui::GetTextLineHeight() + NODE_PADDING.y * 2.0f;
        draw_list->AddRectFilled(node_min, node_max, IM_COL32(48, 48, 52, 240), NODE_ROUNDING);
        draw_list->AddRectFilled(node_min, ImVec2(node_max.x, node_min.y + header_height),
                                 node_header_color(node.type), NODE_ROUNDING, ImDrawFlags_RoundCornersTop);
        bool selected = node.id == selected_node;
        draw_list->AddRect(node_min, node_max, selected ? IM_COL32(255, 160, 40, 255) : IM_COL32(20, 20, 20, 255),
                           NODE_ROUNDING, 0, selected ? 2.0f : 1.0f);

        ImGui::PopID();
    }

    /* Links, using this frame's socket positions. */
    draw_list->ChannelsSetCurrent(0);
    for (const Link& link : graph.links) {
        Pin* from = find_pin(link.from_pin);
        Pin* to = find_pin(link.to_pin);
        if (from && to) draw_link_curve(draw_list, from->screen_pos, to->screen_pos, pin_color(from->type));
    }
    draw_list->ChannelsMerge();

    /* Link being dragged, drawn above everything. */
    if (dragging_link_from != -1) {
        bool from_input = false;
        Pin* from = find_pin(dragging_link_from, nullptr, &from_input);
        if (from) {
            ImVec2 mouse = io.MousePos;
            if (from_input) draw_link_curve(draw_list, mouse, from->screen_pos, pin_color(from->type));
            else            draw_link_curve(draw_list, from->screen_pos, mouse, pin_color(from->type));
        }
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            int target = pin_under_mouse();
            if (target != -1) try_connect(dragging_link_from, target);
            dragging_link_from = -1;
        }
    }

    /* Empty canvas (submitted last, so nodes take the mouse first). */
    ImGui::SetCursorScreenPos(origin);
    ImGui::InvisibleButton("##canvas", canvas_size,
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight |
                           ImGuiButtonFlags_MouseButtonMiddle);
    const bool canvas_hovered = ImGui::IsItemHovered();
    if (ImGui::IsItemActivated() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) selected_node = -1;
    if (ImGui::IsItemActive() &&
        (ImGui::IsMouseDown(ImGuiMouseButton_Left) || ImGui::IsMouseDown(ImGuiMouseButton_Middle))) {
        scrolling.x += io.MouseDelta.x;
        scrolling.y += io.MouseDelta.y;
    }

    /* Two-finger trackpad scroll / mouse wheel pans too. */
    if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)
        && dragging_link_from == -1) {
        scrolling.x += io.MouseWheelH * 20.0f;
        scrolling.y += io.MouseWheel * 20.0f;
    }

    if (clicked_node != -1) {
        selected_node = clicked_node;
        bring_to_front(clicked_node);
    }

    /* Add-node menu: right-click empty space, or Shift+A like Blender. */
    bool shift_a = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !io.WantTextInput &&
                   io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_A, false);
    if ((canvas_hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) || shift_a) {
        add_node_canvas_pos = ImVec2(io.MousePos.x - offset.x, io.MousePos.y - offset.y);
        ImGui::OpenPopup("add_node_menu");
    }
    if (ImGui::BeginPopup("add_node_menu")) {
        ImGui::TextDisabled("Add Node");
        ImGui::Separator();
        if (ImGui::MenuItem("Number")) {
            selected_node = add_node(NodeType::Number, add_node_canvas_pos).id;
        }
        /* Only one output per graph. */
        if (ImGui::MenuItem("Final Shader", nullptr, false, !graph_has_node(NodeType::FinalShader))) {
            selected_node = add_node(NodeType::FinalShader, add_node_canvas_pos).id;
        }
        ImGui::EndPopup();
    }

    if (open_node_menu) ImGui::OpenPopup("node_menu");
    if (ImGui::BeginPopup("node_menu")) {
        if (ImGui::MenuItem("Delete")) delete_node(context_menu_node);
        ImGui::EndPopup();
    }

    /* Delete / Backspace removes the selected node. */
    if (selected_node != -1 && !io.WantTextInput &&
        ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
        (ImGui::IsKeyPressed(ImGuiKey_Delete, false) || ImGui::IsKeyPressed(ImGuiKey_Backspace, false))) {
        delete_node(selected_node);
    }

    ImGui::EndChild();
}

} // namespace

void sk_shader_editor_draw(bool* open) {
    if (!graph_initialized) {
        add_node(NodeType::FinalShader, ImVec2(320.0f, 60.0f));
        graph_initialized = true;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowSize(ImVec2(viewport->WorkSize.x * 0.7f, viewport->WorkSize.y * 0.45f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f,
                                   viewport->WorkPos.y + viewport->WorkSize.y - 10.0f),
                            ImGuiCond_FirstUseEver, ImVec2(0.5f, 1.0f));

    if (!ImGui::Begin("Shader Editor", open, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        ImGui::End();
        return;
    }

    ImGui::TextDisabled("Right-click / Shift+A: add node   Drag sockets: connect   "
                        "Drag empty space / scroll: pan   Delete: remove node");
    draw_canvas();

    ImGui::End();
}
