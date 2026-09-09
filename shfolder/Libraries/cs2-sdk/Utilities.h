#pragma once
#include "pch.h"

	template <typename T>
	T* GetInterface(const char* name, const char* library)
	{
		HINSTANCE handle = GetModuleHandle(library);

		using CreateInterfaceFn = T * (*)(const char*, int*);

		// vstdlib for cvar - correct
		CreateInterfaceFn CreateInterface = (CreateInterfaceFn)GetProcAddress(
			handle, "CreateInterface");

		return CreateInterface(name, nullptr);
	}
