#pragma once

#include <string>
#include <vector>
#include <regex>
#include <thread>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <windows.h>

#include "../memory/memory.h"
#include "../globals.h"
#include "offsets.h"

namespace roblox {
    inline std::thread datamodel_update;

    class instance {
    public:
        uintptr_t address = 0;
        std::string name;
        std::string class_name;
        std::vector<instance> children;
        instance* parent = nullptr;
        bool valid_instance = false;

        bool initialize(uintptr_t addr)
        {
            if (!addr || !mem.initialized)
                return false;

            address = addr;
            class_name = get_class_name();
            name = get_name();

            if (!class_name.empty()) {
                valid_instance = true;
                return true;
            }

            return false;
        }

        bool is_valid() const
        {
            return !get_class_name().empty() && valid_instance;
        }

        // BASIC INSTANCE
        std::string get_name() const
        {
            if (!address)
                return "";

            uintptr_t name_ptr = mem.read<uintptr_t>(address + offsets::instance::name_o);
            if (!name_ptr)
                return "";

            return mem.read_rstr(name_ptr);
        }

        void set_name(const std::string str) const
        {
            if (!is_valid())
                return;

            uintptr_t name_ptr = mem.read<uintptr_t>(address + offsets::instance::name_o);
            if (!name_ptr)
                return;

            mem.write_rstr(name_ptr, str);
        }

        std::string get_class_name() const
        {
            if (!address)
                return "";

            uintptr_t class_name_ptr = mem.read<uintptr_t>(address + offsets::instance::class_name_o);
            if (!class_name_ptr)
                return "";

            uintptr_t class_name_str_ptr = mem.read<uintptr_t>(class_name_ptr + offsets::instance::class_name_str_o);
            if (!class_name_str_ptr)
                return "";

            return mem.read_rstr(class_name_str_ptr);
        }

        std::vector<instance> get_children() const
        {
            std::vector<instance> buffer;
            if (!address)
                return buffer;

            uintptr_t children_struct_ptr = mem.read<uintptr_t>(address + offsets::instance::children_o);
            if (!children_struct_ptr)
                return buffer;

            uintptr_t children_start = mem.read<uintptr_t>(children_struct_ptr);
            uintptr_t children_end = mem.read<uintptr_t>(children_struct_ptr + offsets::instance::children_end_o);

            while (children_start && children_start != children_end) {
                uintptr_t child_address = mem.read<uintptr_t>(children_start);
                if (!child_address)
                    break;

                instance child;
                if (child.initialize(child_address))
                    buffer.push_back(std::move(child));

                children_start += offsets::instance::child_next_o;
            }

            return buffer;
        }

        std::vector<uintptr_t> get_children_address() const
        {
            std::vector<uintptr_t> buffer;
            if (!address)
                return buffer;

            uintptr_t children_struct_ptr = mem.read<uintptr_t>(address + offsets::instance::children_o);
            if (!children_struct_ptr)
                return buffer;

            uintptr_t children_start = mem.read<uintptr_t>(children_struct_ptr);
            uintptr_t children_end = mem.read<uintptr_t>(children_struct_ptr + offsets::instance::children_end_o);

            while (children_start && children_start != children_end) {
                uintptr_t child_address = mem.read<uintptr_t>(children_start);
                if (!child_address)
                    break;

                buffer.push_back(children_start);

                children_start += offsets::instance::child_next_o;
            }

            return buffer;
        }

        instance find_first_child(const std::string& target_name) const
        {
            instance found;
            const auto children_local = get_children();
            for (const auto& child : children_local) {
                if (child.name == target_name)
                    return child;
            }
            return found;
        }

        uintptr_t find_first_child_address(const std::string& target_name) const
        {
            const auto children_local = get_children_address();
            for (const auto& child : children_local) {
                uintptr_t child_ptr = mem.read<uintptr_t>(child);
                instance child_i;
                child_i.initialize(child_ptr);
                if (child_i.name == target_name)
                    return child;
            }
            return 0;
        }

        void set_parent(const instance& instance) const // set this instance to another instance
        {
            if (!address)
                return;
            mem.write<uintptr_t>(address + offsets::instance::parent_o, instance.address); 
        }

        void set_parent(uintptr_t parent_address) const // overload for doing it in memory
        {
            if (!address)
                return;
            mem.write<uintptr_t>(address + offsets::instance::parent_o, parent_address);
        }

