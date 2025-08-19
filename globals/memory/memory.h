#pragma once

#include "structs.h"
#include <TlHelp32.h>
#include <print>
#include <vector>
#include <cstddef>
#include <winternl.h>

namespace memory { // pretty much based off meticks dma memory wrapper, love how it works.
	class mem {
	public:
		bool initialized = false;
		memory_structs::process_information process_info = {};
		~mem() {
			if (process_info.process_handle) {
				CloseHandle(process_info.process_handle);
			}
		}

		bool initialize(const char* process_name) { // initialize memory
			process_info.pid = get_pid(process_name);
			if (!process_info.pid) {
				std::println("[MEMORY] Failed to get pid from process name: ", process_name);
				return false;
			}

			process_info.process_handle = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, process_info.pid);
			if (process_info.process_handle == INVALID_HANDLE_VALUE || process_info.process_handle == nullptr) {
				std::println("[MEMORY] Failed to open process handle to: ", process_name);
				return false;
			}

			std::vector<uintptr_t> base_information = get_base(process_info.pid, process_name);
			process_info.base = base_information[0];
			process_info.base_size = base_information[1];
			if (process_info.base == 0 || process_info.base_size == 0) {
				std::println("[MEMORY] Failed to get base information for: ", process_name);
				return false;
			}

			std::println("[MEMORY] Successfully initalized memory");
			this->initialized = true;
			return true;
		}

		template<typename T>
		T read(uintptr_t address) { // read template
			T buffer{};
			SIZE_T bytes_read = 0;
			NTSTATUS status = NtReadVirtualMemory(
				process_info.process_handle,
				(void*)address,
				&buffer,
				sizeof(T),
				&bytes_read
			);
			if (!NT_SUCCESS(status) || bytes_read != sizeof(T)) {
				//std::println("[MEMORY] Failed to read memory at address: {:#X}", address);
				return T{};
			}
			return buffer;
		}

		template<typename T>
		void write(uintptr_t address, T buffer) { // write template regular
			SIZE_T bytes_written = 0;
			NTSTATUS status = NtWriteVirtualMemory(
				process_info.process_handle,
				(void*)address,
				&buffer,
				sizeof(T),
				&bytes_written
			);
			if (!NT_SUCCESS(status) || bytes_written != sizeof(T)) {
				//std::println("[MEMORY] Failed to write memory at address: ", (void*)address);
			}
		}

		template<typename T>
		void write(uintptr_t address, T buffer, size_t buffer_size) { // write template with buffer size
			SIZE_T bytes_written = 0;
			NTSTATUS status = NtWriteVirtualMemory(
				process_info.process_handle,
				(void*)address,
				&buffer,
				buffer_size,
				&bytes_written
			);
			if (!NT_SUCCESS(status) || bytes_written != buffer_size) {
				//std::println("[MEMORY] Failed to write memory at address: ", (void*)address);
			}
		}

		std::string read_str(uintptr_t address, size_t max_len = 256) { // read string
			if (!process_info.process_handle) return {};

			std::string result;
			result.resize(max_len);

			SIZE_T bytes_read = 0;
			NTSTATUS status = NtReadVirtualMemory(
				process_info.process_handle,
				(void*)address,
				result.data(),
				max_len,
				&bytes_read
			);
			if (status != 0 || bytes_read == 0) return {};

			size_t len = result.find('\0');
			if (len != std::string::npos)
				result.resize(len);
			else
				result.resize(bytes_read);

			return result;
		}

		void write_str(uintptr_t address, std::string& str) { // write string
			if (!process_info.process_handle) return;

			SIZE_T bytes_read = 0;
			NTSTATUS status = NtWriteVirtualMemory(
				process_info.process_handle,
				(void*)address,
				str.data(),
				str.size(),
				&bytes_read
			);
		}

