/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include "cMeasurementmanager.h"
#include <algorithm>
#include "cMeasurementControler.h"

cMeasurementmanager* cMeasurementmanager::getInstance()
{
	static cMeasurementmanager instance;
	return &instance;
}


void cMeasurementmanager::set_measurement_controler(std::shared_ptr<cMeasurementControler> m_controler)
{
	m_meas_controler_ = m_controler;
}

void cMeasurementmanager::set_measurement(cMeasurement* measurement)
{
	if (measurement && !Retain(measurement))
		m_meas_pool.emplace_back(measurement);
}

std::shared_ptr<cMeasurement> cMeasurementmanager::Retain(const cMeasurement* measurement) const
{
	for (const auto& driver : m_meas_pool)
		if (driver.get() == measurement)
			return driver;
	return {};
}

std::shared_ptr<cMeasurementControler> cMeasurementmanager::get_measurement_controler()
{
	return m_meas_controler_;
}

std::vector<cMeasurement*> cMeasurementmanager::get_measurement_pool()
{
	std::vector<cMeasurement*> pool;
	for (const auto& driver : m_meas_pool)
		pool.push_back(driver.get());
	return pool;
}

size_t cMeasurementmanager::get_measurement_pool_size()
{
	return m_meas_pool.size();
}

cMeasurement* cMeasurementmanager::get_measurement(size_t position)
{
	return m_meas_pool.at(position).get();
}

MEAS_TYPE cMeasurementmanager::get_measurement_type(cMeasurement* meas)
{
	return meas->device_type();
}

size_t cMeasurementmanager::get_measurement_channel_number(cMeasurement* meas)
{
	return meas->chan_count();
}

size_t cMeasurementmanager::get_measurement_total_channel_number()
{
	size_t count = 0;
	for (const auto& obj : m_meas_pool)
	{
		count += obj->chan_count();
	}
	std::cout << "[*] Measurement total signals:" << count << "\n";
	return count;
}

void cMeasurementmanager::destroy_measurement_pool()
{
	for (const auto& meas : m_meas_pool)
	{
		std::cout << "[*] Stoping: " << meas->device_name() << "\n";
		meas->stop_device();
	}
	m_meas_pool.clear();
}

void cMeasurementmanager::start_all_devices()
{
	for (const auto& meas : m_meas_pool)
	{
		std::cout << "[*] Starting: " << meas->device_name() << "\n";
		meas->start_device();
	}
}

void cMeasurementmanager::stop_all_devices()
{
	for (const auto& meas : m_meas_pool)
	{
		std::cout << "[*] Stoping: " << meas->device_name() << "\n";
		meas->stop_device();
	}
}

void cMeasurementmanager::DestroySubsystem(cMeasurement*& measurement)
{
	if (!measurement)
		return;

	const auto instanceId = measurement->InstanceId();
	const auto it = std::find_if(m_meas_pool.begin(), m_meas_pool.end(),
		[instanceId](const auto& candidate) { return candidate->InstanceId() == instanceId; });
	if (it == m_meas_pool.end())
		return;

	m_meas_pool.erase(it);
	measurement = nullptr;
}