        instance get_parent() const // get our parent
        {
            instance p;
            if (!address)
                return p;
            uintptr_t parent_ptr = mem.read<uintptr_t>(address + offsets::instance::parent_o);
            p.initialize(parent_ptr);
            return p;
        }

        void remove() const {
            if (!address)
                return;
            set_parent(0x0);
        }

        /* meant to remove the child address from  the parent, you would have to rewrite the memory structure for that, its possible i believe.
        void remove() {
            if (!address)
                return;
            instance parent = get_parent();
            if (!parent.address)
                return;
            uintptr_t child_addr = parent.find_first_child_address(name);
            if (!child_addr)
                return;
            set_parent(0x0);
            mem.write<uintptr_t>(child_addr, 0x0);
        }
        */
        

        // PART
        structs::vector3 get_position() const
        {
            if (class_name != "Part" || !address)
                return {};

            uintptr_t prim_ptr = mem.read<uintptr_t>(address + offsets::instance::part::position_primitive_o);
            if (!prim_ptr)
                return {};

            return mem.read<structs::vector3>(prim_ptr + offsets::instance::part::position_o);
        }

        void set_position(const structs::vector3& value) const
        {
            if (class_name != "Part" || !address)
                return;

            uintptr_t prim_ptr = mem.read<uintptr_t>(address + offsets::instance::part::position_primitive_o);
            if (!prim_ptr)
                return;

            mem.write<structs::vector3>(prim_ptr + offsets::instance::part::position_o, value);
        }

        structs::vector3 get_velocity() const
        {
            if (!is_valid())
                return {};

            uintptr_t prim_ptr = mem.read<uintptr_t>(address + offsets::instance::part::velocity_primitive_o);
            if (!prim_ptr)
                return {};

            return mem.read<structs::vector3>(prim_ptr + offsets::instance::part::velocity_o);
        }

        void set_velocity(const structs::vector3& value) const
        {
            if (!is_valid())
                return;

            uintptr_t prim_ptr = mem.read<uintptr_t>(address + offsets::instance::part::velocity_primitive_o);
            if (!prim_ptr)
                return;

            mem.write<structs::vector3>(prim_ptr + offsets::instance::part::velocity_o, value);
        }

        // HUMANOID
        float get_walkspeed() const
        {
            if (class_name != "Humanoid" || !is_valid())
                return 0.0f;

            return mem.read<float>(address + offsets::instance::humanoid::walkspeed_o);
        }

        void set_walkspeed(float value) const
        {
            if (class_name != "Humanoid" || !is_valid())
                return;

            mem.write<float>(address + offsets::instance::humanoid::walkspeed_o, value); // set our real walkspeed
            mem.write<float>(address + offsets::instance::humanoid::walkspeedac_o, value); // set the walkspeed that hyperion checks against
        }

        // PLAYER
        instance get_local_player() const
        {
            if (!is_valid() || class_name != "Players")
                return {};

            uintptr_t found_lp = mem.read<uintptr_t>(address + offsets::instance::players::localplayer_o);
            if (!found_lp)
                return {};

            instance lp_instance;
            lp_instance.initialize(found_lp);
            return lp_instance;
        }

        instance get_character() const
        {
            if (!is_valid() || class_name != "Player")
                return {};

            uintptr_t found_char = mem.read<uintptr_t>(address + offsets::instance::players::character_o);
            if (!found_char)
                return {};

            instance char_instance;
            char_instance.initialize(found_char);
            return char_instance;
        }
    };

    class visual_engine {
    public:
        uintptr_t address = 0;
        structs::vector3 get_camera_pos();
        structs::view_matrix get_view_matrix();
    };

    class player {
    public:
        instance player;
        instance character;
        instance head;
        structs::vector3 pos{};
        bool visible = false;
        float health = 0.0f;
        bool is_alive = false;

        void update();
        bool get_character();
    };

    class local_player {
    public:
        instance local_player;
        instance local_character;
        structs::vector3 pos{};
        structs::vector3 camera_pos{};
        float health = 0.0f;
        bool is_alive = false;

        void update();
        bool get_character();
    };

    inline instance datamodel;
    inline std::vector<player> players;
    inline visual_engine visualengine;
    inline local_player localplayer;
    inline uintptr_t task_scheduler;

