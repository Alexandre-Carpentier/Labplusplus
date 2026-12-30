/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include "cVisausb.h"

cVisausb::cVisausb()
	:cVisa()
{
	//std::wcout << L"[*] cVisausb default constructor called\n";
	device_name_ = L"magic";
}

cVisausb::cVisausb(std::wstring addr)
	:cVisa()
{
	//std::wcout << L"[*] cVisausb constructor called\n";
	assert(addr.size() > 0);
	device_name_ = addr;
}

err_struct cVisausb::init()
{
	//std::wcout << L"[*] cVisausb init() called\n";
	assert(device_name_.size() > 0);
	if (!ressource_manager)
		return {L"[!] VISA resource manager unavailable.", -1};

	std::string device_utf8 = ConvertWideToUtf8(device_name_);
	if (device_name_ == L"magic" && !FindFirstResource("USB?*::INSTR", device_utf8))
		return {L"[!] No VISA USB instrument found.", -1};

	device_ = 0;
	status = mviOpen(ressource_manager, (ViRsrc)device_utf8.c_str(), VI_NULL, 0, &device_);
	if (status != VI_SUCCESS)
	{
		if (status == -1073807343) 
		{
			std::cout << "Les informations concernant la position sont insuffisantes ou bien soit le périphérique soit la ressource n'est pas présent dans le système.\n";
		}
		return { std::wstring(L"[!] viOpen() failled."), -4 };
	}

	assert(device_ > 0);

	// Clear line
	status = mviClear(device_);

	// For Serial and TCP/IP socket connections enable the read Termination Character, or read's will timeout
	ViChar fullAddress[VI_FIND_BUFLEN] = "";
	mviGetAttribute(device_, VI_ATTR_RSRC_NAME, fullAddress);
	if (strncmp("USB", fullAddress, 3) != 0)
	{
		return { std::wstring(L"[!] viGetAttribute() failled. It is not a USB device"), -5 };
	}

	// Set timeout value to X s
	status = mviSetAttribute(device_, VI_ATTR_TMO_VALUE, 500);

	/*
#define VI_ATTR_4882_COMPLIANT                (0x3FFF019FUL)
#define VI_ATTR_USB_SERIAL_NUM                (0xBFFF01A0UL)
#define VI_ATTR_USB_INTFC_NUM                 (0x3FFF01A1UL)
#define VI_ATTR_USB_PROTOCOL                  (0x3FFF01A7UL)
#define VI_ATTR_USB_MAX_INTR_SIZE             (0x3FFF01AFUL)
	*/

	mviSetAttribute(device_, VI_ATTR_TERMCHAR, 0xA); // CR=0x0D LF=0x0A


	mviFlush(device_, 0xC0);
	mviSetBuf(device_, 0x30, 4096);

	last_error.err_msg = std::wstring(L"OK");
	last_error.err_code = 0;
	return last_error;
}

err_struct cVisausb::close()
{
	//std::wcout << L"[*] cVisausb close() called\n";
	if (device_ != VI_NULL)
		mviClose(device_);
	if (ressource_manager != VI_NULL)
		mviClose(ressource_manager);
	device_ = ressource_manager = VI_NULL;

	last_error.err_msg = std::wstring(L"OK");
	last_error.err_code = 0;
	return last_error;
}
