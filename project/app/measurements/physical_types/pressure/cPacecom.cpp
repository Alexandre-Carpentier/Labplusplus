/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include "cPacecom.h"
#include "cMeasurement.h"
#include <string>

#include "PressureReading.h"

cPacecom::cPacecom() = default;

std::string cPacecom::device_name() { 
    return config_struct_.device_name.ToStdString(); 
}

MEAS_TYPE cPacecom::device_type() { return PRESSURE_CONTROLER_INSTR; };

size_t cPacecom::chan_count()
{
    size_t nb_sig = 1;
    return nb_sig;
}

size_t cPacecom::chan_read_count()
{
    size_t nb_sig = 1;
    return nb_sig;
}

size_t cPacecom::chan_write_count()
{
    size_t nb_sig = 1;
    return nb_sig;
}

int cPacecom::launch_device()
{
    readpoint = invalidPressure;
    setpoint = 0.0;

    // Create the proper implementation of cProtocol with a factory method
    //std::unique_ptr<cProtocol> device = factory.make(PROTOCOLENUM::VISATCP, L"TCPIP0::169.254.254.001::inst0::INSTR");
    //std::unique_ptr<cProtocol> device = factory.make(PROTOCOLENUM::VISASERIAL, L"\\\\.\\COM20");
    
    //device = factory.make(PROTOCOLENUM::VISASERIAL, L"ASRL*::INSTR");
    device = factory.make(PROTOCOLENUM::VISASERIAL, config_struct_.device_addr.ToStdWstring());

    if (!device)
        return -1;

    err = device->init();

    if (err.err_code != 0)
    {
        device->close();
        device.reset();
        MessageBox(GetFocus(), L"Failed to launch cPacecom at init()", L"FAIL", S_OK);
        return -1;
    }

    // Convert module ID letter to number
    size_t module_id = 1;
    if (config_struct_.channel_type->compare("B") == 0)
    {
        module_id = 2;
    }



    const auto range = config_struct_.channel_physical_unit->compare("Bar rel") == 0
        ? L"20.00barg" : L"21.00bara";
    const std::wstring commands[] = {
        std::format(L"*RST{}\n", module_id),
        std::format(L"SOUR{}:PRES 0\n", module_id),
        std::format(L"SOUR{}:PRES:RANGE \"{}\"\n", module_id, range),
        std::format(L":UNIT{} BAR\n", module_id),
        std::format(L":SOUR{}:SLEW:MODE max\n", module_id),
        std::format(L":OUTP{} 1\n", module_id)
    };
    for (const auto& command : commands)
    {
        if (device->write(command).err_code != 0)
        {
            device->write(std::format(L":OUTP{} 0\n", module_id));
            device->close();
            device.reset();
            return -1;
        }
    }

    // Start polling after all setup commands succeed.
    acquireloop = std::jthread([this](std::stop_token token) { acquire(token); });

    return 0;
}

void cPacecom::acquire(std::stop_token token)
{
    double applied = 0.0;
    while (!token.stop_requested())
    {
        const double requested = setpoint.load();
        if (requested != applied)
        {
            if (device->write(std::format(L"SOUR:PRES {}\r\n", requested)).err_code != 0)
            {
                readpoint = invalidPressure;
                Sleep(100);
                continue;
            }
            applied = requested;
        }

        std::wstring response;
        double pressure = invalidPressure;
        if (device->write(L":SENS?\r\n").err_code == 0)
        {
            const auto status = device->read(response).err_code;
            if (status == VI_SUCCESS || status == VI_SUCCESS_TERM_CHAR)
                pressure = ParsePressure(response);
        }
        readpoint = pressure;
        Sleep(100);
    }
}

DATAS cPacecom::read()
{
    DATAS result;
    const double pressure = readpoint.load();
    if (std::isfinite(pressure))
    {
        result.buffer[0] = pressure;
        result.buffer_size = 1;
    }
    return result;
}

CHUNKS cPacecom::read_multiple()
{
    // The pressure controller provides a single reading per update.
    const auto sample = read();
    if (!sample.buffer_size)
        return {};
    CHUNKS result(1);
    result[0].fill(sample.buffer[0]);
    return result;
}

void cPacecom::set(double* value, size_t length)
{
    assert(length > 0);
    assert(value[0] > -1.0);
    assert(value[0] <  20.0 );
    setpoint = value[0];
}

void cPacecom::set_configuration_struct(CURRENT_DEVICE_CONFIG_STRUCT *config_struct)
{
    config_struct_ = *config_struct;
}

void cPacecom::set_device_name(std::string name)
{
    config_struct_.device_name = name;
}

void cPacecom::stop_device() {
    if (!device)
        return;

    if (acquireloop.joinable())
    {
        acquireloop.request_stop();
        acquireloop.join();
    }
    readpoint = invalidPressure;

    device->write(L"SOUR:PRES 0\r\n"); // Set to value
    Sleep(3000);
    device->write(L":OUTP 0\r\n"); // Set to value
    device->write(L"LOC\r\n"); // Set to value
    device->close();
    device.reset();
}

cPacecom::~cPacecom() { std::cout << "cPacesim dtor...\n"; };