    inline uintptr_t get_renderjob(uintptr_t taskstart)
    {
        if (!taskstart)
            return 0;

        uintptr_t offset = 0;
        while (true) {
            uintptr_t task_ptr = mem.read<uintptr_t>(taskstart + offset);
            if (!task_ptr)
                return 0;

            std::string task_name = mem.read_str(task_ptr + 0x18);
            if (task_name == offsets::datamodel::renderjob_name)
                return task_ptr;

            offset += offsets::datamodel::tasknext_o;
        }
    }

    inline instance renderjob_to_datamodel(uintptr_t renderjob)
    {
        instance buffer;
        if (!renderjob)
            return buffer;

        uintptr_t fake_dm = mem.read<uintptr_t>(renderjob + offsets::datamodel::render_to_fake_o);
        uintptr_t real_dm = mem.read<uintptr_t>(fake_dm + offsets::datamodel::fake_to_datamodel_o);
        buffer.initialize(real_dm);
        return buffer;
    }

    inline uintptr_t get_renderview(uintptr_t renderjob)
    {
        uintptr_t view = mem.read<uintptr_t>(renderjob + offsets::datamodel::render_to_renderview_o);
        if (!view)
            return 0;
        return view;
    }

    inline visual_engine get_visualengine(uintptr_t renderview)
    {
        visual_engine v_engine;
        v_engine.address = mem.read<uintptr_t>(renderview + offsets::datamodel::renderview_to_visualengine_o);
        return v_engine;
    }

    inline bool get_datamodel(bool debug = false)
    {
        if (!mem.initialized)
            return false;

        uintptr_t taskscheduler = mem.process_info.base + offsets::datamodel::taskscheduler_s;
        if (!taskscheduler)
            return false;
        task_scheduler = taskscheduler;
        if (debug)
            std::println("Task scheduler address: {:#X}", task_scheduler);

        uintptr_t taskstart = mem.read<uintptr_t>(taskscheduler + offsets::datamodel::taskstart_o);
        if (!taskstart)
            return false;

        uintptr_t renderjob = get_renderjob(taskstart);
        if (!renderjob)
            return false;

        uintptr_t renderview = get_renderview(renderjob);
        if (!renderview)
            return false;

        if (debug)
            std::println("Renderview address: {:#X}", renderview);

        visualengine = get_visualengine(renderview);

        if (!visualengine.address)
            return false;

        if (debug)
            std::println("Visual Engine address: {:#X}", visualengine.address);

        instance found_datamodel = renderjob_to_datamodel(renderjob);
        if (!found_datamodel.address
            || found_datamodel.class_name != "DataModel"
            || !mem.read<uintptr_t>(found_datamodel.address + offsets::datamodel::service_o)
            || found_datamodel.get_name() != "Ugc")
        {
            return false;
        }

        datamodel = found_datamodel;
        uintptr_t place_id = mem.read<uintptr_t>(datamodel.address + offsets::datamodel::placeid_o);
        std::println("Connected to place: {}", place_id);
        return true;
    }

    inline void update_datamodel()
    {
        while (globals::running) {
            if (!globals::update_datamodel) {
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                continue;
            }

            if (!datamodel.address
                || datamodel.get_class_name() != "DataModel"
                || !mem.read<uintptr_t>(datamodel.address + offsets::datamodel::service_o)
                || datamodel.get_name() != "Ugc")
            {
                globals::roblox_configured = false;
                visualengine = {};
                localplayer = {};
                datamodel = {};
                if (get_datamodel()) {
                    globals::roblox_configured = true;
                    //std::println("Found datamodel: {:#X}", datamodel.address);
                    std::this_thread::sleep_for(std::chrono::milliseconds(200));
                    continue;
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
    }

    inline void start_datamodel_thread()
    {
        datamodel_update = std::thread(update_datamodel);
        datamodel_update.detach();
    }

    inline bool verify_version(HANDLE process_handle)
    {
        std::string version;
        char buffer[MAX_PATH];
        DWORD size = MAX_PATH;

        if (!QueryFullProcessImageNameA(process_handle, 0, buffer, &size)) {
            std::println("Failed to get process path");
            return false;
        }

        version = std::string(buffer, size);

        std::regex version_regex(R"(version-[a-f0-9]+)", std::regex_constants::icase);
        std::smatch match;
        if (!std::regex_search(version, match, version_regex)) {
            std::println("Failed to regex path");
            return false;
        }

        version = match.str();
        std::println("Current version is: {}", version);

        if (version != offsets::required_version) {
            std::println("Version mismatch, wanted version is: {}", offsets::required_version);
            return false;
        }

        return true;
    }

} // namespace roblox