/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////

#include "cMeasurementControler.h"

#include "cMeasurementmanager.h"
#include "cObjectmanager.h"
#include "cFooter.h"
#include "cPoller.h"

#include <wx/wx.h>
#include <wx/app.h> 
#include <Windows.h>

#include <algorithm>
#include <print>

void zero_instrument(std::vector<cMeasurement*> meas_pool)
{
	assert(meas_pool.size() > 0);

	for (auto meas : meas_pool)
	{
		// Write data = 0 to every instruments 
		size_t length = meas->chan_write_count();
		if (length > 0)
		{
			std::vector<double> values(length, 0.0);
			meas->set(values.data(), length);
		}
	}
}

bool get_instr_setpoint(cMeasurement* meas, STEPSTRUCT step, double values[MAX_CHAN], size_t* read)
{
	std::string dev_name = meas->device_name();
	assert(dev_name.size() > 0);
	int i = 0;

	size_t index = 0;
	for (auto& controler : step.controler_vec)
	{
		if (controler.first.find(dev_name) == 0)
		{
			values[index] = controler.second;
			index++;
			i++;
		}
	}	
	*read = i;

	if(i==0)
	{
		std::print("[!] get_instr_setpoint: No setpoint found for device {}\n", dev_name);
		return false;
	}
	return true;
}

void cMeasurementControler::poll(std::stop_token st)
{
	auto* object_manager = cObjectmanager::getInstance();
	auto* meas_manager = cMeasurementmanager::getInstance();
	const auto& meas_pool = devices;
	cTick m_tick;
	m_tick.start_tick();

	Poller obj = [&]() -> Poller {
		if(m_frame_size > 1)
		{
			std::print("[*] cMeasurementcontroler->using cMultiPoll with frame size {}... \n", m_frame_size);
			return cMultiPoll(object_manager, meas_manager, m_cyclecontroler, meas_pool);
		}
		else
		{
			std::print("[*] cMeasurementcontroler->using cSimplePoll... \n");
			return cSimplePoll(object_manager, meas_manager, m_cyclecontroler, meas_pool);
		}
	}();



	//Poller obj = cSimplePoll(object_manager, meas_manager, m_cyclecontroler, meas_pool);

		// Run once

	std::visit([](auto&& arg) {arg.runonce(); }, obj);
	while (!st.stop_requested() && !m_cyclecontroler->IsFinished())
	{
			// Do work

		const double m_time = m_tick.get_tick();

		if (m_time > get_aquisition_rate() / 1000.0)
		{
			
			m_tick.start_tick();
			std::visit([](auto&& arg) {arg.loop(); }, obj);	
			acquisitionTimeMs = m_time * 1000;
		}
	}
	std::visit([](auto&& arg) {arg.stop(); }, obj);
}

void cMeasurementControler::start()
{
	Start(cMeasurementmanager::getInstance()->get_measurement_pool());
}

void cMeasurementControler::Start(const std::vector<cMeasurement*>& snapshot)
{
	devices = snapshot;
	std::cout << "[*] cMeasurementcontroler->starting called\n";

	measurement_controler_thread = std::jthread([this](std::stop_token st) {
		this->poll(st);
		});

	std::cout << "[*] cMeasurementcontroler->started\n";
}

void cMeasurementControler::stop()
{
    std::cout << "[*] cMeasurementControler->stopping...\n";
    measurement_controler_thread.request_stop();
    if (measurement_controler_thread.joinable())
        measurement_controler_thread.join();
    std::cout << "[*] cMeasurementControler has joined...\n";
}

double cMeasurementControler::get_aquisition_rate() const
{
	return samplingIntervalMs.load(std::memory_order_relaxed);
}

void cMeasurementControler::set_aquisition_rate(double intervalMs)
{
	samplingIntervalMs.store(intervalMs, std::memory_order_relaxed);
}


