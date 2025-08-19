#pragma once

#include "memory/memory.h"
#include <thread>

namespace threads { 
	inline std::thread render_thread;
}

namespace globals {
	inline bool running = true;
	inline bool roblox_configured = false;
	inline bool esp = true;
	inline bool update_datamodel = true;
}

namespace structs { 
	struct view_matrix {
	};

	struct vector3 {
		float x;
		float y;
		float z;
	};

	struct vector2 {
		float x;
		float y;
	};
}

inline memory::mem mem; 