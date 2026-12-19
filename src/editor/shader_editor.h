#ifndef SK_SHADER_EDITOR
#define SK_SHADER_EDITOR

/*
 * Node-based shader editor window (C++ only, called from editor.cpp).
 *
 * For now it only builds the graph: nodes and links are edited in the UI,
 * but nothing is compiled into a GPU shader yet.
 */
void sk_shader_editor_draw(bool* open);

#endif // SK_SHADER_EDITOR
