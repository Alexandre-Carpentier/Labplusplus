/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include "cCycleControler.h"
#include <wx/wx.h>
#include <thread>
#include <Windows.h>
#include <mutex>
#include <memory>
#include <vector>

#include "cCycle.h"
#include "cCycleControler.h"
#include "cPlot.h"
#include "cFooter.h"
#include "cObjectmanager.h"
#include "cMeasurementmanager.h"
#include "cNiDaq.h"
#include "cMeasurement.h"
#include "cTick.h"

int cCycleControler::get_current_step()
{
	assert(m_cycle != nullptr);
	return m_cycle->get_current_step();
}

int cCycleControler::get_current_loop()
{
	assert(m_cycle != nullptr);
	return m_cycle->get_current_loop();
}

int cCycleControler::get_total_step()
{
	assert(m_cycle != nullptr);
	return m_cycle->get_total_step_number();
}

int cCycleControler::get_total_loop()
{
	assert(m_cycle != nullptr);
	return m_cycle->get_total_loop_number();
}

bool cCycleControler::get_current_step_param(STEPSTRUCT& currentStep)
{
	std::lock_guard lock(cycle_mutex);
	const int step = m_cycle->get_current_step();
	const auto step_struct_vec = m_cycle->get_step_table();
	if (finished || step < 0 || static_cast<size_t>(step) >= step_struct_vec.size())
		return false;
	currentStep = step_struct_vec[step];
	return true;
}

void cCycleControler::poll(std::stop_token token)
{
	while (!token.stop_requested() && wait_for_step_duration(token))
	{
		std::lock_guard lock(cycle_mutex);
		m_cycle->next();
		if (is_cycle_completed() && !handle_cycle_completion())
		{
			finished = true;
			break;
		}
	}
}

bool cCycleControler::wait_for_step_duration(std::stop_token token)
{
	const auto startTick = PerformanceCounter();
	
	const double duration = m_cycle->get_duration();
	while (!token.stop_requested())
	{
		const double elapsed = static_cast<double>(PerformanceCounter() - startTick) / freq;
		if (elapsed >= duration)
			break;
	}
	return !token.stop_requested();
}

bool cCycleControler::is_cycle_completed() const
{
	int total = m_cycle->get_total_step_number();
	int current = m_cycle->get_current_step();

	// continue
	if (current <= total)
	{
		return false;
	}
	
	// cycle completed
	return true;
}

bool cCycleControler::handle_cycle_completion()
{
	const int remaining = m_cycle->get_current_loop();
	if (remaining <= 0)
		return false;

	m_cycle->set_current_step(0);
	m_cycle->set_current_loop(remaining - 1);
	m_cycle->reset_jump_counters();
	return true;
}

cCycleControler::cCycleControler(cTable* m_table, wxWindow* inst)
{
	std::cout << "cCycleControler ctor...\n";
	assert(m_table != nullptr);
	m_table_ = m_table;
	inst_ = inst;
}

void cCycleControler::start()
{
	wxASSERT(wxIsMainThread());
	std::cout << "[*] cCycleControler start called\n";

		// build a new cycle based on cTable

	assert(m_cycle != nullptr);
	assert(m_table_ != nullptr);

	size_t loop_number = m_table_->get_loop_number(); // loop max-1 -> 0 to XXX

	m_cycle->clear_cycles();
	m_cycle->set_current_step(0);
	m_cycle->set_current_loop(loop_number); // loop max-1 -> 0 to XXX
	m_cycle->set_total_step_number(m_table_->get_step_number());  // 0 to XXX...
	m_cycle->set_total_loop_number(loop_number); // 0 to XXX...
	auto tab = m_table_->get_step_table();
	m_cycle->set_step_table(tab); // Get steps vector

		// Send the cycle to statistic module 
	
	m_table_->start_statistic(m_cycle);

		// start the polling thread

	finished = false;
	thread = std::jthread([this](std::stop_token token) { poll(token); });
}

void cCycleControler::stop()
{
	wxASSERT(wxIsMainThread());
	assert(m_cycle != nullptr);
	assert(m_table_ != nullptr);
	std::cout << "[*] cCycleControler stop called\n";
	thread.request_stop();
	if (thread.joinable())
		thread.join();
	m_table_->stop_statistic();
	m_table_->set_lines_white();
	m_cycle->clear_cycles();
	std::cout << "[*] cCycleControler stopped\n";
}

inline long long cCycleControler::PerformanceFrequency()
{
	LARGE_INTEGER li;
	QueryPerformanceFrequency(&li);
	return li.QuadPart;
}

inline long long cCycleControler::PerformanceCounter()
{
	LARGE_INTEGER li;
	QueryPerformanceCounter(&li);
	return li.QuadPart;
}

cCycleControler::~cCycleControler()
{
	assert(m_table_ != nullptr);
	std::cout << "cCycleControler dtor...\n";
}


