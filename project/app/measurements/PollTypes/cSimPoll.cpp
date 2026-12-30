#include "cPoller.h"
#include <print>
#include <chrono>
#include <thread>

cSimPoll::cSimPoll(cObjectmanager* obj_manager, cMeasurementmanager* meas_manager, std::shared_ptr<cCycleControler>cycle_controler)
	: m_obj_manager(obj_manager), m_meas_manager(meas_manager), m_cycle_controler(cycle_controler)
{
	std::print("[*] cSimPoll ctor...\n");
	assert(m_obj_manager != nullptr);
	assert(m_meas_manager != nullptr);
	assert(m_cycle_controler != nullptr);
}

void cSimPoll::runonce() 
{
	m_plot = m_obj_manager->get_plot();
	assert(m_plot);
	tick.start_tick();
}

void cSimPoll::loop() {
	read_instruments();
}

void cSimPoll::stop() {
	std::print("[*] cSimPoll stop\n");
	if (m_meas_pool.size() > 0)
	{
		zero_instrument(m_meas_pool);
	}
}

void cSimPoll::write_instruments()
{
	std::print("[*] cSimPoll write setpoint to instruments\n");
	return;
}

void cSimPoll::read_instruments()
{
	std::print("[*] cSimPoll read from instruments\n");
	double val1 = 12.0 + rand() % 2;
	std::vector<std::array<double, MAX_FRAME>> data;
	data.push_back(std::array<double, MAX_FRAME>{ val1 });

	// Get elapsed time at the first point


	auto create_time_stamp = [](const double& initial_time, const double& dt) {
		frame timestamps;
		for (double& t : timestamps)
		{
			t = initial_time + dt;
		}
		return timestamps;
		};

	double timestamp = tick.get_tick();
	frame timestamps = create_time_stamp(timestamp, 0.01);
	// Send all points to plot module

	m_plot->QueueFrames(std::move(timestamps), std::move(data));
	return;
}
