/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include "cCom.h"
#include <algorithm>

cCom::cCom()
{
	std::cout << "[*] cCom default constructor called\n";
	device_name_ = L"magic";

	last_error.err_msg = std::wstring(L"OK");
	last_error.err_code = 0;
}

cCom::cCom(std::wstring addr)
{
	std::cout << "[*] cCom constructor called\n";
	device_name_ = addr;

	last_error.err_msg = std::wstring(L"OK");
	last_error.err_code = 0;
}

err_struct cCom::init()
{
	std::cout << "[*] cVisa init() called\n";

	if (device_name_.compare(L"magic") == 0)
	{
		// TODO: autosearch first available addr
		device_name_ = L"COM1";
	}

	close();
	hCom = CreateFileW(device_name_.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
		OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hCom == INVALID_HANDLE_VALUE)
		return last_error = {L"[!] Cannot open serial port.", -1};

	dcbSerialParams.DCBlength = sizeof(DCB);
	if (!GetCommState(hCom, &dcbSerialParams))
	{
		close();
		return last_error = {L"[!] GetCommState failed.", -1};
	}

	// Usefull link:
	//http://www.tetraedre.com/advanced/serial/msdn_serial.htm

	dcbSerialParams.BaudRate = CBR_9600;

	// Enable XON and XOFF

	dcbSerialParams.fOutX = TRUE;
	dcbSerialParams.fInX = TRUE;

	dcbSerialParams.StopBits = 0;
	dcbSerialParams.Parity = 0;
	dcbSerialParams.ByteSize = 8;
	dcbSerialParams.EofChar = '\n';

	if (SetCommState(hCom, &dcbSerialParams) == 0)
	{
		close();
		last_error.err_msg = std::wstring(L"SetCommState() error.\n");
		last_error.err_code = -1;
		std::wcout << last_error.err_msg;
		return last_error;
	}

	// instance an object of COMMTIMEOUTS.
	COMMTIMEOUTS comTimeOut;
	// Specify time-out between charactor for receiving.
	comTimeOut.ReadIntervalTimeout = 3;
	// Specify value that is multiplied 
	// by the requested number of bytes to be read. 
	comTimeOut.ReadTotalTimeoutMultiplier = 3;
	// Specify value is added to the product of the 
	// ReadTotalTimeoutMultiplier member
	comTimeOut.ReadTotalTimeoutConstant = 2;
	// Specify value that is multiplied 
	// by the requested number of bytes to be sent. 
	comTimeOut.WriteTotalTimeoutMultiplier = 3;
	// Specify value is added to the product of the 
	// WriteTotalTimeoutMultiplier member
	comTimeOut.WriteTotalTimeoutConstant = 2;
	// set the time-out parameter into device control.
	if (!SetCommTimeouts(hCom, &comTimeOut))
	{
		close();
		return last_error = {L"[!] SetCommTimeouts failed.", -1};
	}

	last_error.err_msg = std::wstring(L"OK");
	last_error.err_code = 0;
	return last_error;
}

err_struct cCom::write(std::wstring scpi)
{
	std::string bytes;
	bytes.reserve(scpi.size());
	for (const wchar_t ch : scpi)
	{
		if (ch > 0x7f)
			return last_error = {L"[!] Serial commands must be ASCII.", -1};
		bytes.push_back(static_cast<char>(ch));
	}

	size_t offset = 0;
	while (offset < bytes.size())
	{
		DWORD written = 0;
		const DWORD count = static_cast<DWORD>((std::min)(bytes.size() - offset, size_t{MAXDWORD}));
		if (!WriteFile(hCom, bytes.data() + offset, count, &written, nullptr) || written == 0)
			return last_error = {L"[!] Serial WriteFile failed.", -1};
		offset += written;
	}
	return last_error = {L"OK", 0};
}

err_struct cCom::read(std::wstring& scpi)
{
	unsigned char buffer[256];
	scpi.clear();

	while (true)
	{
		DWORD bytesRead = 0;
		if (!ReadFile(hCom, buffer, sizeof(buffer), &bytesRead, nullptr))
		{
			scpi.clear();
			last_error.err_msg = L"[!] Serial ReadFile() failed.\n";
			last_error.err_code = -1;
			std::wcout << last_error.err_msg;
			return last_error;
		}

		if (bytesRead == 0)
			break;

		// SCPI text is ASCII. Widen only the bytes returned by this read.
		scpi.append(buffer, buffer + bytesRead);
	}

	last_error.err_msg = std::wstring(L"OK");
	last_error.err_code = 0;
	return last_error;
}

err_struct cCom::close()
{
	if (hCom != INVALID_HANDLE_VALUE)
	{
		CloseHandle(hCom);
		hCom = INVALID_HANDLE_VALUE;
	}
	return last_error = {L"OK", 0};
}

cCom::~cCom()
{
	if (hCom != INVALID_HANDLE_VALUE)
		CloseHandle(hCom);
}
