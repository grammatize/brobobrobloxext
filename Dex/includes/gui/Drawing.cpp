#include "Drawing.h"
#include <print>
#include "roblox/roblox.h"
#include "globals.h"

LPCSTR Drawing::lpWindowName = "retardmiger";
ImVec2 Drawing::vWindowSize = { 450, 670 };
ImGuiWindowFlags Drawing::WindowFlags = 0;
bool Drawing::bDraw = false;
bool draw_esp = true;
UI::WindowItem Drawing::lpSelectedWindow = { nullptr, "", "" };
static uintptr_t selected_instance_address = 0x0;
const float tree_height = 200.0f;
const float selection_height = 200.0f;

using namespace roblox;

bool Drawing::isActive()
{
	return bDraw == true;
}

void Drawing::set_window() { // Get our robloxplayerbeta window should probably add error checking
	std::vector<UI::WindowItem> WindowList;
	UI::GetAllWindow(&WindowList);

	for (const UI::WindowItem& item : WindowList)
	{
		if (item.CurrentProcessName == std::string("RobloxPlayerBeta.exe")) {
			lpSelectedWindow = item;
			UI::SetTargetWindow(lpSelectedWindow.CurrentWindow);
			break;
		}
	}
}

void draw_instance_tree(roblox::instance instance) { // Draw our instance tree
    std::vector<roblox::instance> instance_children = instance.get_children(); // Get our instance children
    bool is_leaf = instance_children.empty(); // Set leaf flag so there is no dropdown if its empty

    std::string node_label = instance.get_name() + "##" + std::to_string(instance.address); // Our node label, names with invisible addresses so they dont get mixed up

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;
    if (instance.address == selected_instance_address) // If the instance address is equal to the selected instance address then we draw as selected
        flags |= ImGuiTreeNodeFlags_Selected;
    if (is_leaf) // if this is true then set a flag so there is no dropdown
        flags |= ImGuiTreeNodeFlags_Leaf;

    bool open = ImGui::TreeNodeEx(node_label.c_str(), flags); // Create our tree node

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) { // If clicked set selected isntance address as instance.address
        selected_instance_address = instance.address;
    }

    if (open && !is_leaf) {// if tree is open and its not empty recursively draw everything
        for (roblox::instance& child : instance_children) {
            draw_instance_tree(child);
        }
        ImGui::TreePop(); // Pop tree after drawing
    }
    else if (is_leaf) {
        ImGui::TreePop(); // Just pop tree
    }
}

void Drawing::Draw()
{
    if (isActive())
    {
        // all of the theme shit is chatgpted, either that or it looks like complete shit
        ImGui::SetNextWindowSize(vWindowSize, ImGuiCond_Once);
        ImGui::SetNextWindowBgAlpha(0.80f);

        ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(40, 50, 30, 220));         
        ImGui::PushStyleColor(ImGuiCol_TitleBg, IM_COL32(100, 40, 70, 255));         
        ImGui::PushStyleColor(ImGuiCol_TitleBgActive, IM_COL32(180, 80, 120, 255));  
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(120, 50, 80, 255));          
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(220, 120, 180, 255)); 
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(180, 90, 140, 255));   
        ImGui::PushStyleColor(ImGuiCol_Header, IM_COL32(220, 120, 180, 255));        
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, IM_COL32(255, 160, 200, 255)); 
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, IM_COL32(255, 180, 220, 255));   

        ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(120, 50, 80, 255));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32(220, 120, 180, 255));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32(180, 90, 140, 255));

        ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, IM_COL32(50, 20, 30, 255));    
        ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, IM_COL32(180, 90, 140, 255));  
        ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, IM_COL32(220, 120, 180, 255)); 
        ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, IM_COL32(255, 160, 200, 255)); 

        ImGui::PushStyleColor(ImGuiCol_ResizeGrip, IM_COL32(180, 90, 140, 255));         
        ImGui::PushStyleColor(ImGuiCol_ResizeGripHovered, IM_COL32(220, 120, 180, 255)); 
        ImGui::PushStyleColor(ImGuiCol_ResizeGripActive, IM_COL32(255, 160, 200, 255));  

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10, 8));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 14.0f);

        ImGui::Begin(lpWindowName, &bDraw, WindowFlags);
        {
            ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.9f, 1.0f), "niha || FPS: %.1f", ImGui::GetIO().Framerate);
            ImGui::Separator();

            if (globals::esp && globals::roblox_configured) { // if esp is active and datamodel is found then we draw our dex
                ImGui::BeginChild("Explorer", ImVec2(0, tree_height), true);
                draw_instance_tree(datamodel); // draw our instance tree
                ImGui::EndChild();

                if (selected_instance_address) { // If we have an instance selected draw our info element
                    ImGui::BeginChild("Info", ImVec2(0, selection_height), true);
                    roblox::instance selected;
                    selected.initialize(selected_instance_address); // initialize our selected element as an instance
                    const char* class_name = selected.class_name.c_str(); // store class name

                    /*
                    Create 2 columns for name and change name
                    */
                    ImGui::Columns(2, "NameColumn");
                    ImGui::Text("Name: %s", selected.get_name().c_str());
                    ImGui::NextColumn();
                    char buffer[256] = "";
                    ImGui::InputText("", buffer, sizeof(buffer), 0);
                    if (ImGui::IsItemDeactivatedAfterEdit()) {
                        selected.set_name(buffer);
                    }
                    ImGui::Columns(1);

                    /*
                    Create 2 columns for classname and copy
                    */
                    ImGui::Columns(2, "ClassColumn");
                    ImGui::Text("Class: %s", class_name);
                    ImGui::NextColumn();
                    if (ImGui::Button("Copy")) {
                        ImGui::SetClipboardText(class_name);
                    }
                    ImGui::Columns(1);

                    /*
                    Create 2 columns for address and copy
                    */
                    ImGui::Columns(2, "AddressColumn");
                    ImGui::Text("Address: 0x%llX", (unsigned long long)selected.address);
                    ImGui::NextColumn();
                    if (ImGui::Button("Copy")) {
                        std::ostringstream oss;
                        oss << "0x" << std::uppercase << std::hex << (uintptr_t)selected.address;
                        ImGui::SetClipboardText(oss.str().c_str());
                    }
                    ImGui::Columns(1);

                    // If the class is a part we can read its specific attributes, need to add more like humanoid ect.
                    if (strcmp(class_name, "Part") == 0) {
                        structs::vector3 pos = selected.get_position();
                        ImGui::Text("Pos: X: %.2f Y: %.2f Z: %.2f", pos.x, pos.y, pos.z);
                    }
                    ImGui::Separator();

                    // Delete button, kinda fucky
                    if (ImGui::Button("Delete")) {
                        selected.remove();
                    }
                    ImGui::EndChild();
                }
            }
        }
        ImGui::End(); // End our frame

        ImGui::PopStyleVar(5); // Pop all style variants
        ImGui::PopStyleColor(19); // Pop all colors
    }


    if (GetAsyncKeyState(VK_INSERT) & 1) {
        bDraw = !bDraw;
        if (bDraw) {
            SetForegroundWindow(lpSelectedWindow.CurrentWindow);
        }
    }
        
}

