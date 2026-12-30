#pragma once
#include <exception>
#include <iostream>
#include <vector>

/// Roll back in reverse order, including a driver that only partially initialized.
template<class Device>
bool LaunchDevices(const std::vector<Device*>& devices)
{
    size_t attempted = 0;
    try
    {
        for (auto* device : devices)
        {
            ++attempted;
            if (device->launch_device() < 0)
                break;
            if (attempted == devices.size())
                return true;
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << "[!] Device launch failed: " << error.what() << ".\n";
    }

    while (attempted > 0)
        devices[--attempted]->stop_device();
    return false;
}
