/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include "cVisatcp.h"

cTcp::cTcp()
	:cVisa()
{
	std::wcout << L"[*] cSerial default constructor called\n";
	device_name_ = L"magic";
}

cTcp::cTcp(std::wstring addr)
	:cVisa()
{
	std::wcout << L"[*] cSerial constructor called\n";
	assert(addr.size() > 0);
	device_name_ = addr;
}

err_struct cTcp::init()
{
	std::wcout << L"[*] cSerial init() called\n";
	if (!ressource_manager)
		return {L"[!] VISA resource manager unavailable.", -1};

	std::string device_utf8 = ConvertWideToUtf8(device_name_);
	if (device_name_ == L"magic" && !FindFirstResource("TCPIP?*::INSTR", device_utf8))
		return {L"[!] No VISA TCPIP instrument found.", -1};

	device_ = 0;
	status = mviOpen(ressource_manager, (ViRsrc)device_utf8.c_str(), VI_NO_LOCK, 0, &device_);
	if (status != VI_SUCCESS)
	{
		return { std::wstring(L"[!] viOpen() failled."), -2 };
	}
	assert(device_ > 0);

	// For Serial and TCP/IP socket connections enable the read Termination Character, or read's will timeout
	ViChar fullAddress[VI_FIND_BUFLEN] = "";
	mviGetAttribute(device_, VI_ATTR_RSRC_NAME, fullAddress);
	if (strncmp("TCPIP", fullAddress, 5) != 0)
	{
		return { std::wstring(L"[!] viGetAttribute() failled. It is not a ASRL device"), -3 };
	}
	mviClear(device_);

	mviSetAttribute(device_, VI_ATTR_TERMCHAR_EN, VI_TRUE);
	mviSetAttribute(device_, VI_ATTR_TERMCHAR, 0x0A); // CR=0x0D LF=0x0A

	// Set timeout value to 500 ms
	status = mviSetAttribute(device_, VI_ATTR_TMO_VALUE, 100);
	last_error.err_msg = std::wstring(L"OK");
	last_error.err_code = 0;
	return last_error;
}

err_struct cTcp::close()
{
	std::wcout << L"[*] cSerial close() called\n";
	if (device_ != VI_NULL)
		mviClose(device_);
	if (ressource_manager != VI_NULL)
		mviClose(ressource_manager);
	device_ = ressource_manager = VI_NULL;
	last_error.err_msg = std::wstring(L"OK");
	last_error.err_code = 0;
	return last_error;
}
