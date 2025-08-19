#pragma once

//#define PlayerRebase(x) ((uintptr_t)GetModuleHandleA("RobloxPlayerBeta.exe") + x)
//#define ByfronRebase(x) ((uintptr_t)GetModuleHandleA("RobloxPlayerBeta.dll") + x)

namespace offsets {
	const std::string required_version = "version-fe20d41d8fec4770"; // hard coded version string
	namespace datamodel {
		const uintptr_t taskscheduler_s = 0x6F42318; // base + taskscheduler_s = taskscheduler
		const uintptr_t taskstart_o = 0x1E8; // read<uintptr_t>(taskscheduler + taskstart_o) = start of task list
		const uintptr_t taskname_o = 0x150; // read_str(task + taskstring_o) = name of task
		const uintptr_t tasknext_o = 0x10; // iterate by 0x10 to find each task till nil
		const uintptr_t service_o = 0xD0; // Used for updating your datamodel, if u dont see a pointer at that offset the datamodel is not real

		const uintptr_t render_to_renderview_o = 0x218; // read<uintptr_t>(renderjob + render_to_renderview)
		const uintptr_t renderview_to_visualengine_o = 0x10; // read<uintptr_t>(renderview + renderview_to_visualengine_o);
		const uintptr_t render_to_fake_o = 0x208; // read<uintptr_t>(renderjob + render_to_fake)
		const uintptr_t fake_to_datamodel_o = 0x1C0; // read<uintptr_t>(fake_datamodel + fake_to_datamodel_o) = real datamodel
		const uintptr_t placeid_o = 0x1A0; // Datamodel + This = placeid

		const std::string renderjob_name = "RenderJob"; // alternative @0x150 "RenderJob(EarlyRendering;Ugc)"
	}

	namespace instance {
		/*
		uintptr_t name_ptr = read<uintptr_t>(instance_addr + name_o);
		std::string name = read_rstr(name_ptr);
		*/
		const uintptr_t name_o = 0x88;
		/*
		uintptr_t class_name_ptr = read<uintptr_t>(instance_addr + class_name_o);
		std::string class_name = read_rstr(class_name_ptr);
		*/
		const uintptr_t class_name_o = 0x18;
		const uintptr_t class_name_str_o = 0x8;
		const uintptr_t parent_o = 0x58; // read<uintptr_t>(instance_addr + parent_o) = address of parent instance, if nil no parent.
		/*
		uintptr_t children = read<uintptr_t>(instance_addr + children_o);
		uintptr_t children_start = read<uintptr_t>(children);
		uintptr_t children_end = read<uintptr_t>(children + children_end_o);
		Iterate by 10 until children_start == children_end
		*/
		const uintptr_t children_o = 0x68;
		const uintptr_t children_end_o = 0x8;
		const uintptr_t child_next_o = 0x10;

		namespace part {
			const uintptr_t position_primitive_o = 0x178;
			const uintptr_t position_o = 0x14C;
			const uintptr_t velocity_primitive_o = 0x178;
			const uintptr_t velocity_o = 0x158;
		}

		namespace humanoid {
			const uintptr_t walkspeed_o = 0x1DC; // read<float>(humanoid_instance + walkspeed_o) 
			const uintptr_t walkspeedac_o = 0x3B8; // read<float>(humanoid_instance + walkspeedac_o) 
		}

		namespace players {
			const uintptr_t localplayer_o = 0x128;
			const uintptr_t character_o = 0x328;
			const uintptr_t displayname_o = 0x118;
		}
	}
}