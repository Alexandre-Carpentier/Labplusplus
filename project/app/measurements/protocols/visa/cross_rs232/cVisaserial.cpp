/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include "cVisaserial.h"

cSerial::cSerial()
	:cVisa()
{
	//std::wcout << L"[*] cSerial default constructor called\n";
	device_name_ = L"magic";
}

cSerial::cSerial(std::wstring addr)
	:cVisa()
{
	//std::wcout << L"[*] cSerial constructor called\n";
	assert(addr.size() > 0);
	device_name_ = addr;
}

err_struct cSerial::init()
{
	if (!ressource_manager)
		return {L"[!] VISA resource manager unavailable.", -1};

	std::string visa_device = ConvertWideToUtf8(device_name_);
	if (device_name_ == L"magic")
	{
		if (!FindFirstResource("ASRL?*::INSTR", visa_device))
			return {L"[!] No VISA serial instrument found.", -1};
	}
	else if (!visa_device.starts_with("ASRL"))
	{
		if (visa_device.starts_with(R"(\\.\)"))
			visa_device.erase(0, 4);
		if (!visa_device.starts_with("COM"))
			return {L"[!] Invalid serial address.", -1};
		const auto number = visa_device.substr(3);
		if (number.empty() || number.find_first_not_of("0123456789") != std::string::npos
			|| number.find_first_not_of('0') == std::string::npos)
			return {L"[!] Invalid serial port number.", -1};
		visa_device = "ASRL" + number + "::INSTR";
	}

	device_ = 0;
	status = mviOpen(ressource_manager,  (ViRsrc)visa_device.c_str(), VI_NULL, 0, &device_);
	if (status != VI_SUCCESS)
	{
		return { std::wstring(L"[!] viOpen() failled."), -4 };
	}

	assert(device_ > 0);

	// Clear line
	status = mviClear(device_);

	// For Serial and TCP/IP socket connections enable the read Termination Character, or read's will timeout
	ViChar fullAddress[VI_FIND_BUFLEN] = "";
	mviGetAttribute(device_, VI_ATTR_RSRC_NAME, fullAddress);
	if (strncmp("ASRL", fullAddress, 4) != 0)
	{
		return { std::wstring(L"[!] viGetAttribute() failled. It is not a ASRL device"), -5 };
	}

	// Set timeout value to X s
	status = mviSetAttribute(device_, VI_ATTR_TMO_VALUE, 1000);

	/*
	#define VI_ATTR_ASRL_AVAIL_NUM                (0x3FFF00ACUL
	#define VI_ATTR_ASRL_CTS_STATE                (0x3FFF00AEUL)
	#define VI_ATTR_ASRL_DCD_STATE                (0x3FFF00AFUL)
	#define VI_ATTR_ASRL_DSR_STATE                (0x3FFF00B1UL)
	#define VI_ATTR_ASRL_DTR_STATE                (0x3FFF00B2UL)
	#define VI_ATTR_ASRL_REPLACE_CHAR             (0x3FFF00BEUL)
	#define VI_ATTR_ASRL_RI_STATE                 (0x3FFF00BFUL)
	#define VI_ATTR_ASRL_RTS_STATE                (0x3FFF00C0UL)
	#define VI_ATTR_ASRL_XON_CHAR                 (0x3FFF00C1UL)
	#define VI_ATTR_ASRL_XOFF_CHAR                (0x3FFF00C2UL)
	*/

	mviSetAttribute(device_, VI_ATTR_TERMCHAR_EN, VI_FALSE);

	mviSetAttribute(device_, VI_ATTR_SEND_END_EN, VI_TRUE);
	mviSetAttribute(device_, VI_ATTR_SUPPRESS_END_EN, VI_FALSE);

	mviSetAttribute(device_, VI_ATTR_ASRL_END_IN, VI_TRUE);
	mviSetAttribute(device_, VI_ATTR_ASRL_END_OUT, VI_TRUE);
	
	mviSetAttribute(device_, VI_ATTR_ASRL_BAUD, 9600);
	
	//viSetAttribute(device_, VI_ATTR_ASRL_FLOW_CNTRL, VI_ASRL_FLOW_NONE);
	//viSetAttribute(device_, VI_ATTR_ASRL_FLOW_CNTRL, VI_ASRL_FLOW_XON_XOFF);
	mviSetAttribute(device_, VI_ATTR_ASRL_FLOW_CNTRL, VI_ASRL_FLOW_RTS_CTS);

	mviSetAttribute(device_, VI_ATTR_ASRL_PARITY, VI_ASRL_PAR_NONE);
	mviSetAttribute(device_, VI_ATTR_ASRL_DATA_BITS, 8);
	mviSetAttribute(device_, VI_ATTR_ASRL_STOP_BITS, VI_ASRL_STOP_ONE);
	

	mviSetAttribute(device_, VI_ATTR_TERMCHAR, 0xD); // CR=0x0D LF=0x0A
	mviSetAttribute(device_, VI_ATTR_IO_PROT, VI_PROT_4882_STRS);

	mviFlush(device_, 0xC0);
	mviSetBuf(device_, 0x30, 4096);

	last_error.err_msg = std::wstring(L"OK");
	last_error.err_code = 0;
	return last_error;
}

err_struct cSerial::close()
{
	//std::wcout << L"[*] cSerial close() called\n";
	if (device_ != VI_NULL)
		mviClose(device_);
	if (ressource_manager != VI_NULL)
		mviClose(ressource_manager);
	device_ = ressource_manager = VI_NULL;
	last_error.err_msg = std::wstring(L"OK");
	last_error.err_code = 0;
	return last_error;
}
