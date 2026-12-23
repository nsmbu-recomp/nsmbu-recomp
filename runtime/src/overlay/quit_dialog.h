#pragma once

#include "overlay/quit_prompt.h"
#include "imgui.h"

namespace overlay::quit {

enum class Answer { None, Quit, Cancel };
constexpr const char* kQuit = "Quit##quit_game";
constexpr const char* kCancel = "Cancel##quit_game";

inline Answer dialog(bool open, bool in_game, bool controller_back, Answer forced = Answer::None,
                     bool allow_answer = true) {
    if (open) ImGui::OpenPopup(quitprompt::kTitle);
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal(quitprompt::kTitle, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return Answer::None;
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 26);
    if (in_game) ImGui::TextWrapped("%s", quitprompt::kProgressLost);
    else ImGui::TextWrapped("The game closes.");
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    Answer answer = Answer::None;
    const ImVec2 size(ImGui::GetFontSize() * 7, 0);
    if (ImGui::Button(kCancel, size)) answer = Answer::Cancel;
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (ImGui::Button(kQuit, size)) answer = Answer::Quit;
    if (controller_back || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) answer = Answer::Cancel;
    if (answer == Answer::None) answer = forced;
    if (!allow_answer) answer = Answer::None;
    if (answer != Answer::None) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
    return answer;
}

}  // namespace overlay::quit