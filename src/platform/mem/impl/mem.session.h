#pragma once

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#ifndef NTSTATUS
typedef LONG NTSTATUS;
#endif

#pragma warning(push)
#pragma warning(disable : 4200)
#include "vmmdll.h"
#pragma warning(pop)

namespace mem::detail
{

	inline VMM_HANDLE vmm = nullptr;
	inline DWORD pid = 0;
	inline constexpr DWORD read_flags = VMMDLL_FLAG_NOCACHE;
	inline constexpr unsigned long long min_address = 0x10000;

}
