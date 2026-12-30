/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#pragma once
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include <iostream>
#include <cassert>
#include <mutex>

typedef struct {
	std::vector<std::pair<std::string,double>> controler_vec; // an agregation of instrument name and setpoints
	int jumpto;
	int jumpcount;
	int jumpcount_initial; // Sauvegarde de la valeur initiale
	double duration;
}STEPSTRUCT;	

class cCycle
{
	std::mutex step_mutex; // protect current_step from data race

	typedef struct {
		std::atomic<int> current_step;
		std::atomic<int> total_step;
		std::atomic<int> current_loop;
		std::atomic<int> total_loop;
		std::vector<STEPSTRUCT> step_table;

	}CYCLESTRUCT;

public:
	std::shared_ptr<CYCLESTRUCT> cycle = nullptr;

	cCycle();

	~cCycle();

	// clear old cycles 
	void clear_cycles();

	std::shared_ptr<CYCLESTRUCT> get_cycles();

	void set_step_table(std::vector<STEPSTRUCT> step_table);
	std::vector<STEPSTRUCT>get_step_table();

	int get_current_loop();

	void set_current_loop(int count);

	int get_current_step();

	void set_current_step(int count);

	int get_total_step_number();

	void set_total_step_number(int count);

	int get_total_loop_number();

	void set_total_loop_number(int count);
	
	/// Return the duration of all configured loops, including jumps, in seconds.
	double EstimatedDuration();
	void reset_jump_counters();

public:
	void previous();
	enum class StepResult { Advanced, Jumped, Completed };

	/// Advance without moving the index beyond the last step.
	StepResult next();

	/// Copy one step under the table lock. Leave the output unchanged on failure.
	bool TryGetCurrentStep(STEPSTRUCT& currentStep);


	int get_jumpto();
	int get_jumpto(const int index);
	int get_jumpcount();
	int get_jumpcount(const int index);

	double get_duration();
	double get_duration(const int index);

	void set_jumpto(const int jt);
	void set_jumpto(const int jt, const int index);
	void set_jumpcount(const int jc);
	void set_jumpcount(const int jc, const int index);

	void set_duration(const double d);
	void set_duration(const double d, const int index);
};

