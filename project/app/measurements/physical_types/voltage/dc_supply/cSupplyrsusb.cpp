/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include "cSupplyrsusb.h"
#include "cMeasurement.h"
#include <string>


cSupplyrsusb::cSupplyrsusb()
{
    std::cout << "cSupplyrsusb ctor...\n";
    result.buffer_size = 1;
};

std::string cSupplyrsusb::device_name() {
    return config_struct_.device_name.ToStdString();
}

MEAS_TYPE cSupplyrsusb::device_type() { return VOLTAGE_CONTROLER_INSTR; };

size_t cSupplyrsusb::chan_count()
{
    size_t nb_sig = 2; // 2 channel I+V
    return nb_sig;
}

size_t cSupplyrsusb::chan_read_count()
{
    size_t nb_sig = 2;
    return nb_sig;
}

size_t cSupplyrsusb::chan_write_count()
{
    size_t nb_sig = 1;
    return nb_sig;
}

int cSupplyrsusb::launch_device()
{
    ZeroMemory(readpoint, sizeof(readpoint));
    setpoint = 0.0;

    // Create the proper implementation of cProtocol with the factory method
    //std::unique_ptr<cProtocol> device = factory.make(PROTOCOLENUM::VISATCP, L"TCPIP0::169.254.254.001::inst0::INSTR");
    //std::unique_ptr<cProtocol> device = factory.make(PROTOCOLENUM::VISASERIAL, L"\\\\.\\COM20");

    //device = factory.make(PROTOCOLENUM::VISASERIAL, L"ASRL*::INSTR");
    device = factory.make(PROTOCOLENUM::VISASERIAL, config_struct_.device_addr.ToStdWstring());

    if (!device)
        return -1;

    if (device->init().err_code != 0)
    {
        MessageBox(GetFocus(), L"Failed to launch cSupplyrsusb at init()", L"FAIL", S_OK);
        return -1;
    }
    connected = true;
    for (const auto* command : {L":VSET:1:0\n", L":OUT1\n"})
    {
        if (device->write(command).err_code != 0)
            return -1;
    }

    acquireloop = std::jthread([this](std::stop_token token) { acquire(token); });

    return 0;
}

void cSupplyrsusb::acquire(std::stop_token token)
{
    double setpoint_saved = 0.0;
    while (!token.stop_requested())
    {
        const double requested = setpoint.load();
        assert(requested >= 0.0);
        assert(requested <= 70.0);
        assert(setpoint_saved >= 0.0);
        assert(setpoint_saved <= 70.0);

        if (requested != setpoint_saved)
        {
            std::cout << "[*] New set point: " << requested << "\n";
            std::wstring cmd;

            cmd = std::format(L"VSET1:{}\n", requested);
            device->write(cmd); // Set to value
            //device->write(L"SOUR:PRES 0\r\n");
            setpoint_saved = requested;
            Sleep(100);
        }

        std::wstring msg;
        //device->write(L":MEAS:VOLT? 32,5\n"); // Set to value
        device->write(L"VSET1?\n"); // Set to value
        device->read(msg);
        const auto response = ConvertWideToUtf8(msg);
        char* end = nullptr;
        const double first = std::strtod(response.c_str(), &end);
        if (end != response.c_str())
        {
            std::scoped_lock lock(readingMutex);
            readpoint[0] = first;
        }
        Sleep(500);
    }
}

DATAS cSupplyrsusb::read()
{
    std::scoped_lock lock(readingMutex);
    result.buffer[0] = readpoint[0];
    result.buffer[1] = -1;
    result.buffer_size = 2;

    return result;
}

void cSupplyrsusb::set(double* value, size_t length)
{
    assert(length > 0);
    assert(value[0] >= 0.0);
    assert(value[0] <= 70.0);
    setpoint = value[0];
}

void cSupplyrsusb::set_configuration_struct(CURRENT_DEVICE_CONFIG_STRUCT *config_struct)
{
    config_struct_ = *config_struct;
}

void cSupplyrsusb::set_device_name(std::string name)
{
    config_struct_.device_name = name;
}

void cSupplyrsusb::stop_device() {
    if (acquireloop.joinable())
    {
        acquireloop.request_stop();
        acquireloop.join();
    }
    if (!connected)
        return;
    connected = false;

    device->write(L"VSET1:0\n");
    Sleep(500);
    device->write(L":OUT0\r\n");
    Sleep(500);
    //device->write(L"LOC\r\n"); 
    device->close();
}

cSupplyrsusb::~cSupplyrsusb() { std::cout << "cSupplyrsusb dtor...\n"; };


