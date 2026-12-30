#include "cPoller.h"
//#include "cMeasurementControler.h"
#include <print>
#include <chrono>
#include <thread>
#include <memory>

cSimplePoll::cSimplePoll(cObjectmanager* obj_manager, cMeasurementmanager* meas_manager, std::shared_ptr<cCycleControler>cycle_controler, std::vector<cMeasurement*> meas_pool)
	: m_obj_manager(obj_manager), m_meas_manager(meas_manager), m_cycle_controler(cycle_controler), m_meas_pool(meas_pool)
{
	std::print("[*] cSimPoll ctor...\n");
	assert(m_obj_manager != nullptr);
	assert(m_meas_manager != nullptr);
	assert(m_cycle_controler != nullptr);
}

void cSimplePoll::runonce()
{
	m_plot = m_obj_manager->get_plot();
	assert(m_plot);
	write_instruments();
}

void cSimplePoll::loop() {
	write_instruments();
	read_instruments();
}

void cSimplePoll::stop() {
	std::print("[*] cSimPoll stop\n");
	if (m_meas_pool.size() > 0)
	{
		zero_instrument(m_meas_pool);
	}
}

// Helper functions
// Used by write instruments methods
inline bool check_instr_setpoint(double value[MAX_CHAN], size_t read, size_t len)
{
	std::cout << std::format("[GET] double[]:{};{};{};{}, length:{}\n", value[0], value[1], value[2], value[3], read);
	if (len != read || read > MAX_CHAN)
	{
		std::cerr << "[!] Invalid instrument setpoint count.\\n";
		return false;
	}
	return true;
}

void cSimplePoll::write_instruments()
{
	std::print("[*] cSimPoll write setpoint to instruments\n");

	static double old_value[MAX_CHAN] = { 0 };
	
	for (auto meas : m_meas_pool)
	{
		size_t writeNumbers = meas->chan_write_count();
		assert(writeNumbers < MAX_CHAN);

		if (writeNumbers > 0)
		{
			size_t read;

			double value[MAX_CHAN] = { 0 };
			STEPSTRUCT step{};
			bool success = m_cycle_controler->get_current_step_param(step);
			if (!success)
			{
				std::cout << "[!] cSimplePoll: Failed to get current step.\n";
				return;
			}

			success = get_instr_setpoint(meas, step, value, &read);
			if (!success)
			{
				std::cout << "[!] cSimplePoll: Failed to get instrument setpoint.\n";
				return;
			}

			if (!check_instr_setpoint(value, read, writeNumbers))
				return;

			//std::cout << "Value: " << value[0] << "\n";
			//std::cout << "Old Value: " << old_value[0] << "\n";

			int mod = 1;

			std::cout << value[0] << " " << value[1] << "\n";
			std::cout << old_value[0] << " " << old_value[1] << "\n";

			for (size_t i = 0; i < read; i++)
			{
				if (old_value[i] != value[i])
				{
					mod++;
					old_value[i] = value[i]; // save old value
				}
				std::cout << mod << "\n";
			}

				// call if modified

			if (mod > 0)
			{
				meas->set(value, read);
				mod = 0; // reset
			}
		}
	}
	return;
}

void cSimplePoll::read_instruments()
{
	assert(m_meas_pool.size() > 0);
	assert(m_meas_pool.size() < MAX_CHAN);

	std::print("[*] cSimPoll read from instruments\n");
	std::vector<double> values;
	for (auto meas : m_meas_pool)
	{
		const auto data = meas->read();
		if (data.buffer && data.buffer_size > 0)
			values.insert(values.end(), data.buffer, data.buffer + data.buffer_size);
	}
	if (!values.empty())
		m_plot->QueuePoint(std::move(values));
}
