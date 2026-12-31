/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#pragma once
#include <vector>
#include <format>
#include <bitset>
class cTick;
class cMeasurement;

#include "cMeasurement.h"

#ifdef _WIN64
//#pragma comment (lib, "C:\\Program Files (x86)\\National Instruments\\Shared\\ExternalCompilerSupport\\C\\lib64\\msvc\\NIDAQmx.lib")
#else
//#pragma comment (lib, "C:\\Program Files (x86)\\National Instruments\\Shared\\ExternalCompilerSupport\\C\\lib32\\msvc\\NIDAQmx.lib")
#endif

// Must Install Nationnal Instrument DAQmx Lib freely available here:
// https://www.ni.com/fr-fr/support/downloads/drivers/download.ni-daqmx.html#460239
// Default instalation path is located at :
// C:\Program Files (x86)\National Instruments\Shared\ExternalCompilerSupport\C\include
#include "C:\\Program Files (x86)\\National Instruments\\Shared\\ExternalCompilerSupport\\C\\include\\NIDAQmx.h"

class cNiDaq : public cMeasurement {
private:
	CURRENT_DEVICE_CONFIG_STRUCT config_struct_{};
	TaskHandle analog_taskHandle = nullptr;
	TaskHandle digital_taskHandle[MAX_CHAN]{};
	std::vector<double> analogSamples;
	std::array<double, MAX_CHAN> slopes{};
	std::array<double, MAX_CHAN> shifts{};
	std::array<double, MAX_CHAN> digitalSamples{};
	bool ReadChannels(int samples);
	double AnalogValue(size_t channel, size_t offset) const;
public:

	cNiDaq();
	std::string device_name() override;
	MEAS_TYPE device_type() override;
	size_t chan_count() override;
	size_t chan_read_count() override;
	size_t chan_write_count() override;

	void set_configuration_struct(CURRENT_DEVICE_CONFIG_STRUCT *config_struct) override;
	int launch_device() override;

	DATAS read() override;
	CHUNKS read_multiple() override;
	void set(double* value, size_t length) override;

	void stop_device()override;


	~cNiDaq();

};
