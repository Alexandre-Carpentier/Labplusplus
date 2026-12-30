/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#pragma once
#include <wx/wx.h>
#include <thread>
#include <atomic>
#include <mutex>
#include <iostream>

#include "enum.h"
#include "cCycle.h"
class cTable;

class cCycleControler /* : public wxWindow*/
{
public:
	cCycleControler(cTable* m_table, wxWindow* inst);
	/// True after the last loop finishes naturally.
	bool IsFinished() const { return finished.load(); }
	void start();
	void stop();
	int get_current_step();
	int get_current_loop();
	int get_total_step();
	int get_total_loop();
	bool get_current_step_param(STEPSTRUCT& currentStep);
	~cCycleControler();

private:
	std::mutex cycle_mutex;
	void poll(std::stop_token token);
	
	// Helper functions for poll()
	bool wait_for_step_duration(std::stop_token token);
	bool is_cycle_completed() const;
	bool handle_cycle_completion();
	std::atomic<bool> finished{false};

	std::shared_ptr<cCycle> m_cycle = std::make_shared<cCycle>();

	cTable* m_table_ = nullptr;
	wxWindow* inst_ = nullptr;


	inline long long PerformanceFrequency();
	inline long long PerformanceCounter();

	long long freq = PerformanceFrequency();
	std::jthread thread;
};

