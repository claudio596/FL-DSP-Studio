#pragma once
#include "imgui.h"
#include <cmath>
#include <cstdio>

// Disegna una manopola rotante stile FL Studio con arco colorato, tacca rotante e valore sotto
inline bool FLKnob(const char* label, float* p_value, float v_min, float v_max, const char* fmt = "%.2f", float radius = 24.0f, ImU32 arc_col = IM_COL32(255, 160, 30, 255)) {
    ImGuiIO& io = ImGui::GetIO();
    ImGuiStyle& style = ImGui::GetStyle();

    float line_height = ImGui::GetTextLineHeight();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 center = ImVec2(pos.x + radius + 6.0f, pos.y + radius + line_height + 4.0f);

    // Titolo sopra la manopola
    ImVec2 title_sz = ImGui::CalcTextSize(label);
    ImGui::GetWindowDrawList()->AddText(ImVec2(center.x - title_sz.x * 0.5f, pos.y), ImGui::GetColorU32(ImGuiCol_Text), label);

    // Area interattiva invisibile
    ImGui::SetCursorScreenPos(ImVec2(center.x - radius, center.y - radius));
    ImGui::InvisibleButton(label, ImVec2(radius * 2.0f, radius * 2.0f));

    bool value_changed = false;
    bool is_active = ImGui::IsItemActive();
    bool is_hovered = ImGui::IsItemHovered();

    // Trascinamento verticale col mouse (su = aumenta, giù = diminuisce)
    if (is_active && io.MouseDelta.y != 0.0f) {
        float step = (v_max - v_min) / 160.0f;
        *p_value -= io.MouseDelta.y * step;
        if (*p_value < v_min) *p_value = v_min;
        if (*p_value > v_max) *p_value = v_max;
        value_changed = true;
    }

    // Doppio clic sulla manopola = reset al valore centrale/predefinito
    if (is_hovered && ImGui::IsMouseDoubleClicked(0)) {
        *p_value = (v_min < 0.0f && v_max > 0.0f) ? 0.0f : (v_min + v_max) * 0.5f;
        value_changed = true;
    }

    float t = (*p_value - v_min) / (v_max - v_min);
    const float ANGLE_MIN = 3.14159265f * 0.75f;
    const float ANGLE_MAX = 3.14159265f * 2.25f;
    float angle = ANGLE_MIN + (ANGLE_MAX - ANGLE_MIN) * t;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // Corpo circolare scuro + bordo
    draw_list->AddCircleFilled(center, radius, IM_COL32(34, 37, 43, 255), 32);
    draw_list->AddCircle(center, radius, is_hovered || is_active ? arc_col : IM_COL32(75, 80, 90, 255), 32, 1.8f);

    // Arco di livello colorato attorno alla manopola
    draw_list->PathArcTo(center, radius - 3.0f, ANGLE_MIN, angle, 24);
    draw_list->PathStroke(arc_col, false, 3.0f);

    // Tacca indicatrice rotante
    float cos_a = std::cos(angle);
    float sin_a = std::sin(angle);
    draw_list->AddLine(
        ImVec2(center.x + cos_a * (radius * 0.3f), center.y + sin_a * (radius * 0.3f)),
        ImVec2(center.x + cos_a * (radius - 4.0f), center.y + sin_a * (radius - 4.0f)),
        IM_COL32(255, 255, 255, 255), 2.2f
    );

    // Testo valore sotto la manopola
    char val_buf[32];
    std::snprintf(val_buf, sizeof(val_buf), fmt, *p_value);
    ImVec2 val_sz = ImGui::CalcTextSize(val_buf);
    draw_list->AddText(ImVec2(center.x - val_sz.x * 0.5f, center.y + radius + 3.0f), arc_col, val_buf);

    // Riposiziona il cursore ImGui sotto l'etichetta del valore
    ImGui::SetCursorScreenPos(ImVec2(pos.x, center.y + radius + line_height + style.ItemSpacing.y));
    ImGui::Dummy(ImVec2(radius * 2.0f + 12.0f, 0.0f));

    return value_changed;
}