		std::wstring read_wstr(uintptr_t address, size_t max_len = 256) { // read wide string
			if (!process_info.process_handle) return {};

			std::wstring result;
			result.resize(max_len);

			SIZE_T bytes_read = 0;
			NTSTATUS status = NtReadVirtualMemory(
				process_info.process_handle,
				(void*)address,
				result.data(),
				max_len * sizeof(wchar_t),
				&bytes_read
			);
			if (status != 0 || bytes_read == 0) return {};

			size_t wchar_count = bytes_read / sizeof(wchar_t);
			size_t len = result.find(L'\0');
			if (len != std::wstring::npos)
				result.resize(len);
			else
				result.resize(wchar_count);

			return result;
		}

		std::string read_rstr(uintptr_t address, size_t max_len = 256) { // same shit as writing roblox string
			if (!process_info.process_handle) return {};

			int str_length = read<int>(address + 0x18);
			if (str_length >= 16) {
				uintptr_t str_ptr = read<uintptr_t>(address);
				return read_str(str_ptr, max_len);
			}
			else {
				return read_str(address, max_len);
			}
		}

		void write_rstr(uintptr_t address, std::string str) { // write a roblox specific string
			if (!process_info.process_handle) return;

			/*
			Read string length
			*/
			int str_length = read<int>(address + 0x18);
			std::string blank;
			blank.resize(str_length); // create blank string to write over

			if (str_length >= 16) { // if greater than 16 then the actual name is stored within a pointer at the address
				uintptr_t str_ptr = read<uintptr_t>(address);
				if (!str_ptr)
					return;
				write_str(str_ptr, blank); // overwrite old string
				write_str(str_ptr, str); // write new string
				return;
			}
			else { // otherwise just write string
				write_str(address, blank); // overwrite old string
				write_str(address, str); // write new string
				return;
			}
		}
	private:
		int get_pid(const char* process_name) { // get our pid
			int len = MultiByteToWideChar(CP_ACP, 0, process_name, -1, nullptr, 0);
			if (len == 0) return 0;
			wchar_t* w_process_name = new wchar_t[len];
			MultiByteToWideChar(CP_ACP, 0, process_name, -1, w_process_name, len);

			HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
			if (snapshot == INVALID_HANDLE_VALUE) {
				std::println("[MEMORY] Failed to open tool32snapshot");
				return 0;
			}

			PROCESSENTRY32W process_entry;
			process_entry.dwSize = sizeof(PROCESSENTRY32W);

			if (!Process32FirstW(snapshot, &process_entry)) {
				delete[] w_process_name; 
				CloseHandle(snapshot);
				return 0;
			}

			while (Process32NextW(snapshot, &process_entry)) {
				if (_wcsicmp(process_entry.szExeFile, w_process_name) == 0) {
					CloseHandle(snapshot);
					delete[] w_process_name;
					return process_entry.th32ProcessID;
				}
			}

			delete[] w_process_name; // free memory from converted wstr
			CloseHandle(snapshot);
			return 0;
		}


		std::vector<uintptr_t> get_base(int pid, const char* module_name) { // get our base
			std::vector<uintptr_t> base_info = { 0, 0 };

			int len = MultiByteToWideChar(CP_ACP, 0, module_name, -1, nullptr, 0);
			if (len == 0)
				return base_info;
			wchar_t* w_module_name = new wchar_t[len];
			MultiByteToWideChar(CP_ACP, 0, module_name, -1, w_module_name, len);

			HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
			if (snapshot == INVALID_HANDLE_VALUE) {
				delete[] w_module_name;
				return base_info;
			}

			MODULEENTRY32W module_entry;
			module_entry.dwSize = sizeof(MODULEENTRY32W);

			if (Module32FirstW(snapshot, &module_entry)) {
				do {
					if (_wcsicmp(module_entry.szModule, w_module_name) == 0) {
						base_info[0] = (uintptr_t)module_entry.modBaseAddr;
						base_info[1] = (uintptr_t)module_entry.modBaseSize;
						break;
					}
				} while (Module32NextW(snapshot, &module_entry));
			}

			delete[] w_module_name;
			CloseHandle(snapshot);
			return base_info;
		}
	};
}